#define APIN 40

void setup() {
  // 把 PWM 分辨率设为 10 位，analogWrite 取值范围 0-1023
  analogWriteResolution(APIN, 10);
  analogWrite(APIN, 64);
}

void loop() {
  // 五档亮度，每档停留 100ms，从最亮逐级变暗
  analogWrite(APIN, 768);
  delay(100);
  analogWrite(APIN, 512);
  delay(100);
  analogWrite(APIN, 256);
  delay(100);
  analogWrite(APIN, 128);
  delay(100);
  analogWrite(APIN, 64);
  delay(100);
}
