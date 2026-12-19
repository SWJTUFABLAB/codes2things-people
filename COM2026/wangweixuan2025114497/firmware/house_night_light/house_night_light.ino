/*
 * ============================================================
 *  ESP32-S2 (LOLIN S2 Mini) 3D打印氛围灯
 *  功能：触摸外壳循环切换 全亮 -> 呼吸 -> 全灭
 *  硬件：红/绿/蓝 3 颗 LED（左/中/右）+ 1 个触摸点（铝箔）
 *  开发环境：Arduino IDE，开发板选 ESP32-S2 Dev Module（或 LOLIN S2 Mini）
 *
 *  板子引脚对照（背面丝印，斜杠左为 GPIO）：
 *    右排 1/EN  2/3  4/5  6/7  3/9  10/11  13/12  14/3V3
 *    左排 39/40 37/38 35/36 33/34 18/21 16/17 GND/GND VBUS/15
 * ============================================================
 */

#include <Arduino.h>

// ---------------- 引脚定义（按 S2 Mini 实际引出脚） ----------------
#define PIN_WINDOW_LEFT    4     // 左 LED（红），右排 4/5
#define PIN_WINDOW_MIDDLE  6     // 中 LED（绿，呼吸主灯），右排 6/7
#define PIN_WINDOW_RIGHT  10     // 右 LED（蓝），右排 10/11
#define PIN_TOUCH         13     // 触摸引脚（铝箔），右排 13/12

// ---------------- 三种工作模式 ----------------
#define MODE_ALL_ON   0   // 三窗全亮（白天模式）
#define MODE_BREATH   1   // 中窗呼吸、左右窗微亮（夜晚模式）
#define MODE_OFF      2   // 全灭
int g_mode = MODE_ALL_ON;

// ---------------- PWM（LEDC）配置 ----------------
#define PWM_FREQ      5000      // 频率 5kHz，人眼看不到闪烁
#define PWM_RES_BITS  8         // 8 位分辨率，亮度 0~255
int   g_channels[3] = {0, 1, 2};
int   g_ledPins[3]  = {PIN_WINDOW_LEFT, PIN_WINDOW_MIDDLE, PIN_WINDOW_RIGHT};

// ---------------- 呼吸灯状态 ----------------
unsigned long g_lastBreathMs = 0;
int   g_breathVal   = 0;
int   g_breathDir    = 1;        // 1 渐亮，-1 渐暗

// ---------------- 触摸消抖 ----------------
unsigned long g_lastTouchMs = 0;
#define TOUCH_DEBOUNCE_MS  400
// 空气里 touchRead 大约 80~150，手指碰到会降到 20~50；
// 烧录后打开串口监视器看数值，按实际情况调整这个阈值
#define TOUCH_THRESHOLD    40
// 触摸开关：0 = 暂不读触摸（先验证 LED 常亮）；铝箔电极接好、阈值标定后改成 1
#define ENABLE_TOUCH       0

// ---------------- 工具函数 ----------------
void allLedsWrite(int left, int middle, int right) {
  ledcWrite(g_channels[0], left);
  ledcWrite(g_channels[1], middle);
  ledcWrite(g_channels[2], right);
}

void applyStaticMode() {
  if (g_mode == MODE_ALL_ON) {
    // 全亮，亮度适中不刺眼
    allLedsWrite(180, 200, 180);
  } else if (g_mode == MODE_OFF) {
    allLedsWrite(0, 0, 0);
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("House Night Light booting..."));

  // 初始化三路 PWM
  for (int i = 0; i < 3; i++) {
    ledcSetup(g_channels[i], PWM_FREQ, PWM_RES_BITS);
    ledcAttachPin(g_ledPins[i], g_channels[i]);
  }

  applyStaticMode();

  // ---------- 可选加分项：WiFi NTP 自动对时 ----------
  // 默认关闭。需要时取消下面整段注释，填入自己的 WiFi 名称和密码。
  // 联网成功后可在 loop() 里按小时自动切换白天/夜晚模式（见末尾说明）。
  // initNTP();
}

void loop() {
  unsigned long now = millis();

#if ENABLE_TOUCH
  // ---------- 1. 读取触摸 ----------
  int tv = touchRead(PIN_TOUCH);
  Serial.printf("touch=%d  mode=%d\n", tv, g_mode);

  if (tv < TOUCH_THRESHOLD && (now - g_lastTouchMs) > TOUCH_DEBOUNCE_MS) {
    g_lastTouchMs = now;
    g_mode = (g_mode + 1) % 3;          // 循环 0 -> 1 -> 2 -> 0
    g_breathVal = 0;
    g_breathDir = 1;
    Serial.printf("switch to mode %d\n", g_mode);
  }
#else
  Serial.printf("mode=%d (touch disabled)\n", g_mode);
#endif

  // ---------- 2. 按模式刷新灯光 ----------
  if (g_mode == MODE_BREATH) {
    if (now - g_lastBreathMs > 20) {
      g_lastBreathMs = now;
      g_breathVal += g_breathDir * 3;
      if (g_breathVal >= 220) { g_breathVal = 220; g_breathDir = -1; }
      if (g_breathVal <= 0)   { g_breathVal = 0;   g_breathDir = 1; }
      // 中窗主呼吸，左右窗按 1/4 亮度跟随，营造月光感
      allLedsWrite(g_breathVal / 4, g_breathVal, g_breathVal / 4);
    }
  } else {
    applyStaticMode();
  }

  delay(20);

  /*
   * ================= 可选加分项：NTP 自动昼夜模式 =================
   * 1) 在 setup() 里取消 initNTP(); 的注释；
   * 2) 在文件顶部 #include <WiFi.h> 和 <time.h>；
   * 3) 定义：
   *      const char* WIFI_SSID = "你的WiFi名";
   *      const char* WIFI_PASS = "你的WiFi密码";
   *      void initNTP() {
   *        WiFi.begin(WIFI_SSID, WIFI_PASS);
   *        unsigned long t0 = millis();
   *        while (WiFi.status() != WL_CONNECTED && millis() - t0 < 4000) delay(100);
   *        if (WiFi.status() == WL_CONNECTED)
   *          configTime(8 * 3600, 0, "ntp.aliyun.com", "pool.ntp.org");
   *      }
   * 4) 在 loop() 里联网成功后读取小时：8~19 点强制 ALL_ON，20~7 点强制 BREATH。
   *    注意：自动模式会覆盖手动触摸，答辩演示时建议先关闭此加分项，保证可控。
   */
}
