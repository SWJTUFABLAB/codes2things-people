/*
 * 项目 1：「萤火」自适应呼吸夜灯
 * 开发板：LOLIN S2 Mini / ESP32-S2
 *
 * 接线：
 * GL5516：3V3 -> LDR -> GPIO1 -> 10K -> GND
 * 红色 LED：GPIO5 -> 10K -> 长脚 -> 短脚 -> GND
 * 蓝色 LED：GPIO6 -> 10K -> 长脚 -> 短脚 -> GND
 * 按键：GPIO7 -> 按键 -> GND（内部上拉）
 *
 * 模式：AUTO -> ON -> OFF -> AUTO
 * 白天（亮）：红色 LED 与板载蓝灯同步 1 Hz 闪
 * 夜间（暗）：红蓝 LED 交替呼吸
 * ON：红色最亮 + 蓝色微亮，常亮
 * OFF：全灭
 *
 * 说明：这一版故意不调用 Serial，避免 USB CDC / USBSerial 编译问题。
 */
#include <Arduino.h>
#ifndef LED_BUILTIN
#define LED_BUILTIN 15
#endif
constexpr int PIN_LDR = 1;
constexpr int PIN_BTN = 7;
constexpr int PIN_LED_R = 5;
constexpr int PIN_LED_B = 6;
// 12 位 ADC：0–4095。遮光后数值下降，强光下升高。
constexpr int DARK_THRESHOLD = 800;
constexpr int BRIGHT_THRESHOLD = 1400;
// 白天演示：环境亮时红色 LED 与板载蓝灯同步 1 Hz 闪。
// 改成 false 就恢复“白天全灭”的原始逻辑。
constexpr bool DAY_DEMO = true;
// 白天红色 LED 的亮度：255 最亮；觉得太刺眼可以改小，如 180。
constexpr int DAY_RED_BRIGHTNESS = 255;
enum Mode : uint8_t { MODE_AUTO, MODE_ON, MODE_OFF };
Mode mode = MODE_AUTO;
// 上电先把按键当成“未释放”，这样即使按键接错/被按住，
// 也不会一上电就跳到 ON 模式。
bool lastReading = LOW;
bool stableState = LOW;
uint32_t lastChangeMs = 0;
bool isDark = false;
float phase = 0.0f;
void ledsOff() {
  analogWrite(PIN_LED_R, 0);
  analogWrite(PIN_LED_B, 0);
}
bool buttonPressed() {
  bool reading = digitalRead(PIN_BTN);
  if (reading != lastReading) {
    lastReading = reading;
    lastChangeMs = millis();
  }
  if ((millis() - lastChangeMs) > 30 && reading != stableState) {
    stableState = reading;
    if (stableState == LOW) return true;
  }
  return false;
}
void startupTest() {
  // 上电先闪 3 下：证明两颗 LED 和板载灯都接对了
  for (int i = 0; i < 3; i++) {
    analogWrite(PIN_LED_R, 255);
    analogWrite(PIN_LED_B, 255);
    digitalWrite(LED_BUILTIN, HIGH);
    delay(150);
    ledsOff();
    digitalWrite(LED_BUILTIN, LOW);
    delay(150);
  }
}
void setup() {
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_B, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  analogReadResolution(12);
  ledsOff();
  digitalWrite(LED_BUILTIN, LOW);
  startupTest();
}
void loop() {
  if (buttonPressed()) {
    mode = static_cast<Mode>((mode + 1) % 3);
  }
  int raw = analogRead(PIN_LDR);
  // 迟滞：暗到 800 以下进入夜间，亮到 1400 以上进入白天
  if (!isDark && raw < DARK_THRESHOLD) isDark = true;
  if (isDark && raw > BRIGHT_THRESHOLD) isDark = false;
  if (mode == MODE_OFF) {
    // OFF：全部关闭
    ledsOff();
    digitalWrite(LED_BUILTIN, LOW);
  } else if (mode == MODE_ON) {
    // ON：红色最亮，蓝色微亮，板载灯常亮
    analogWrite(PIN_LED_R, 255);
    analogWrite(PIN_LED_B, 60);
    digitalWrite(LED_BUILTIN, HIGH);
  } else {
    // AUTO
    if (isDark) {
      // 夜间：红蓝交替呼吸
      phase += 0.025f;
      if (phase > 2.0f * PI) phase -= 2.0f * PI;
      int r = (int)((sinf(phase) + 1.0f) * 127.5f);
      analogWrite(PIN_LED_R, r);
      analogWrite(PIN_LED_B, 255 - r);
      digitalWrite(LED_BUILTIN, LOW);
    } else if (DAY_DEMO) {
      // 白天：红色 LED 和板载蓝灯同步 1 Hz 闪，白天也明显
      bool ledOn = (millis() / 500) % 2;
      analogWrite(PIN_LED_R, ledOn ? DAY_RED_BRIGHTNESS : 0);
      analogWrite(PIN_LED_B, 0);
      digitalWrite(LED_BUILTIN, ledOn);
    } else {
      ledsOff();
      digitalWrite(LED_BUILTIN, LOW);
    }
  }
  delay(10);
}
