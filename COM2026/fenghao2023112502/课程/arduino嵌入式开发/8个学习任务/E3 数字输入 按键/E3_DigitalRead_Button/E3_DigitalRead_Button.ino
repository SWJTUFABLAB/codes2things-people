/*
 * 实验 E3：数字输入 —— 按键检测 (Digital Read / Push Button)
 * 课程：《从代码到实物》—— Arduino 嵌入式开发
 * 适配开发板：Wemos Lolin S2 Mini (ESP32-S2)
 *
 * 【硬件接线（对照任务书外接下拉电阻方案）】
 * - 自恢复轻触按键一端 -> 3.3V
 * - 按键另一端(采样点) -> 同时接 GPIO 2 与 10kΩ(或 3.3kΩ) 下拉电阻
 * - 下拉电阻另一端     -> GND
 *   效果：未按下时 GPIO 2 被拉低至 LOW (0V)；按下后导通至 HIGH (3.3V)
 *
 * 【简化接线备选（无外部电阻）】
 * - 若按键两端直接接 GPIO 2 和 GND，将下方 USE_INTERNAL_PULLUP 改为 true 即可
 */

constexpr int BTN_PIN = 2;                  // 采样引脚：GPIO 2
constexpr int LED_PIN = 15;                 // Lolin S2 Mini 内置 LED：GPIO 15
constexpr bool USE_INTERNAL_PULLUP = false; // false=外接下拉电阻(按下HIGH)，true=内部上拉(按下LOW)
constexpr unsigned long DEBOUNCE_MS = 30;   // 按键软件消抖时间 30ms

bool lastRawPressed = false;
bool stablePressed = false;
bool ledState = false;
unsigned long lastDebounceMs = 0;
unsigned long pressCount = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(BTN_PIN, USE_INTERNAL_PULLUP ? INPUT_PULLUP : INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.println("[E3] 数字输入按键实验启动");
  Serial.print("采样引脚: GPIO ");
  Serial.print(BTN_PIN);
  Serial.println(USE_INTERNAL_PULLUP ? " (内部上拉, 按下=LOW)" : " (外部下拉电阻, 按下=HIGH)");
}

void loop() {
  // 读取当前电平并换算为“是否按下”
  int rawLevel = digitalRead(BTN_PIN);
  bool rawPressed = USE_INTERNAL_PULLUP ? (rawLevel == LOW) : (rawLevel == HIGH);

  // 检测到电平跳变时重新计时消抖
  if (rawPressed != lastRawPressed) {
    lastDebounceMs = millis();
    lastRawPressed = rawPressed;
  }

  // 持续稳定超过 30ms 后确认有效按键状态
  if (millis() - lastDebounceMs >= DEBOUNCE_MS) {
    if (rawPressed != stablePressed) {
      stablePressed = rawPressed;

      if (stablePressed) {
        pressCount++;
        ledState = !ledState;               // 每按一次翻转一次 LED 状态
        digitalWrite(LED_PIN, ledState ? HIGH : LOW);

        Serial.print("按键按下! 累计次数: ");
        Serial.print(pressCount);
        Serial.print(" | 采样电平: ");
        Serial.print(rawLevel == HIGH ? "HIGH(1)" : "LOW(0)");
        Serial.print(" | LED -> ");
        Serial.println(ledState ? "ON" : "OFF");
      } else {
        Serial.println("按键松开");
      }
    }
  }
}
