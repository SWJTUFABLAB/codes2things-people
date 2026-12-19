/*
 * 实验 E2：数字输出 —— 闪灯 (Digital Write / Blink)
 * 课程：《从代码到实物》—— Arduino 嵌入式开发
 * 适配开发板：Wemos Lolin S2 Mini (ESP32-S2)
 *
 * 【电路原理】
 * - Lolin S2 Mini 板载蓝色 LED 串联 2kΩ 限流电阻连接在 GPIO 15 与 GND 之间
 * - GPIO 15 输出 HIGH (3.3V) 时点亮 LED，输出 LOW (0V) 时熄灭 LED
 * - 若外接直插 LED：长脚(正极) -> GPIO 15，短脚(负极) -> 220Ω~1kΩ 电阻 -> GND
 *
 * 【其他板子内置 LED 引脚参考】
 * - Wemos Lolin S2 Mini : GPIO 15 (高电平点亮)
 * - 合宙 ESP32-C3       : GPIO 12 (D4) / GPIO 13 (D5)
 * - 合宙 ESP32-S3       : GPIO 10 (LEDA) / GPIO 11 (LEDB)
 */

constexpr int LED_PIN = 15;       // Lolin S2 Mini 内置 LED 引脚
constexpr int BLINK_MS = 500;     // 闪烁间隔 500ms（周期 1 秒）

int blinkCycle = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // 将 GPIO 15 配置为数字输出模式
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.println("[E2] 数字输出闪灯实验启动 (GPIO 15)");
}

void loop() {
  blinkCycle++;

  // 输出高电平 3.3V -> 点亮 LED
  digitalWrite(LED_PIN, HIGH);
  Serial.print("Cycle #");
  Serial.print(blinkCycle);
  Serial.println(" -> LED ON  (HIGH / 3.3V)");
  delay(BLINK_MS);

  // 输出低电平 0V -> 熄灭 LED
  digitalWrite(LED_PIN, LOW);
  Serial.print("Cycle #");
  Serial.print(blinkCycle);
  Serial.println(" -> LED OFF (LOW  / 0V)");
  delay(BLINK_MS);
}
