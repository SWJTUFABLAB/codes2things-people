/* ============================================================================
 *  ESP32-S2 Mini 智能自动投喂器
 *  ----------------------------------------------------------------------------
 *  功能：
 *    1) 定时投喂：一天预设多个投喂时间，到点舵机转动打开挡板，延时后自动关闭
 *    2) 感应投喂：HC-SR501 检测到人靠近时触发一次（带消抖 + 冷却时间 + 每日上限）
 *    3) OLED 显示：当前时间、下一次投喂倒计时、状态、WiFi/IP
 *
 *  依赖库（Arduino IDE → 库管理器 搜索安装）：
 *    - ESP32Servo        (舵机驱动，选 ESP32 版的，作者 Kevin Harrington)
 *    - Adafruit SSD1306  (OLED 驱动)
 *    - Adafruit GFX Library (图形库，装 SSD1306 时会提示一起装)
 *
 *  开发板设置：
 *    开发板      : ESP32S2 Dev Module
 *    PSRAM       : Disabled
 *    USB CDC On Boot : Enabled   (这样串口监视器才能看到打印)
 *    Flash Size  : 4MB (32Mb)
 *
 *  ⚠ 串口监视器一个字都没有？
 *    ESP32S2 Dev Module 这一项的 "USB CDC On Boot" 默认是 Disabled，
 *    此时代码里的 Serial 会走 UART0(GPIO43/44)，而 S2 Mini 没把 UART0 引出来，
 *    所以 USB 口上必然看不到任何输出。必须切成 Enabled，重新编译上传。
 *
 *  ⚠ 屏幕能亮、但舵机和红外都没反应？
 *    看 OLED 第 3 行：PIR 的实时电平(H/L)、今日计数、舵机通道状态(SVO:OK/--)。
 *    - 手在传感器前晃，L 一直不变  -> 红外接线/供电/本体问题
 *    - 显示 SVO:--                -> 舵机 PWM 通道没分配成功
 *    - 开机时舵机应该有 开闸->关闸 的自检动作，没有就是舵机那一路没通
 * ==========================================================================*/

#include <WiFi.h>
#include <time.h>
#include <Wire.h>
#include <ESP32Servo.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

/* ==========================================================================
 *  一、用户配置区 —— 只需要改这里
 * ==========================================================================*/

// ---- 1. WiFi 信息（对时用，必须联网才能拿到准确的当前时间）----
const char* WIFI_SSID = "YOUR_WIFI_SSID";   // 上传前已替换为占位符
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD"; // 上传前已替换为占位符

// ---- 2. 投喂时间表（24 小时制，想加几个就加几个，顺序随意）----
struct FeedTime {
  uint8_t hour;    // 小时 0~23
  uint8_t minute;  // 分钟 0~59
};

FeedTime feedTimes[] = {
  { 8,  0},   // 早上 8:00
  {12, 30},   // 中午 12:30
  {18,  0},   // 下午 18:00
};
const uint8_t FEED_TIME_COUNT = sizeof(feedTimes) / sizeof(feedTimes[0]);

// ---- 3. 引脚定义（ESP32-S2 Mini）----
// 注意：ESP32-S2 的 GPIO26~GPIO32 被内部 Flash 占用，不能用！
//       所以原方案的 GPIO27 在 S2 上不存在，这里改用 GPIO4。
const int PIN_SERVO = 13;  // SG90 信号线（橙）
const int PIN_PIR   = 4;   // HC-SR501 的 OUT 脚
const int PIN_SDA   = 33;  // OLED SDA
const int PIN_SCL   = 34;  // OLED SCL

// ---- 4. 舵机角度与开闸时长 ----
// 工作方式：从 0° 转到 90° 开闸 -> 停 5 秒让饲料落下 -> 再转回 0° 关闸
const int SERVO_CLOSE_DEG = 0;      // 关闸角度（挡板堵住出料口）
const int SERVO_OPEN_DEG  = 90;     // 开闸角度（正好转 90°）
const unsigned long FEED_OPEN_MS = 5000;  // 开闸后停留时间：5 秒

// ---- 4.1 上电自检 ----
// 开机时先开闸再关闸各一次，用来确认舵机是活的（会掉一点饲料，调好后可改成 false）
const bool SERVO_SELF_TEST_ON_BOOT = true;
const unsigned long SERVO_SELF_TEST_MS = 800;

// ---- 5. 感应投喂参数（防误触发）----
const unsigned long PIR_WARMUP_MS   = 30000;  // 上电预热时间，期间不投喂（HC-SR501 自身需要）
const unsigned long PIR_HOLD_MS     = 400;    // 电平需连续保持 400ms 才算有效，滤掉干扰毛刺
const unsigned long PIR_COOLDOWN_MS = 60000;  // 两次感应投喂至少间隔 60 秒
const int PIR_DAILY_LIMIT           = 20;     // 每天感应投喂最多 20 次，防止被喂爆

// ---- 6. 定时投喂的容错窗口（秒）----
// 如果开机/联网时刚好错过了这一分钟，60 秒内仍然补一次
const long FEED_WINDOW_S = 60;

// ---- 7. OLED 参数 ----
const uint8_t SCREEN_ADDRESS = 0x3C;  // 大多数 0.96 寸是 0x3C，不亮就改 0x3D

/* ==========================================================================
 *  二、全局对象与变量
 * ==========================================================================*/

Adafruit_SSD1306 display(128, 64, &Wire, -1);  // 128x64 屏，-1 表示无复位脚
Servo flapServo;                                // 挡板舵机

// --- 投喂状态机（用状态机而不是 delay，保证倒计时不卡）---
bool feeding = false;              // 是否正在开闸
unsigned long feedStartMs = 0;     // 本次开闸的起始时刻

// --- 定时判断用 ---
bool fedToday[FEED_TIME_COUNT];    // 今天每个时间点是否已经喂过
int lastDay = -1;                  // 上一次记录到的“日”，用来跨天清零

// --- 感应投喂用 ---
unsigned long lastPirFeedMs = 0;   // 上一次感应投喂的时刻
bool pirEverFired = false;         // 是否至少成功感应投喂过一次（决定冷却是否生效）
int pirFeedCount = 0;              // 今天已经感应喂了几次
bool pirLatched = false;           // 本次人体信号是否已经处理过（防止一直高电平反复触发）
unsigned long pirHighSince = 0;    // 高电平开始的时刻

// --- 舵机状态 ---
bool servoOk = false;              // attach 是否成功，失败时 OLED 显示 SVO:--

// --- 无网络时跨天清零用的兜底计时 ---
unsigned long dayStartMs = 0;

// --- 显示/网络 ---
unsigned long lastOledMs = 0;      // 上次刷新 OLED 的时刻
unsigned long lastWifiCheckMs = 0; // 上次检查 WiFi 的时刻

/* ==========================================================================
 *  三、工具函数
 * ==========================================================================*/

/**
 * 获取当前时间。
 * 返回 true 表示时间已有效（联网对时成功）；false 表示还没对时。
 */
bool getNow(struct tm& t) {
  time_t now = time(nullptr);
  // 1600000000 秒 ≈ 2020 年，小于它就说明系统时间还是初始值，没对时成功
  if (now < 1600000000) return false;
  localtime_r(&now, &t);
  return true;
}

/**
 * 把“今天”的计数清空。
 */
void clearDailyCounters() {
  for (uint8_t i = 0; i < FEED_TIME_COUNT; i++) {
    fedToday[i] = false;
  }
  pirFeedCount = 0;
}

/**
 * 跨天清零：日期变化时把“已投喂”标记和感应计数清空。
 */
void resetDailyIfNeeded(int day) {
  if (day != lastDay) {
    lastDay = day;
    clearDailyCounters();
    Serial.printf("[DAY] 进入新的一天 %d 号，计数已清零\n", day);
  }
}

/**
 * 跨天清零的调度入口。
 * 必须放在 loop 里：原来只在定时投喂里清，WiFi 一直连不上时永远不会清零。
 */
void handleDayRollover() {
  struct tm t;
  if (getNow(t)) {
    resetDailyIfNeeded(t.tm_mday);
    return;
  }
  // 没对时成功就没有日期可用，退化成按 24 小时计时兜底
  if (millis() - dayStartMs >= 86400000UL) {
    dayStartMs = millis();
    clearDailyCounters();
    Serial.println("[DAY] 无网络时间，按 24 小时兜底清零");
  }
}

/**
 * 计算下一次投喂：返回是第几个时间点、还剩多少秒。
 * 返回 false 表示还没对时成功。
 */
bool getNextFeed(int& idx, long& secsLeft) {
  struct tm t;
  if (!getNow(t)) return false;

  long nowSec = t.tm_hour * 3600L + t.tm_min * 60 + t.tm_sec;  // 今天已经过去多少秒
  long best = 86401;   // 最坏情况是整整一天（留 1 秒余量，便于判断“一个都没找到”）
  int bestIdx = -1;

  // 第一轮：只在“今天还没喂过”的时间点里找最近的
  for (uint8_t i = 0; i < FEED_TIME_COUNT; i++) {
    if (fedToday[i]) continue;  // 今天已经喂过这个点，跳过

    long target = feedTimes[i].hour * 3600L + feedTimes[i].minute * 60;
    long delta = target - nowSec;
    if (delta <= 0) delta += 86400;  // 今天这个点已过，算到明天的同一时刻

    if (delta < best) {
      best = delta;
      bestIdx = i;
    }
  }

  // 第二轮（兜底）：今天所有点都喂完了，就显示明天最早的那一次
  if (bestIdx < 0) {
    for (uint8_t i = 0; i < FEED_TIME_COUNT; i++) {
      long target = feedTimes[i].hour * 3600L + feedTimes[i].minute * 60;
      long delta = target - nowSec;
      if (delta <= 0) delta += 86400;
      if (delta < best) {
        best = delta;
        bestIdx = i;
      }
    }
  }

  if (bestIdx < 0) return false;  // 时间表是空的

  idx = bestIdx;
  secsLeft = best;
  return true;
}

/**
 * 真正执行一次投喂：舵机转到开闸角度。
 * 关闸由 loop 里的状态机负责，不在这里阻塞。
 */
void startFeed(const char* reason) {
  if (feeding) return;              // 正在开闸就不重复触发
  flapServo.write(SERVO_OPEN_DEG);  // 转开挡板，饲料落下
  feeding = true;
  feedStartMs = millis();
  Serial.printf("[FEED] 开闸，来源：%s\n", reason);
}

/**
 * 定时投喂检查：遍历时间表，命中就触发。
 */
void handleSchedule() {
  struct tm t;
  if (!getNow(t)) return;   // 没对时成功就没有可靠的“现在几点”，直接跳过
  resetDailyIfNeeded(t.tm_mday);

  long nowSec = t.tm_hour * 3600L + t.tm_min * 60 + t.tm_sec;

  for (uint8_t i = 0; i < FEED_TIME_COUNT; i++) {
    if (fedToday[i]) continue;

    long target = feedTimes[i].hour * 3600L + feedTimes[i].minute * 60;
    long passed = nowSec - target;   // 已经超过该时间点多少秒

    // 落在 [0, FEED_WINDOW_S] 窗口内就投喂，并标记今天这个点已完成
    // 正在投喂时不要标记，否则这一次会被吞掉，等下一轮循环再补
    if (passed >= 0 && passed <= FEED_WINDOW_S && !feeding) {
      fedToday[i] = true;
      startFeed("定时");
    }
  }
}

/**
 * 感应投喂检查：带消抖、冷却、每日上限。
 */
void handlePir() {
  bool pirHigh = (digitalRead(PIN_PIR) == HIGH);

  if (pirHigh) {
    if (pirHighSince == 0) pirHighSince = millis();  // 记录电平拉高的起点

    // 电平持续够久 → 认为是一次真实的人体触发
    if (!pirLatched && (millis() - pirHighSince >= PIR_HOLD_MS)) {
      pirLatched = true;  // 标记已处理，避免传感器持续高电平时反复触发

      // HC-SR501 上电后要预热 30~60 秒，这期间输出会乱跳，不能当真
      if (millis() < PIR_WARMUP_MS) {
        Serial.println("[PIR] 传感器预热中，本次忽略");
        return;
      }

      bool cooling = pirEverFired && (millis() - lastPirFeedMs < PIR_COOLDOWN_MS);
      bool overLimit = (pirFeedCount >= PIR_DAILY_LIMIT);
      unsigned long sinceLast = millis() - lastPirFeedMs;

      if (!feeding && !cooling && !overLimit) {
        pirFeedCount++;
        lastPirFeedMs = millis();
        pirEverFired = true;
        startFeed("感应");
      } else if (feeding) {
        Serial.println("[PIR] 正在投喂中，忽略本次触发");
      } else if (cooling) {
        // 冷却期内忽略，这在传感器灵敏度过高时很常见，属于正常现象
        Serial.printf("[PIR] 冷却中，忽略（距上次 %lu 秒）\n", sinceLast / 1000);
      } else {
        Serial.println("[PIR] 已达每日上限，忽略");
      }
    }
  } else {
    // 电平回落：复位，准备迎接下一次触发
    pirHighSince = 0;
    pirLatched = false;
  }
}

/**
 * OLED 刷新（每 200ms 一次，刷新太勤会有闪烁感）。
 */
void renderOled() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  struct tm t;
  bool timeOk = getNow(t);   // 是否已对时成功

  // ---- 第 1 行：大号当前时间 ----
  display.setTextSize(2);
  if (timeOk) {
    char buf[10];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
    display.println(buf);
  } else {
    display.println("--:--:--");
  }

  // ---- 第 2 行：下一次投喂 + 倒计时 ----
  display.setTextSize(1);
  int idx;
  long left;
  if (timeOk && getNextFeed(idx, left)) {
    int hh = left / 3600;
    int mm = (left % 3600) / 60;
    int ss = left % 60;
    char buf[24];
    snprintf(buf, sizeof(buf), "Next %02d:%02d  %02d:%02d:%02d",
             feedTimes[idx].hour, feedTimes[idx].minute, hh, mm, ss);
    display.println(buf);
  } else {
    display.println("Next --:--  waiting NTP");
  }

  // ---- 第 3 行：红外实时电平 + 感应计数 + 舵机通道状态（没有串口也能排查）----
  char line3[22];
  snprintf(line3, sizeof(line3), "PIR:%c %d/%d SVO:%s",
           (digitalRead(PIN_PIR) == HIGH) ? 'H' : 'L',
           pirFeedCount, PIR_DAILY_LIMIT,
           servoOk ? "OK" : "--");
  display.println(line3);

  // ---- 第 4 行：工作状态 ----
  if (feeding) {
    display.println("Status: FEEDING");
  } else {
    display.println("Status: Idle");
  }

  // ---- 第 5 行：IP 地址（方便排查网络）----
  if (WiFi.status() == WL_CONNECTED) {
    display.println(WiFi.localIP().toString().c_str());
  } else {
    display.println("No WiFi(PIR only)");
  }

  display.display();
}

/* ==========================================================================
 *  四、setup()
 * ==========================================================================*/
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n===== ESP32-S2 自动投喂器启动 =====");

  // --- 1. 人体红外引脚：输入模式，下拉保证没信号时是低电平 ---
  pinMode(PIN_PIR, INPUT_PULLDOWN);

  // --- 2. I2C 与 OLED 初始化 ---
  Wire.begin(PIN_SDA, PIN_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("[OLED] 初始化失败：检查接线，或把地址改成 0x3D");
  } else {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("Feed Feeder");
    display.println("Starting...");
    display.display();
  }

  // --- 3. 舵机初始化：先摆到关闸位置，防止上电瞬间出料口敞开 ---
  flapServo.setPeriodHertz(50);                 // SG90 标准 50Hz
  int servoCh = flapServo.attach(PIN_SERVO, 500, 2400);  // 脉宽范围，抖动可微调
  servoOk = flapServo.attached();               // attach 失败时这里是 false
  Serial.printf("[SERVO] attach 返回 %d，attached=%d\n", servoCh, servoOk ? 1 : 0);
  flapServo.write(SERVO_CLOSE_DEG);
  delay(600);

  // --- 3.1 上电自检：开闸 -> 关闸，肉眼确认舵机这一路是通的 ---
  if (SERVO_SELF_TEST_ON_BOOT) {
    Serial.println("[SERVO] 自检：开闸");
    flapServo.write(SERVO_OPEN_DEG);
    delay(SERVO_SELF_TEST_MS);
    Serial.println("[SERVO] 自检：关闸");
    flapServo.write(SERVO_CLOSE_DEG);
    delay(SERVO_SELF_TEST_MS);
  }
  Serial.println("[SERVO] 已归位到关闸角度");

  // --- 4. 清空“已投喂”标记 ---
  for (uint8_t i = 0; i < FEED_TIME_COUNT; i++) fedToday[i] = false;

  // --- 5. 连接 WiFi（最多等 15 秒，不成功也不影响舵机本地逻辑）---
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("[WIFI] 连接中");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[WIFI] 已连接，IP: ");
    Serial.println(WiFi.localIP());
    // 配置时区和 NTP 服务器：CST-8 表示东八区（北京时间）
    configTzTime("CST-8", "ntp.aliyun.com", "ntp1.aliyun.com", "pool.ntp.org");
    Serial.println("[NTP] 正在对时...");
  } else {
    Serial.println("[WIFI] 未连接，时间功能不可用，仅感应投喂可用");
  }

  display.clearDisplay();
  display.display();
}

/* ==========================================================================
 *  五、loop() —— 全程非阻塞，任何一步都不能用长 delay
 * ==========================================================================*/
void loop() {
  // --- 1. 投喂状态机：开闸到时间就关闸 ---
  if (feeding && (millis() - feedStartMs >= FEED_OPEN_MS)) {
    flapServo.write(SERVO_CLOSE_DEG);
    feeding = false;
    Serial.println("[FEED] 关闸完成");
  }

  // --- 1.5 跨天清零（放在这里，不依赖 WiFi 是否连上）---
  handleDayRollover();

  // --- 2. 定时投喂检查 ---
  handleSchedule();

  // --- 3. 感应投喂检查 ---
  handlePir();

  // --- 3.5 调试用：观察 GPIO4 有没有收到信号 ---
  // 电平一变化就打印；没变化时每 3 秒也报一次，方便确认程序还活着。
  // 排查完可以整段删掉，不影响功能。
  static int lastDbgLevel = -1;
  static unsigned long lastDbgMs = 0;
  int dbgLevel = digitalRead(PIN_PIR);
  if (dbgLevel != lastDbgLevel || millis() - lastDbgMs > 3000) {
    lastDbgMs = millis();
    lastDbgLevel = dbgLevel;
    Serial.printf("[DBG] GPIO%d = %s  count=%d\n",
                  PIN_PIR, dbgLevel ? "HIGH" : "LOW", pirFeedCount);
  }

  // --- 4. WiFi 掉线重连 + 补对时（每 30 秒检查一次，不阻塞）---
  if (millis() - lastWifiCheckMs > 30000) {
    lastWifiCheckMs = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[WIFI] 掉线，尝试重连...");
      WiFi.reconnect();
    } else {
      // 已经联网但时间还没对上（比如开机时 WiFi 没连上），这里补一次对时
      struct tm tmp;
      if (!getNow(tmp)) {
        Serial.println("[NTP] 补对时...");
        configTzTime("CST-8", "ntp.aliyun.com", "ntp1.aliyun.com", "pool.ntp.org");
      }
    }
  }

  // --- 5. OLED 每 200ms 刷新一次 ---
  if (millis() - lastOledMs > 200) {
    lastOledMs = millis();
    renderOled();
  }

  // 给系统一点空转时间，喂看门狗 / 处理 WiFi 后台任务
  delay(5);
}
