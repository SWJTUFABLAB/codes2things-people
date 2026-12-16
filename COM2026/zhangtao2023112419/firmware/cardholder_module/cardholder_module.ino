/*
 * 瀑布卡包 · 智能背夹模块
 * ---------------------------------------------------------------------------
 * 硬件：ESP32-C3 SuperMini + 磁簧开关 + LED + 有源蜂鸣器 + 锂电 + TP4056
 * 平台：Arduino IDE，板卡选 "ESP32C3 Dev Module"
 * 要求：arduino-esp32 3.0 或更高（用到 esp_deep_sleep_enable_gpio_wakeup）
 *
 * 行为：
 *   待机（磁铁在位）  -> 深睡，等磁铁离开时唤醒
 *   抽出卡/打开卡包   -> LED 亮 8 秒
 *   离位超过 30 秒    -> 蜂鸣 3 声
 *   磁铁回来          -> 立刻回睡
 *   电压低于 3.4 V    -> 冷启动时 LED 慢闪 3 次
 *
 * 接线（详见 docs/背夹模块-装配.md）：
 *   GPIO4  磁簧 -> GND，外部 100k 上拉到 3V3（低电平 = 磁铁在位）
 *   GPIO5  LED -> 220Ω -> GND
 *   GPIO6  有源蜂鸣器 -> GND
 *   GPIO0  电池分压中点（100k / 100k）
 *   5V     TP4056 OUT+      GND 公共地
 * ---------------------------------------------------------------------------
 */

#include <Arduino.h>
#include "esp_sleep.h"

// ----------------------------- 引脚 -----------------------------
static const int PIN_REED = 4;    // 磁簧开关
static const int PIN_LED  = 5;    // 照明 LED
static const int PIN_BUZZ = 6;    // 有源蜂鸣器
static const int PIN_VBAT = 0;    // 电池电压（ADC1_CH0）

// ----------------------------- 参数 -----------------------------
static const uint32_t LIGHT_MS = 8000;    // 亮灯时长
static const uint32_t AWAY_MS  = 30000;   // 离位多久开始报警
static const float    V_LOW    = 3.4f;    // 低电阈值

// 磁簧：低电平 = 磁铁在位（卡包合上）
static inline bool reedInPlace() { return digitalRead(PIN_REED) == LOW; }

static inline void led(bool on) { digitalWrite(PIN_LED, on ? HIGH : LOW); }

static void beepOnce(uint16_t ms) {
  digitalWrite(PIN_BUZZ, HIGH);
  delay(ms);
  digitalWrite(PIN_BUZZ, LOW);
}

// 分压 1:1，读到的毫伏数乘 2 就是电池电压
static float readVbat() {
  uint32_t mv = analogReadMilliVolts(PIN_VBAT);
  return mv * 2.0f / 1000.0f;
}

// 睡到磁铁离开（卡包被打开）
static void sleepUntilOpen() {
  led(false);
  digitalWrite(PIN_BUZZ, LOW);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_REED, ESP_GPIO_WAKEUP_GPIO_HIGH);
  esp_deep_sleep_start();
}

// 睡到磁铁回来（卡包合上）
static void sleepUntilClosed() {
  led(false);
  digitalWrite(PIN_BUZZ, LOW);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_REED, ESP_GPIO_WAKEUP_GPIO_LOW);
  esp_deep_sleep_start();
}

// ----------------------------- 启动 -----------------------------
void setup() {
  pinMode(PIN_REED, INPUT);        // 上拉在外部，深睡时才可靠
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZ, OUTPUT);
  led(false);
  digitalWrite(PIN_BUZZ, LOW);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_VBAT, ADC_11db);

  // 只有冷启动（插电/复位）才做自检；被磁簧唤醒时不做，否则每次拔卡都闪灯
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_UNDEFINED) {
    led(true); delay(150); led(false); delay(120);
    led(true); delay(150); led(false);

    if (readVbat() < V_LOW) {          // 低电：慢闪 3 次
      for (int i = 0; i < 3; i++) {
        led(true); delay(400); led(false); delay(400);
      }
    }
  }
}

// ----------------------------- 主循环 -----------------------------
void loop() {
  // 被唤醒时如果磁铁还在（误唤醒 / 抖动），直接回睡
  if (reedInPlace()) {
    sleepUntilOpen();
  }

  led(true);
  uint32_t t0 = millis();
  bool alarmed = false;

  while (true) {
    // 磁铁回来了：熄灭、静音、回睡
    if (reedInPlace()) {
      delay(60);                        // 消抖
      if (reedInPlace()) {
        sleepUntilOpen();
      }
    }

    uint32_t dt = millis() - t0;

    if (dt > LIGHT_MS) {
      led(false);                       // 8 秒后自动熄灭，省电
    }

    if (!alarmed && dt > AWAY_MS) {     // 离位太久，报警一次
      beepOnce(200); delay(120);
      beepOnce(200); delay(120);
      beepOnce(200);
      alarmed = true;
      // 报完警就不再干等：睡到磁铁回来为止。
      // 代价是这段时间拔卡不会再亮灯，属于有意的省电取舍。
      sleepUntilClosed();
    }

    delay(20);
  }
}
