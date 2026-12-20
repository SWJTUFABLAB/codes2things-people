// ============================================================
// 像素桌宠 ·【AP 版 · 演示用】状态机 + 体感 + 双按键 + 滚字 + 中文
// 板子自己发射热点「PixelPet / 密码 12345678」，手机或电脑连上后
// 浏览器开 http://192.168.4.1 —— 发消息/备忘录/起名/喂食/切滚字模式
//          全面支持中文：内置 16x16 宋体点阵字库 pet-font.h（约 128KB flash，
//          GB2312 一级 3755 字 + 常用标点，本机 PIL 自动生成）
//
// 硬件 = 现有全部零件：LOLIN S2 Mini + 合宙 1.8" ST7735S(128x160)
//        + MPU-6050 + SX27 电源键(GPIO4) + SX14 喂食键(GPIO6)
// 接线总表与 power-switch.ino 完全一致，一根线都不用动。
//
// Arduino IDE：Board = LOLIN S2 Mini，USB CDC On Boot = Enabled
// 库：Adafruit GFX + Adafruit ST7735（已装好），其余板包自带。
//     ★ 不用任何 MPU6050 第三方库。
//
// ── 阈值（2026-12-10 mpu-calib v3 实测标定，勿再猜）────────────
//   慢倾斜噪声 Jpk 0.09~0.23（手持抖动已含在内）
//   轻敲屏幕   Jpk 1.42 → TAP_J  = 0.90（取实测 0.63 倍）
//   摇一摇     Jpk 2.90 → SHAKE_J= 1.45（取实测 0.50 倍）+ 换向判据
//   倾斜 dx 0.25 压线    → TILT_G = 0.30（留余量防误歪头）
//   装外壳后无需重新标定（标定时就是手持测的）。
//
// ── 状态机（对应 desktop-pet.html 原型）────────────────────────
//   IDLE   静置：每 3~6s 随机眨眼，每 5 次眨眼打哈欠
//   TILT   歪头：脸随相对基线的 dx/dy 偏移（平放立放都成立）
//   SHAKE  炸毛：摇一摇触发，随机表情 + 星星 1.5s
//   TAP    吓一跳：单发尖峰（300ms 内无第二下）触发，瞪圆眼 1s
//          ★ 摇/拍靠「时间形态」区分：600ms 内换向≥2次=摇，孤立尖峰=拍
//   EAT    喂食(SX14)：眯眼笑 + YUM! 0.8s
//   SLEEP  60s 无交互睡着：闭眼 + Zzz + 背光调暗；拍/摇/短按电源键唤醒
//   滚字是独立显示层，不影响状态机；默认一直循环滚（不换内容滚到底重来）
//   电源：长按 1.5s 关机（渐暗+刷黑+深度睡眠），短按开机/唤醒；
//         RTC 域上拉 + 误唤醒兜底保留（yellow 诊断码已按约定删除）
//
// ── 串口命令（115200，行结尾选「换行符 NL」）───────────────────
//   直接打字回车 = 发消息滚字（★ 6c 起支持中文，串口粘贴中文即可）
//   m0 / m1 / m2 = 滚字模式：一直循环 / 左右来回 / 只滚一次
//   s:cat/rabbit/ghost/robot = 换皮肤（猫/兔/幽灵/机器人，存 NVS）
//   t:0 / t:1 / t:2 = 屏幕色板 BLACKTAB/GREENTAB/REDTAB（治底色偏蓝，
//                     存 NVS 重启生效；试到不偏色为止）
//   n:名字        = 起名（存 NVS，关机不丢；支持中文，最多 8 个汉字）
//   memo:文字     = 备忘录：按像素自动折行 ≤3 行固定显示在中部
//                   （汉字每行 7 个、英文每行约 18 字符），存 NVS 关机不丢；
//                   memo:（空）= 清除；有备忘录时小脸缩小继续动画
// ── AP 热点网页（6c 新增）──────────────────────────────────────
//   SSID PixelPet / 密码 12345678 → 浏览器 http://192.168.4.1
//   消息、备忘录、起名、喂食、滚字模式，全支持中文；网页由板子自身提供，
//   不依赖教室 WiFi。关机（深度睡眠）前自动关 AP，电流降下来。
//   注意：按 RST 或重开串口会重跑 setup（重新采基线约 2 秒别碰）。
// ============================================================

#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "pet-font.h"
#include <math.h>
#include "esp_sleep.h"
#include "esp_system.h"
#include "driver/rtc_io.h"
#include "driver/gpio.h"

// ── 引脚（接线总表不变）────────────────────────────────────────
#define PIN_TFT_CS  12
#define PIN_TFT_DC   5
#define PIN_TFT_RST  3
#define PIN_BL       2     // 背光 PWM（LEDC）
#define PIN_SDA     33
#define PIN_SCL     35
#define PIN_KEY      4     // SX27 电源键，RTC_GPIO4，可唤醒深度睡眠
#define PIN_FEED     6     // SX14 喂食键

// ── 阈值 / 时间常量（实测标定）─────────────────────────────────
#define TILT_G       0.30f
#define TAP_J        0.90f
#define SHAKE_J      1.45f
#define SHAKE_TAP_GAP_MS  300   // 两下间隔小于此 = 不是孤立尖峰（归入摇）
#define SHAKE_WIN_MS      600   // 换向判据时间窗
#define SLEEP_MS     60000UL  // 60s 无交互睡着
#define LONG_PRESS_MS 1500UL
#define FAST_MS      5        // 200Hz 高速采样
#define UI_MS        60       // 屏幕刷新 ~16fps
#define BL_ON        255
#define BL_DIM       40       // 睡着时的背光
#define MPU_ADDR     0x68
#define ST77XX_PINK  0xFDB8   // 自定义粉色（库里没有现成的）
#define ST77XX_NAVY  0x000F   // 自定义深蓝夜空

Adafruit_ST7735 tft = Adafruit_ST7735(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
Preferences prefs;
WebServer  server(80);     // AP 网页控制台（6c）

// ── 背光 LEDC（ESP32 无 analogWrite，2.x/3.x API 兼容）────────
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  #define BL_INIT()  ledcAttach(PIN_BL, 5000, 8)
  #define BL_SET(d)  ledcWrite(PIN_BL, (d))
#else
  #define BL_INIT()  do { ledcSetup(0, 5000, 8); ledcAttachPin(PIN_BL, 0); } while (0)
  #define BL_SET(d)  ledcWrite(0, (d))
#endif

// ── 桌宠状态机 ─────────────────────────────────────────────────
enum PetState : uint8_t { ST_IDLE, ST_TILT, ST_SHAKE, ST_TAP, ST_EAT, ST_SLEEP };
PetState st = ST_IDLE;
uint32_t stUntil = 0;          // 瞬态（SHAKE/TAP/EAT）结束时刻
uint32_t lastAct = 0;          // 最近一次交互，超过 SLEEP_MS 入睡
uint8_t  shakeExpr = 0;        // 炸毛时随机表情 0..2
uint8_t  pokeCount = 0;

// 眨眼 / 哈欠
bool     blinking   = false;
uint32_t blinkEnd   = 0;
uint32_t nextBlink  = 0;
uint8_t  blinkCount = 0;
uint32_t yawnEnd    = 0;

// ── MPU 数据（沿用 mpu-calib v3 验证过的算法）──────────────────
float ax0 = 0, ay0 = 0, az0 = 1;              // 上电基线（当前姿态）
float slowX = 0, slowY = 0, slowZ = 1;        // 慢跟随基线（0.03 @5ms ≈165ms）
float dAx = 0, dAy = 0;                       // 相对静态基线（倾斜量）
float jerk = 0;                               // 快变冲击量
bool  i2cOK = false;

// 冲击模式识别（区分拍 / 摇）
uint32_t lastPulseT = 0;
int8_t   lastSign   = 0;
uint8_t  reversals  = 0;
bool     pendingTap = false;
uint32_t pendingTapT = 0;

// ── 滚字（独立显示层，三模式）──────────────────────────────────
char     msg[96] = "";     // 扩容：30 个汉字（UTF-8 每字 3 字节）
bool     msgActive = false;
uint8_t  scrollMode = 0;    // 0=一直循环(默认) 1=左右来回 2=只滚一次
int16_t  msgX = 128;
int8_t   msgDir = -1;
uint16_t msgW = 0;

// ── 顶部提示 / 名字 ────────────────────────────────────────────
char     topFlash[12] = "";
uint16_t topFlashCol  = ST77XX_YELLOW;
uint32_t topFlashEnd  = 0;
char     petName[25]  = "";    // 最多 8 个汉字
uint8_t  petSkin      = 0;     // 皮肤：0猫 1兔 2幽灵 3机器人（NVS 持久化）
bool     petDirty     = true;  // 换肤后强制整脸重绘一次
uint8_t  tabSel       = 0;     // 屏幕色板 0黑/1绿/2红（NVS，t:0/1/2 切换）

// ── 备忘录（固定显示 ≤3 行，NVS 持久化）───────────────────────
char    memoRaw[128]  = "";
char    memoLines[3][100];
uint8_t memoCount    = 0;
bool    memoActive   = false;

// ══ MPU 底层 ══════════════════════════════════════════════════
void mpuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission(true);
}

// 读三轴加速度（±2g 量程，16384 LSB/g —— 与标定时一致）
bool readAccel(float &ax, float &ay, float &az) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  Wire.requestFrom(MPU_ADDR, 6, true);
  if (Wire.available() < 6) return false;
  int16_t rx = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t ry = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t rz = (int16_t)((Wire.read() << 8) | Wire.read());
  ax = rx / 16384.0f;
  ay = ry / 16384.0f;
  az = rz / 16384.0f;
  return true;
}

// 采样 20 次 × 50ms = 1s 求平均 → 当前姿态基线
void calibrateBaseline() {
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(28, 76); tft.print("CALIBRATING...");

  float sx = 0, sy = 0, sz = 0;
  int n = 0;
  for (int i = 0; i < 20; i++) {
    float a, b, c;
    if (readAccel(a, b, c)) { sx += a; sy += b; sz += c; n++; }
    delay(50);
  }
  if (n > 0) { ax0 = sx / n; ay0 = sy / n; az0 = sz / n; }
  // ★ 慢跟随基线也从基线起步，否则上电瞬间会误报一串 TAP
  slowX = ax0; slowY = ay0; slowZ = az0;

  Serial.print(">> baseline ax0="); Serial.print(ax0, 2);
  Serial.print(" ay0=");             Serial.print(ay0, 2);
  Serial.print(" az0=");             Serial.print(az0, 2);
  Serial.print(" samples=");         Serial.println(n);
  if (n == 0) Serial.println(">> I2C FAILED - check 0x68 / SDA33 / SCL35");
}

// ══ 中文字库渲染（pet-font.h，按 Unicode 二分查找）════════════
// ASCII → GFX 5x7（宽 6px）；汉字/全角 → 16x16 字模（宽 16px）
int16_t hanziIndex(uint16_t cp) {
  int lo = 0, hi = HANZI_COUNT - 1;
  while (lo <= hi) {
    int mid = (lo + hi) >> 1;
    uint16_t u = pgm_read_word(&hanziUnicode[mid]);
    if (u == cp) return mid;
    if (u < cp) lo = mid + 1; else hi = mid - 1;
  }
  return -1;
}

// 读一个 UTF-8 字符：返回码点，len = 消耗字节数（非法序列按 1 字节跳过）
uint16_t utf8Next(const char *s, uint8_t &len) {
  uint8_t c = (uint8_t)s[0];
  if (c < 0x80) { len = 1; return c; }
  if ((c & 0xE0) == 0xC0 && (uint8_t)s[1]) {
    len = 2; return ((uint16_t)(c & 0x1F) << 6) | ((uint8_t)s[1] & 0x3F);
  }
  if ((c & 0xF0) == 0xE0 && (uint8_t)s[1] && (uint8_t)s[2]) {
    len = 3;
    return ((uint16_t)(c & 0x0F) << 12) | (((uint16_t)((uint8_t)s[1] & 0x3F)) << 6)
           | ((uint8_t)s[2] & 0x3F);
  }
  len = 1; return 0xFFFD;
}

uint16_t glyphW(uint16_t cp) { return cp < 0x80 ? 6 : 16; }

int16_t textWidthUtf8(const char *s) {
  int16_t w = 0;
  while (*s) { uint8_t l; uint16_t cp = utf8Next(s, l); w += glyphW(cp); s += l; }
  return w;
}

void drawTextUtf8(const char *s, int16_t x, int16_t y, uint16_t color) {
  while (*s) {
    uint8_t l; uint16_t cp = utf8Next(s, l);
    if (cp < 0x80) {
      tft.drawChar(x, y, cp, color, ST77XX_BLACK, 1);
      x += 6;
    } else {
      int16_t i = hanziIndex(cp);
      if (i < 0) tft.fillRect(x, y + 8, 12, 2, color);   // 字库没有的字画一短横
      else       tft.drawBitmap(x, y, &hanziFont[i * 32], 16, 16, color);
      x += 16;
    }
    s += l;
  }
}

// ══ 事件 ══════════════════════════════════════════════════════
void flashTop(const char *s, uint16_t col, uint32_t ms = 1200) {
  strncpy(topFlash, s, sizeof(topFlash) - 1);
  topFlash[sizeof(topFlash) - 1] = 0;
  topFlashCol = col;
  topFlashEnd = millis() + ms;
}

void wakePet() {
  st = ST_IDLE;
  stUntil = 0;
  lastAct = millis();
  BL_SET(BL_ON);
  nextBlink = millis() + 2500;
}

void onTap() {
  if (st == ST_SLEEP) { wakePet(); flashTop("WAKE UP~", ST77XX_CYAN); }
  else { st = ST_TAP; stUntil = millis() + 1000; lastAct = millis(); flashTop("!", ST77XX_RED, 900); }
  Serial.println(">> TAP (scared)");
}

void onShake() {
  if (st == ST_SLEEP) { wakePet(); flashTop("WAKE UP~", ST77XX_CYAN); }
  else { st = ST_SHAKE; stUntil = millis() + 1500; shakeExpr = random(3); lastAct = millis(); }
  Serial.println(">> SHAKE (excited)");
}

// ══ 皮肤（换造型，NVS 持久化）═════════════════════════════════
// 0=猫 1=兔 2=幽灵 3=机器人；串口 s:cat / 网页下拉切换
static const char *SKIN_NAME[4] = {"CAT", "RABBIT", "GHOST", "ROBOT"};

void setSkin(uint8_t s) {
  if (s > 3) return;
  petSkin = s;
  prefs.putInt("skin", petSkin);
  petDirty = true;                        // 强制整脸重绘
  Serial.print(">> skin: "); Serial.println(SKIN_NAME[petSkin]);
  flashTop(SKIN_NAME[petSkin], ST77XX_MAGENTA, 1000);
}

// ══ 高速采样（每 5ms，只算数不发串口）══════════════════════════
void sampleFast() {
  float ax, ay, az;
  if (!readAccel(ax, ay, az)) { i2cOK = false; return; }
  i2cOK = true;

  slowX += (ax - slowX) * 0.03f;
  slowY += (ay - slowY) * 0.03f;
  slowZ += (az - slowZ) * 0.03f;

  float jx = ax - slowX, jy = ay - slowY, jz = az - slowZ;
  jerk = sqrtf(jx * jx + jy * jy + jz * jz);
  dAx = ax - ax0;
  dAy = ay - ay0;

  // ── 冲击模式识别：孤立尖峰 = 拍；600ms 内换向 ≥2 = 摇 ──
  uint32_t now = millis();
  if (jerk > TAP_J) {
    int8_t sign;
    if (fabsf(jx) >= fabsf(jy)) sign = (jx > 0) ? 1 : -1;
    else                        sign = (jy > 0) ? 1 : -1;
    if (now - lastPulseT >= SHAKE_WIN_MS) reversals = 0;
    if (lastSign != 0 && sign != lastSign && now - lastPulseT < SHAKE_WIN_MS) reversals++;
    lastSign = sign;
    lastPulseT = now;

    if (pendingTap && now - pendingTapT < SHAKE_TAP_GAP_MS) pendingTap = false; // 第二下很快来，不是单发
    if (reversals >= 2) {
      reversals = 0; lastSign = 0; pendingTap = false;
      onShake();
    } else {
      pendingTap = true;
      pendingTapT = now;
    }
  }
}

// ══ 绘图 ══════════════════════════════════════════════════════
void eyeNormal(int x, int y, uint16_t c) { tft.fillRoundRect(x, y, 16, 24, 7, c); }
void eyeClosed(int x, int y, uint16_t c) { tft.fillRect(x, y + 11, 16, 3, c); }
void eyeWide(int x, int y, uint16_t c)   { tft.fillCircle(x + 8, y + 12, 11, c);
                               tft.fillCircle(x + 8, y + 12, 5, ST77XX_BLACK); }
void eyeHappy(int x, int y, uint16_t c)  { tft.fillRoundRect(x, y + 13, 16, 9, 4, c); }
void eyeXX(int x, int y, uint16_t c) {
  for (int i = -1; i <= 1; i++) {
    tft.drawLine(x,       y + 2 + i, x + 15, y + 22 + i, c);
    tft.drawLine(x + 15,  y + 2 + i, x,      y + 22 + i, c);
  }
}

void drawPet(uint32_t now) {
  bool closed = false, wide = false, happy = false, xx = false;
  int ox = 0, oy = 0;
  bool bigMouth = false, oMouth = false, smile = false;

  switch (st) {
    case ST_IDLE:
      closed = blinking || now < yawnEnd;
      bigMouth = now < yawnEnd;
      break;
    case ST_TILT:                       // 歪头：脸往倾斜方向偏
      ox = constrain((int)(dAx * 45), -14, 14);
      oy = constrain((int)(dAy * 35), -10, 10);
      break;
    case ST_SHAKE:                      // 炸毛：随机表情
      xx    = (shakeExpr == 0);
      happy = (shakeExpr == 1);
      wide  = (shakeExpr == 2);
      break;
    case ST_TAP:
      wide = true; oMouth = true;       // 吓一跳：瞪圆眼 + 小圆嘴
      break;
    case ST_EAT:
      happy = true; smile = true;       // 吃饱：眯眼 + 微笑
      break;
    case ST_SLEEP:
      closed = true;
      break;
  }

  // 皮肤各自的"活"细节相位（进签名，动了就重绘）
  const bool memo = memoActive;
  const uint8_t wag = (petSkin == 0 && !memo) ? (uint8_t)((now / 500) % 2) : 0; // 猫尾摆
  const uint8_t bob = (petSkin == 2 && !memo) ? (uint8_t)((now / 300) % 2) : 0; // 幽灵漂浮
  const uint8_t ant = (petSkin == 3)          ? (uint8_t)((now / 400) % 2) : 0; // 机器人天线灯
  const uint8_t tw  = (uint8_t)((now / 700) % 2);                              // 星星闪烁

  // 只在画面真正变化时重绘（防 SPI 刷屏闪烁）
  char sig[48];
  snprintf(sig, sizeof(sig), "%d%d%d%d%d%d%d%d%d%d%d%d%d%d%d",
           (int)st, closed, wide, happy, xx, ox / 2, oy / 2, (int)petSkin,
           st == ST_SLEEP ? (int)((now / 400) % 3) : 0,
           st == ST_SHAKE ? (int)((now / 150) % 2) : 0,
           memo ? 1 : 0, wag, bob, ant, tw);
  static char lastSig[48] = "";
  if (!petDirty && strcmp(sig, lastSig) == 0) return;
  strcpy(lastSig, sig);
  petDirty = false;

  // 有备忘录：小脸压缩到上半屏（y 30~88），中部让给备忘录，底栏滚字不变
  const int dy = memo ? -24 : 0;                       // 五官整体上移
  const int topY = 30;                                 // 脸区顶部（耳朵/外壳从这里长出来）
  if (petSkin == 2) oy += bob;                         // 幽灵：五官跟头一起漂
  // ── 状态氛围背景（取代黑底）：随状态变色 + 贴边星星/月亮 ──
  uint16_t bg = ST77XX_NAVY;                          // 待机：深蓝夜空
  if      (st == ST_SLEEP) bg = 0x0006;               // 睡觉：近黑
  else if (st == ST_TAP)   bg = 0x6000;               // 吓一跳：暗红
  else if (st == ST_EAT)   bg = 0x8208;               // 喂食：暗粉
  else if (st == ST_TILT)  bg = 0x0012;               // 歪头：偏青
  else if (st == ST_SHAKE) bg = ((now / 150) % 2) ? 0x7800 : 0x2000; // 炸毛红光闪
  tft.fillRect(0, 30, 128, memo ? 58 : 114, bg);
  if (st == ST_SLEEP) {                               // 月亮 + 星
    tft.fillCircle(108, 44, 7, ST77XX_YELLOW);
    tft.fillCircle(112, 41, 6, bg);
    tft.fillRect(14, 36, 2, 2, ST77XX_WHITE);
    tft.fillRect(20, 48, 1, 1, tw ? ST77XX_WHITE : bg);
  } else {                                            // 夜空星星（两颗慢闪）
    tft.fillRect(10, 36, 2, 2, ST77XX_WHITE);
    tft.fillRect(116, 40, 2, 2, tw ? ST77XX_WHITE : bg);
    tft.fillRect(16, 46, 1, 1, ST77XX_WHITE);
    tft.fillRect(112, 50, 1, 1, tw ? ST77XX_WHITE : bg);
    tft.fillRect(8, 128, 1, 1, tw ? ST77XX_WHITE : bg);
    tft.fillRect(118, 132, 1, 1, ST77XX_WHITE);
  }

  // 五官颜色随皮肤：幽灵白脸黑五官，机器人黄五官
  const uint16_t fc = (petSkin == 2) ? ST77XX_BLACK
                    : (petSkin == 3) ? 0xFD20          // 黄
                    : ST77XX_CYAN;

  // ── 头部造型（画在五官之前）───────────────────────────────
  if (petSkin == 0) {                  // 猫：三角耳 + 胡须 + 摆尾
    tft.fillTriangle(24, topY + 18, 30, topY, 44, topY + 10, ST77XX_ORANGE);
    tft.fillTriangle(104, topY + 18, 98, topY, 84, topY + 10, ST77XX_ORANGE);
    tft.fillTriangle(28, topY + 14, 32, topY + 5, 40, topY + 11, ST77XX_PINK);
    tft.fillTriangle(100, topY + 14, 96, topY + 5, 88, topY + 11, ST77XX_PINK);
    for (int i = 0; i < 3; i++) {      // 胡须
      tft.drawLine(12, 82 + i * 4, 20, 84 + i * 4, ST77XX_ORANGE);
      tft.drawLine(116, 82 + i * 4, 108, 84 + i * 4, ST77XX_ORANGE);
    }
    if (!memo) {                       // 尾巴慢摆（备忘录模式没地方，收起）
      const int tx = wag ? 4 : 0;
      tft.drawLine(106, 124, 116 + tx, 108, ST77XX_ORANGE);
      tft.drawLine(107, 124, 117 + tx, 108, ST77XX_ORANGE);
      tft.fillCircle(116 + tx, 106, 3, ST77XX_ORANGE);
    }
  } else if (petSkin == 1) {           // 兔：长耳（备忘录模式折短）
    const int eh = memo ? 8 : 26;
    tft.fillRoundRect(36, topY, 12, eh, 5, ST77XX_WHITE);
    tft.fillRoundRect(80, topY, 12, eh, 5, ST77XX_WHITE);
    tft.fillRoundRect(39, topY + 2, 6, eh - 4, 3, ST77XX_PINK);
    tft.fillRoundRect(83, topY + 2, 6, eh - 4, 3, ST77XX_PINK);
  } else if (petSkin == 2) {           // 幽灵：白色圆头 + 波浪下摆
    const int gh = memo ? 54 : 96;
    const int gr = memo ? 6 : 8;
    tft.fillRoundRect(26, topY + 2 + bob, 76, gh, 20, ST77XX_WHITE);
    const int by = topY + 2 + gh - gr + bob;
    for (int i = 0; i < 4; i++) tft.fillCircle(34 + i * 20, by, gr, ST77XX_WHITE);
  } else {                             // 机器人：方壳 + 天线（灯闪）+ 铆钉
    const int hy = memo ? topY + 2 : topY + 8;
    const int hh = memo ? 54 : 96;
    tft.drawRect(24, hy, 80, hh, 0x6B4D);
    if (!memo) {
      tft.drawLine(63, topY + 4, 63, topY + 8, 0x6B4D);
      tft.fillCircle(63, topY + 4, 2, ant ? ST77XX_RED : ST77XX_YELLOW);
    }
    tft.fillCircle(28, hy + 4, 2, ST77XX_YELLOW);
    tft.fillCircle(100, hy + 4, 2, ST77XX_YELLOW);
    tft.fillCircle(28, hy + hh - 4, 2, ST77XX_YELLOW);
    tft.fillCircle(100, hy + hh - 4, 2, ST77XX_YELLOW);
  }

  int exL = 36 + ox, exR = 76 + ox, ey = 58 + oy + dy;
  if (closed)      { eyeClosed(exL, ey, fc); eyeClosed(exR, ey, fc); }
  else if (wide)   { eyeWide(exL, ey, fc);   eyeWide(exR, ey, fc);   }
  else if (happy)  { eyeHappy(exL, ey, fc);  eyeHappy(exR, ey, fc);  }
  else if (xx)     { eyeXX(exL, ey, fc);     eyeXX(exR, ey, fc);     }
  else             { eyeNormal(exL, ey, fc); eyeNormal(exR, ey, fc); }

  // 腮红（机器人没有）
  if (petSkin != 3) {
    tft.fillRect(22 + ox, 86 + oy + dy, 8, 5, ST77XX_RED);
    tft.fillRect(98 + ox, 86 + oy + dy, 8, 5, ST77XX_RED);
  }

  // 嘴
  if      (bigMouth) tft.fillCircle(64, 102 + dy, 9, fc);   // 哈欠
  else if (oMouth)   tft.fillCircle(64, 102 + dy, 6, fc);   // 吓一跳
  else if (smile)    tft.fillRoundRect(52, 98 + dy, 24, 6, 3, fc);
  else               tft.fillRoundRect(57, 100 + dy, 14, 4, 2, fc);
  if (petSkin == 1 && smile && !bigMouth)                   // 兔兔吃到了：露出牙
    tft.fillRect(60, 104 + dy, 8, 4, ST77XX_WHITE);

  if (st == ST_SLEEP) {           // Zzz 慢慢飘（幽灵白脸换青色才看得见）
    uint8_t ph = (now / 400) % 3;
    tft.setTextSize(1);
    tft.setTextColor(petSkin == 2 ? ST77XX_CYAN : ST77XX_WHITE);
    tft.setCursor(94,  100 + dy - ph * 14);             tft.print("Z");
    tft.setCursor(104, 108 + dy - ((ph + 1) % 3) * 14); tft.print("z");
    tft.setCursor(112, 96  + dy - ((ph + 2) % 3) * 14); tft.print("z");
  }
  if (st == ST_SHAKE) {           // 冒星星
    if ((now / 150) % 2) {
      tft.fillRect(16, 34, 4, 4, ST77XX_YELLOW);
      tft.fillRect(108, 34, 4, 4, ST77XX_YELLOW);
      tft.fillRect(8, 74, 3, 3, ST77XX_YELLOW);
      tft.fillRect(117, 80, 3, 3, ST77XX_YELLOW);
    }
  }
}

void drawName() {
  tft.fillRect(0, 14, 128, 16, ST77XX_BLACK);          // 名字区 y14~30
  if (petName[0]) drawTextUtf8(petName, 6, 14, ST77XX_CYAN);
}

void drawTop(uint32_t now) {
  tft.fillRect(0, 2, 128, 11, ST77XX_BLACK);
  tft.setTextSize(1);
  if (now < topFlashEnd) {
    tft.setTextColor(topFlashCol);
    tft.setCursor(6, 3);
    tft.print(topFlash);
    return;
  }
  const char *w = "IDLE";
  uint16_t c = ST77XX_GREEN;
  switch (st) {
    case ST_TILT:  w = "TILT";   c = ST77XX_CYAN;    break;
    case ST_SHAKE: w = "EXCITE"; c = ST77XX_YELLOW;  break;
    case ST_TAP:   w = "SCARED"; c = ST77XX_RED;     break;
    case ST_EAT:   w = "EAT";    c = ST77XX_GREEN;   break;
    case ST_SLEEP: w = "SLEEP";  c = ST77XX_ORANGE;  break;
    default: break;
  }
  tft.setTextColor(c);
  tft.setCursor(6, 3);
  tft.print(w);
}

// ══ 滚字 ══════════════════════════════════════════════════════
void startMsg(const char *s, int8_t mode = -1) {
  lastAct = millis();                     // 收到消息也算一次交互（不打断睡眠回睡）
  strncpy(msg, s, sizeof(msg) - 1);
  msg[sizeof(msg) - 1] = 0;
  msgActive = (msg[0] != 0);
  msgX = 128;
  msgDir = -1;
  msgW = 0;
  if (msgActive) msgW = textWidthUtf8(msg);   // 汉字 16px / ASCII 6px
  if (mode >= 0) scrollMode = (uint8_t)mode;
}

void updateScroll() {
  if (!msgActive) return;
  tft.fillRect(0, 144, 128, 16, ST77XX_BLACK);

  if (scrollMode == 1 && msgW <= 116) {          // 左右来回（短句）
    msgX += msgDir * 4;
    if (msgX < 2)          { msgX = 2;          msgDir = 1;  }
    if (msgX + msgW > 126) { msgX = 126 - msgW; msgDir = -1; }
  } else {                                       // 循环滚 / 超长句退化为循环
    msgX -= 4;
    if (msgX + (int16_t)msgW < 0) {
      if (scrollMode == 2) {                     // 只滚一次
        msgActive = false;
        tft.fillRect(0, 144, 128, 16, ST77XX_BLACK);
        return;
      }
      msgX = 128;                                // 循环：出屏后从右重来
    }
  }
  drawTextUtf8(msg, msgX, 144, ST77XX_WHITE);   // 汉字正好占满 144~160 底栏
}

// ══ 备忘录 ════════════════════════════════════════════════════
// 备忘录区 y88~144：分隔线 y89，3 行，行起点 y92 + i*17（汉字 16px 正好放下）
// 按像素折行：汉字 16px、ASCII 6px，每行最多 112px；ASCII 优先在空格断行
void drawMemo() {
  tft.fillRect(0, 88, 128, 56, ST77XX_BLACK);
  if (!memoActive) return;
  tft.drawFastHLine(0, 89, 128, ST77XX_CYAN);
  for (uint8_t i = 0; i < memoCount; i++)
    drawTextUtf8(memoLines[i], 6, 92 + i * 17, ST77XX_WHITE);
}

void setMemo(const char *txt) {
  strncpy(memoRaw, txt, sizeof(memoRaw) - 1);
  memoRaw[sizeof(memoRaw) - 1] = 0;
  memoActive = (memoRaw[0] != 0);
  memoCount = 0;
  if (memoActive) {
    const char *p = memoRaw;
    while (*p && memoCount < 3) {
      int16_t w = 0; uint8_t n = 0, lastSpace = 0;
      while (p[n]) {
        uint8_t l; uint16_t cp = utf8Next(p + n, l);
        if (w + glyphW(cp) > 112) break;
        if (cp == ' ') lastSpace = n;
        w += glyphW(cp); n += l;
      }
      if (n == 0) break;
      if (p[n] && lastSpace > 0) n = lastSpace;    // 断在词中间 → 退到空格
      memcpy(memoLines[memoCount], p, n);
      if (memoLines[memoCount][n - 1] == ' ') n--; // 去行尾空格
      memoLines[memoCount][n] = 0;
      memoCount++;
      p += n;
      while (*p == ' ') p++;
    }
    if (*p) Serial.println(">> memo truncated: max 3 lines");
  }
  prefs.putString("memo", memoRaw);        // 存 NVS，关机不丢
  drawMemo();
}

// ══ 串口命令 ══════════════════════════════════════════════════
void handleLine(const char *line) {
  if (!line[0]) return;

  if (line[0] == 'm' && line[1] >= '0' && line[1] <= '2' && line[2] == 0) {
    scrollMode = line[1] - '0';
    static const char *names[3] = {"LOOP", "PINGPONG", "ONCE"};
    Serial.print(">> scroll mode: "); Serial.println(names[scrollMode]);
    flashTop(names[scrollMode], ST77XX_CYAN, 900);
    return;
  }
  if (line[0] == 'n' && line[1] == ':') {
    char nm[25]; uint8_t j = 0;
    for (uint8_t i = 2; line[i] && j < 24; i++)
      if ((uint8_t)line[i] >= 0x20) nm[j++] = line[i];   // 允许中文（UTF-8）
    nm[j] = 0;
    strcpy(petName, nm);
    prefs.putString("name", petName);
    drawName();
    Serial.print(">> name: "); Serial.println(petName);
    flashTop("NAMED!", ST77XX_CYAN, 900);
    return;
  }
  if (line[0] == 't' && line[1] == ':' && line[2] && !line[3]) {   // t:0/1/2 色板
    const int t = line[2] - '0';
    if (t <= 2) {
      prefs.putInt("tab", t);
      Serial.println(">> tab saved, restarting...");
      delay(400);
      ESP.restart();
    }
    return;
  }
  if (line[0] == 's' && line[1] == ':') {          // s:cat/rabbit/ghost/robot
    const char *nm = line + 2;
    if      (!strcmp(nm, "cat"))    setSkin(0);
    else if (!strcmp(nm, "rabbit")) setSkin(1);
    else if (!strcmp(nm, "ghost"))  setSkin(2);
    else if (!strcmp(nm, "robot"))  setSkin(3);
    else Serial.println(">> skins: cat / rabbit / ghost / robot");
    return;
  }
  if (strncmp(line, "memo:", 5) == 0) {
    char mt[128]; uint8_t j = 0;
    for (uint8_t i = 5; line[i] && j < 127; i++)
      if ((uint8_t)line[i] >= 0x20) mt[j++] = line[i];   // 允许中文（UTF-8）
    mt[j] = 0;
    setMemo(mt);
    Serial.print(">> memo: "); Serial.println(memoActive ? memoRaw : "(cleared)");
    flashTop(memoActive ? "MEMO!" : "CLEARED", ST77XX_CYAN, 900);
    return;
  }

  // 普通消息 → 滚字（UTF-8 直通，支持中文；控制字符丢弃）
  char m[96]; uint8_t j = 0;
  for (uint8_t i = 0; line[i] && j < sizeof(m) - 1; i++)
    if ((uint8_t)line[i] >= 0x20) m[j++] = line[i];
  m[j] = 0;
  if (st == ST_SLEEP) wakePet();          // 睡着时发消息先叫醒
  startMsg(m);                            // 不改模式，默认一直循环
  flashTop("MSG!", ST77XX_YELLOW, 900);
  Serial.print(">> msg: "); Serial.print(m);
  Serial.print(" (mode "); Serial.print(scrollMode); Serial.println(")");
}

void handleSerial() {
  static char buf[128]; static uint8_t bl = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') { buf[bl] = 0; bl = 0; handleLine(buf); }
    else if (c != '\r' && bl < 127) buf[bl++] = c;
  }
}

// ══ AP 热点网页控制台（6c）════════════════════════════════════
// 板子自己当热点（SoftAP），手机/电脑连上后浏览器开 http://192.168.4.1
// 页面与参数处理都在板子里，不依赖任何外部网络

void doFeed() {
  if (st == ST_SLEEP) return;              // 睡着时喂不进去（与按键一致）
  st = ST_EAT; stUntil = millis() + 800; lastAct = millis();
  flashTop("YUM!", ST77XX_GREEN, 900);
  Serial.println(">> FEED");
}

static const char PAGE[] PROGMEM = R"html(<!DOCTYPE html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Pixel Pet</title><style>
body{font-family:sans-serif;background:#111;color:#eee;margin:0 auto;padding:14px;max-width:420px}
h2{color:#0cf;margin:8px 0}
input,select,button{width:100%;box-sizing:border-box;padding:10px;margin:4px 0;font-size:16px;border-radius:8px;border:1px solid #444;background:#222;color:#eee}
button{background:#0a7;color:#fff;font-weight:bold;border:none}
.row{display:flex;gap:8px}.row form{flex:1;margin:0}
small{color:#888}</style></head><body>
<h2>Pixel Pet 控制台</h2>
<form action="/set" method="get">
<input name="msg" maxlength="30" placeholder="发消息（滚字，最多30字，可中文）">
<input name="memo" maxlength="38" placeholder="备忘录（覆盖旧的，最多约12个汉字）">
<input name="name" maxlength="8" placeholder="给它起名（最多8字）">
<select name="skin"><option value="">换造型（不改动）</option><option value="0">猫</option><option value="1">兔兔</option><option value="2">幽灵</option><option value="3">机器人</option></select>
<select name="mode"><option value="">滚字模式（不改动）</option><option value="0">一直循环</option><option value="1">左右来回</option><option value="2">只滚一次</option></select>
<button type="submit">发送</button></form>
<div class="row">
<form action="/set" method="get"><input type="hidden" name="feed" value="1"><button>喂食</button></form>
<form action="/set" method="get"><input type="hidden" name="clear" value="1"><button>清空备忘录</button></form>
</div>
<small>已连接桌宠热点 PixelPet · 页面由桌宠自身提供，无需外网</small>
</body></html>)html";

void handleRoot() { server.send_P(200, "text/html", PAGE); }

void handleSet() {
  if (server.hasArg("feed")) doFeed();
  if (server.hasArg("clear")) setMemo("");
  if (server.hasArg("skin") && server.arg("skin").length())
    setSkin(constrain(server.arg("skin").toInt(), 0, 3));
  if (server.hasArg("mode") && server.arg("mode").length()) {
    scrollMode = constrain(server.arg("mode").toInt(), 0, 2);
    Serial.print(">> scroll mode: "); Serial.println(scrollMode);
    flashTop("MODE", ST77XX_CYAN, 900);
  }
  if (server.hasArg("name") && server.arg("name").length()) {
    strncpy(petName, server.arg("name").c_str(), sizeof(petName) - 1);
    petName[sizeof(petName) - 1] = 0;
    prefs.putString("name", petName);
    drawName();
    flashTop("NAMED!", ST77XX_CYAN, 900);
  }
  if (server.hasArg("memo") && server.arg("memo").length())
    setMemo(server.arg("memo").c_str());
  if (server.hasArg("msg") && server.arg("msg").length()) {
    String m = server.arg("msg");
    if (m.length() > sizeof(msg) - 1) m = m.substring(0, sizeof(msg) - 1);
    if (st == ST_SLEEP) wakePet();          // 睡着时发消息先叫醒
    startMsg(m.c_str());
    flashTop("MSG!", ST77XX_YELLOW, 900);
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

void startAP() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP("PixelPet", "12345678");
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.begin();
  Serial.print(">> AP PixelPet / 12345678  http://");
  Serial.println(WiFi.softAPIP());
}

// ══ 电源（RTC 上拉 + 误唤醒兜底保留；诊断码显示已删）═══════════
void prepareSleepPins() {
  WiFi.mode(WIFI_OFF);                   // ★ 睡前必须关 AP，否则电流下不来
  BL_SET(0);
  delay(30);
  pinMode(PIN_BL, OUTPUT);
  digitalWrite(PIN_BL, LOW);
  gpio_hold_en(GPIO_NUM_2);              // 锁住背光低电平，睡眠不漏光
  rtc_gpio_init(GPIO_NUM_4);             // 电源键切到 RTC 域
  rtc_gpio_set_direction(GPIO_NUM_4, RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en(GPIO_NUM_4);        // ★ 深度睡眠期间的上拉必须用 RTC 的
  rtc_gpio_pulldown_dis(GPIO_NUM_4);
}

void prepareSleep() {
  // 等手指松开（5s 超时）+ 连续 200ms 稳定 HIGH，否则带 LOW 入睡会被立刻唤醒
  uint32_t t0 = millis();
  while (digitalRead(PIN_KEY) == LOW) { if (millis() - t0 > 5000) break; delay(10); }
  uint32_t stable = millis();
  while (millis() - stable < 200) {
    if (digitalRead(PIN_KEY) == LOW) stable = millis();
    delay(5);
  }
  prepareSleepPins();
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_4, 0);   // 低电平唤醒
  Serial.println(">> deep sleep, press KEY to wake");
  Serial.flush();
  esp_deep_sleep_start();
}

void shutdown() {
  tft.fillRect(0, 28, 128, 116, ST77XX_BLACK);
  eyeClosed(36, 58, ST77XX_CYAN); eyeClosed(76, 58, ST77XX_CYAN);
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(34, 110); tft.print("BYE~ zzZ");
  tft.setTextSize(1);
  for (int d = BL_ON; d >= 0; d -= 12) { BL_SET(d > 0 ? d : 0); delay(18); }
  tft.fillScreen(ST77XX_BLACK);
  msgActive = false;
  prepareSleep();
}

// ══ setup / loop ══════════════════════════════════════════════
void setup() {
  Serial.begin(115200);

  prefs.begin("pet", false);
  int spurious = prefs.getInt("spurious", 0);
  prefs.getString("name", petName, sizeof(petName));
  prefs.getString("memo", memoRaw, sizeof(memoRaw));
  petSkin = prefs.getInt("skin", 0);                    // 恢复上次选的皮肤
  if (petSkin > 3) petSkin = 0;

  bool fromSleep = (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0);
  pinMode(PIN_KEY,  INPUT_PULLUP);
  pinMode(PIN_FEED, INPUT_PULLUP);
  bool keyDownAtBoot = (digitalRead(PIN_KEY) == LOW);

  // 误唤醒兜底：ext0 叫醒但按键没被按着 → 不亮屏、不解除背光锁，直接回睡
  if (fromSleep && !keyDownAtBoot) {
    spurious++;
    prefs.putInt("spurious", spurious);
    Serial.println(">> spurious wakeup, back to sleep");
    prepareSleepPins();
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_4, 0);
    esp_deep_sleep_start();
  }

  gpio_hold_dis(GPIO_NUM_2);             // 正常启动：解除背光锁
  BL_INIT();
  BL_SET(BL_ON);

  SPI.begin();
  tabSel = prefs.getInt("tab", 0);       // 色板串口 t:0/1/2 切换（治底色偏蓝）
  if (tabSel > 2) tabSel = 0;
  if      (tabSel == 1) tft.initR(INITR_GREENTAB);
  else if (tabSel == 2) tft.initR(INITR_REDTAB);
  else                  tft.initR(INITR_BLACKTAB);
  tft.setRotation(2);   // v2 外壳：屏倒插（焊脚朝下），显示转 180°
  tft.fillScreen(ST77XX_BLACK);

  Wire.begin(33, 35);                    // ★ S2 默认 Wire 脚不是 33/35
  Wire.setClock(400000);
  delay(100);
  mpuWrite(0x6B, 0x00);                  // 退出睡眠
  mpuWrite(0x1C, 0x00);                  // ±2g（与标定时一致）
  mpuWrite(0x1A, 0x00);                  // DLPF 260Hz，别滤掉冲击

  randomSeed(esp_random());

  // 开机画面：冷启动 PIXEL PET / 按键唤醒 WAKE UP~
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(fromSleep ? 30 : 12, 64);
  tft.print(fromSleep ? "WAKE UP~" : "PIXEL PET");
  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(12, 90);
  tft.print(fromSleep ? "pet is awake" : "pet is booting");
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(12, 104); tft.print("AP: PixelPet 12345678");
  tft.setCursor(12, 116); tft.print("web: 192.168.4.1");

  delay(800);                            // 给手离开的时间
  calibrateBaseline();                   // ★ 期间别碰装置（约 2s）
  tft.fillScreen(ST77XX_BLACK);
  drawName();
  setMemo(memoRaw);                                     // 恢复 NVS 里的备忘录
  startMsg(fromSleep ? "WAKE UP~" : "hello :)", 2);   // 开机语强制只滚一次
  startAP();                                           // AP 热点 + 网页控制台

  lastAct = millis();
  nextBlink = millis() + 3000;
  Serial.println(">> pet ready (states: idle/tilt/shake/tap/eat/sleep)");
}

void loop() {
  static uint32_t lastFast = 0, lastUI = 0;
  uint32_t now = millis();

  if (now - lastFast >= FAST_MS) { lastFast = now; sampleFast(); }
  handleSerial();
  server.handleClient();                 // AP 网页请求

  if (now - lastUI < UI_MS) return;
  lastUI = now;

  // ── 电源键 SX27：长按关机 / 短按唤醒或逗一下 ──
  static bool keyHeld = false; static uint32_t keyT0 = 0; static bool longFired = false;
  bool kd = (digitalRead(PIN_KEY) == LOW);
  if (kd && !keyHeld) { keyHeld = true; keyT0 = now; longFired = false; }
  if (kd && keyHeld && !longFired && now - keyT0 >= LONG_PRESS_MS) {
    longFired = true;
    shutdown();                          // 内含深度睡眠，不会返回
  }
  if (!kd && keyHeld) {
    keyHeld = false;
    if (!longFired && now - keyT0 > 30) {
      if (st == ST_SLEEP) { wakePet(); flashTop("WAKE UP~", ST77XX_CYAN); }
      else {
        pokeCount++;
        st = ST_TAP; stUntil = now + 600; lastAct = now;
        flashTop(pokeCount % 2 ? "!" : "!!", ST77XX_YELLOW, 800);
      }
    }
  }

  // ── 喂食键 SX14（睡着时按它无效，只有 GPIO4 能唤醒）──
  static bool feedHeld = false;
  bool fd = (digitalRead(PIN_FEED) == LOW);
  if (fd && !feedHeld) { feedHeld = true; doFeed(); }
  if (!fd) feedHeld = false;

  // ── 孤立尖峰确认：300ms 没等到第二下 → 判定 TAP ──
  if (pendingTap && now - pendingTapT > SHAKE_TAP_GAP_MS) {
    pendingTap = false;
    onTap();
  }

  if (!i2cOK) {
    tft.fillRect(0, 28, 128, 116, ST77XX_BLACK);
    tft.setTextSize(2);
    tft.setTextColor(ST77XX_RED);
    tft.setCursor(28, 76); tft.print("I2C ERR");
    tft.setTextSize(1);
    drawTop(now);
    updateScroll();
    return;
  }

  // ── 睡眠判定 ── ★ 必须用当下 millis()：事件回调里 lastAct=millis() 会比
  //    loop 开头的 now 快照大几毫秒，now-lastAct 无符号下溢 → 唤醒/喂食瞬间又睡回去
  if (st != ST_SLEEP && millis() - lastAct > SLEEP_MS) {
    st = ST_SLEEP;
    BL_SET(BL_DIM);                      // 睡着时背光调暗
    Serial.println(">> fall asleep");
  }

  // ── 倾斜状态（相对基线）──
  if ((st == ST_IDLE || st == ST_TILT) &&
      (fabsf(dAx) > TILT_G || fabsf(dAy) > TILT_G)) {
    st = ST_TILT;
    lastAct = now;                       // 一直被歪着头也不该睡着
  }
  if (st == ST_TILT && fabsf(dAx) < 0.22f && fabsf(dAy) < 0.22f) st = ST_IDLE;

  // ── 瞬态超时回待机 ──
  if (stUntil != 0 && now >= stUntil && st != ST_SLEEP) {
    st = ST_IDLE;
    stUntil = 0;
  }

  // ── 眨眼 / 哈欠调度（只在醒着的两个常态跑）──
  if (st == ST_IDLE || st == ST_TILT) {
    if (!blinking && now >= nextBlink) { blinking = true; blinkEnd = now + 140; blinkCount++; }
    if (blinking && now >= blinkEnd) {
      blinking = false;
      if (blinkCount % 5 == 0) { yawnEnd = now + 500; nextBlink = now + 1500; }
      else nextBlink = now + 3000 + random(3000);   // 3~6s 随机眨眼
    }
  }

  drawTop(now);
  drawPet(now);
  updateScroll();
}
