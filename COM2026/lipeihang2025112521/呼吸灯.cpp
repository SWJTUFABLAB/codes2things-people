const int ledPin = 16;

void setup() {
  pinMode(ledPin, OUTPUT);
}

void loop() {
  // 1. 逐渐变亮（亮度从 0 渐变到 255）
  for (int duty = 0; duty <= 255; duty++) {
    analogWrite(ledPin, duty); // 输出 PWM 信号控制亮度
    delay(5);                  // 延时 5 毫秒控制渐变平滑度
  }

  // 2. 逐渐变暗（亮度从 255 渐变到 0）
  for (int duty = 255; duty >= 0; duty--) {
    analogWrite(ledPin, duty); // 输出 PWM 信号控制亮度
    delay(5);                  // 延时 5 毫秒
  }

  // 暗灭时稍作停顿，更有“呼吸”的韵律感
  delay(200);
}