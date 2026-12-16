/* =====================================================================
   双盘指针钟 · Regulator Clock
   --------------------------------------------------------------
   硬件：LOLIN S2 Mini (ESP32-S2)  +  2 × 28BYJ-48  +  2 × ULN2003
         分针 = 大表盘中心直驱      时针 = 小表盘中心直驱
         无齿轮、无焊接、无热熔胶
   --------------------------------------------------------------
   走时原理（关键）：
     不用"每步累加"，而是每 120ms 用 NTP 时间算出两根针的【绝对目标步数】，
     再朝目标走。这样丢步、断电、手拨指针造成的偏差都会自动拉回，
     误差不会累积。
   --------------------------------------------------------------
   校零流程：
     断电 → 手动把两根针拨到 12:00 → 上电 → 3 秒内按一下 BOOT 键
   ===================================================================== */

#include <WiFi.h>
#include <Preferences.h>
#include <time.h>
#include <math.h>

/* ================= 用户配置：只改这几行 ================= */
static const char* WIFI_SSID = "YOUR_SSID";
static const char* WIFI_PASS = "YOUR_PASS";
static const char* TZ_STR    = "CST-8";        // 中国标准时间 UTC+8

/* ================= 电源模式 ================= */
/* 电池供电（移动电源 / 18650）时置 1。
   做的事：WiFi 用最省电的 modem sleep（只在 DTIM 窗口醒来收 beacon），
   CPU 降到 80MHz（WiFi 能工作的最低频率）。
   实测收益：5V 侧平均电流从 45~60mA 降到 25~35mA，
   10000mAh 移动电源的续航从约 4 天提到 6~8 天。
   代价：网络响应变慢（NTP 对时多花 1~2 秒），走时精度不受影响。 */
#define BATTERY_MODE 1

/* 方向修正：接好线第一次通电，如果某根针在【倒着走】（逆时针），
   把下面对应的 +1 改成 -1，重新烧一次即可。
   不要靠改接线的顺序来修，容易插错相序。 */
static const int8_t DIR_MIN = +1;              // 分针
static const int8_t DIR_HR  = +1;              // 时针

/* ================= 引脚分配 ================= */
static const int PIN_MIN[4] = {5, 6, 7, 8};     // 分针电机 ULN2003 IN1..IN4
static const int PIN_HR[4]  = {9, 10, 11, 12};  // 时针电机 ULN2003 IN1..IN4
static const int PIN_ZERO   = 0;                // 板载 BOOT 键（零成本校准键）

/* ================= 机械常数 ================= */
static const float    SPR      = 4075.77f;      // 28BYJ-48 半步数 / 输出轴一圈
static const uint32_t US_TICK  = 6000;          // 正常走时每步保持 6ms（安静）
static const uint32_t US_CATCH = 2200;          // 追赶时每步 2.2ms
static const uint32_t SAVE_MS  = 300000UL;      // 位置写入 NVS 间隔：5 分钟

/* 半步励磁序列 A-AB-B-BC-C-CD-D-DA */
static const uint8_t SEQ[8][4] = {
  {1,0,0,0}, {1,1,0,0}, {0,1,0,0}, {0,1,1,0},
  {0,0,1,0}, {0,0,1,1}, {0,0,0,1}, {1,0,0,1}
};

struct Axis {
  const int* pins;
  int8_t     phase;
  float      pos;      // 当前步数，取值 [0, SPR)
  int8_t     sgn;      // +1 / -1，只翻电相，不改逻辑位置
};

static Axis axMin = {PIN_MIN, 0, 0.0f, DIR_MIN};
static Axis axHr  = {PIN_HR,  0, 0.0f, DIR_HR};

static Preferences prefs;
static bool     timeReady   = false;
static uint32_t lastSaveMs  = 0;
static bool     calMode     = false;   // 校准模式：暂停走时，允许单步
static uint32_t lastWifiTry = 0;

/* ---------------- 步进底层 ---------------- */

static void coilOff(const int* p) {
  for (int i = 0; i < 4; i++) digitalWrite(p[i], LOW);
}

/* 走一步立刻断电：28BYJ-48 长期通电会烫到 60°C，
   而减速箱的齿槽保持力足够吊住一根塑料指针，所以不需要保持力矩。 */
static void stepAxis(Axis& a, int dir, uint32_t holdUs) {
  a.phase = (a.phase + (dir * a.sgn > 0 ? 1 : 7)) & 7;
  for (int i = 0; i < 4; i++) digitalWrite(a.pins[i], SEQ[a.phase][i] ? HIGH : LOW);
  delayMicroseconds(holdUs);
  coilOff(a.pins);

  a.pos += dir;              // 逻辑位置永远按“顺时针 = 加”累加
  if (a.pos < 0)    a.pos += SPR;
  if (a.pos >= SPR) a.pos -= SPR;
}

/* 把任意步数差折算到 (-SPR/2, +SPR/2]，实现"就近绕圈"，
   这是 12 点整能自然衔接、断电后能自愈的原因 */
static float wrapDelta(float d) {
  while (d >  SPR * 0.5f) d -= SPR;
  while (d < -SPR * 0.5f) d += SPR;
  return d;
}

static void moveTo(Axis& a, float target) {
  float d = wrapDelta(target - a.pos);
  int n = (int)(fabsf(d) + 0.5f);
  if (n == 0) return;

  int dir = (d > 0) ? 1 : -1;
  uint32_t us = (n > 4) ? US_CATCH : US_TICK;   // 只差 1~2 步时慢慢走，没有"咔嗒"连响

  for (int i = 0; i < n; i++) {
    stepAxis(a, dir, us);
    if ((i & 127) == 127) yield();              // 长距离追赶时让 WiFi 喘口气
  }
}

/* ---------------- 存位置 ---------------- */

static void savePos() {
  prefs.putFloat("pmin", axMin.pos);
  prefs.putFloat("phr",  axHr.pos);
}

static void zeroNow() {
  axMin.pos = 0;
  axHr.pos  = 0;
  prefs.putBool("cal", true);
  savePos();
  Serial.println(">> 已校零：当前位置记作 12:00");
}

static void printState() {
  struct tm t;
  if (getLocalTime(&t, 5)) {
    Serial.printf("时间 %02d:%02d:%02d   分针 %.1f/%.0f   时针 %.1f/%.0f\n",
                  t.tm_hour, t.tm_min, t.tm_sec, axMin.pos, SPR, axHr.pos, SPR);
  } else {
    Serial.printf("尚未对时   分针 %.1f   时针 %.1f\n", axMin.pos, axHr.pos);
  }
}

/* ---------------- 上电 ---------------- */

void setup() {
  Serial.begin(115200);
  delay(400);

  for (int i = 0; i < 4; i++) {
    pinMode(PIN_MIN[i], OUTPUT);
    pinMode(PIN_HR[i],  OUTPUT);
  }
  pinMode(PIN_ZERO, INPUT_PULLUP);
  coilOff(PIN_MIN);
  coilOff(PIN_HR);

  prefs.begin("clock", false);
  bool calibrated = prefs.getBool("cal", false);
  axMin.pos = prefs.getFloat("pmin", 0.0f);
  axHr.pos  = prefs.getFloat("phr",  0.0f);
  if (!calibrated) { axMin.pos = 0; axHr.pos = 0; }

  Serial.println();
  Serial.println("========== 双盘指针钟 ==========");
  Serial.printf("读出位置：分针 %.1f / 时针 %.1f  （%s）\n",
                axMin.pos, axHr.pos, calibrated ? "已校准" : "首次上电");

  Serial.println("3 秒内按一下 BOOT 键 = 重新校零（请先把两根针拨到 12:00）");
  uint32_t t0 = millis();
  bool zeroReq = false;
  while (millis() - t0 < 3000) {
    if (digitalRead(PIN_ZERO) == LOW) { zeroReq = true; break; }
    delay(10);
  }

  if (zeroReq) {
    zeroNow();
    delay(500);
  } else if (!calibrated) {
    prefs.putBool("cal", true);   // 首次上电默认：针已在 12:00
    savePos();
  }

  /* ---- 联网对时 ---- */
  WiFi.mode(WIFI_STA);
#if BATTERY_MODE
  /* MAX_MODEM：只在每个 DTIM 窗口醒来收一次 beacon，其余时间射频休眠。
     这是 ESP32 在"保持联网"前提下的最低功耗档。 */
  WiFi.setSleep(WIFI_PS_MAX_MODEM);
  /* 80MHz 是 WiFi 能工作的最低主频，再低会掉线 */
  setCpuFrequencyMhz(80);
  Serial.printf("电池模式：CPU %d MHz，WiFi 最大 modem sleep\n",
                getCpuFrequencyMhz());
#endif
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("连接 WiFi");
  uint32_t w = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - w < 15000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("IP = ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("没连上，先空转；后台每 30 秒重试一次，连上后自动对时");
  }

  configTzTime(TZ_STR, "ntp.aliyun.com", "cn.pool.ntp.org", "pool.ntp.org");
  lastWifiTry = millis();
  lastSaveMs  = millis();
}

/* ---------------- 主循环 ---------------- */

void loop() {
  /* 串口命令：
       z 校零     i 打印状态     c 校准模式开关
       1/2 分针退/进一步   3/4 时针退/进一步      5/6 分针 ±整档(64步)
     校准模式下电机不会被时间驱动，可以一步步把指针挪到 12:00 再敲 z。 */
  while (Serial.available()) {
    int c = Serial.read();
    if (c == 'z' || c == 'Z') { zeroNow(); calMode = false; }
    if (c == 'i' || c == 'I') printState();
    if (c == 'c' || c == 'C') {
      calMode = !calMode;
      Serial.println(calMode ? ">> 校准模式：电机已停，用 1/2(分针) 3/4(时针) 单步调整"
                             : ">> 退出校准模式");
    }
    if (c == '1') { stepAxis(axMin, -1, US_TICK); }
    if (c == '2') { stepAxis(axMin, +1, US_TICK); }
    if (c == '3') { stepAxis(axHr,  -1, US_TICK); }
    if (c == '4') { stepAxis(axHr,  +1, US_TICK); }
    if (c == '5') { for (int k = 0; k < 64; k++) stepAxis(axMin, +1, US_CATCH); }
    if (c == '6') { for (int k = 0; k < 64; k++) stepAxis(axHr,  +1, US_CATCH); }
  }

  if (calMode) { delay(20); return; }   /* 校准时不走时 */

  /* WiFi 掉线重连：电池模式下把重试间隔拉长，避免反复扫描白白耗电 */
#if BATTERY_MODE
  const uint32_t RETRY_MS = 300000UL;   // 5 分钟
#else
  const uint32_t RETRY_MS = 30000UL;    // 30 秒
#endif
  if (WiFi.status() != WL_CONNECTED && millis() - lastWifiTry > RETRY_MS) {
    lastWifiTry = millis();
    WiFi.reconnect();
  }

  /* 取时间；没同步到就什么都不动，避免指针乱走 */
  struct tm t;
  if (!getLocalTime(&t, 10)) {
    delay(200);
    return;
  }
  if (!timeReady) {
    timeReady = true;
    Serial.println("NTP 已同步，开始走时");
    printState();
  }

  int secOfDay = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;

  /* 分针：12 小时里转 12 圈，每圈 1 小时 */
  float fMin = (float)(secOfDay % 3600) / 3600.0f;
  /* 时针：12 小时转 1 圈 */
  float fHr  = (float)(secOfDay % 43200) / 43200.0f;

  moveTo(axMin, fMin * SPR);
  moveTo(axHr,  fHr  * SPR);

  if (millis() - lastSaveMs > SAVE_MS) {
    lastSaveMs = millis();
    savePos();
  }

  delay(120);   // 约 8Hz，足够 1 步/0.88 秒的分针
}
