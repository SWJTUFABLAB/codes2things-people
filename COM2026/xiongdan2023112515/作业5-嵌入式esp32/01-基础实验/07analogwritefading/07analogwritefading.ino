/* 使用ESP32C3的呼吸灯
 * 函数使用方法：https://www.arduino.cc/reference/en/language/functions/analog-io/analogread/
 * 使用开发板：ESP32C3，https://wiki.luatos.com/chips/esp32c3/board.html
 * 输出“模拟信号”，实际上是PWM信号。
 * by bloomlj,2024.3.24
*/

#define APIN 12

void setup() {
   pinMode(APIN, OUTPUT);
   analogWriteResolution(10);
}

void loop() {
    // 从暗到亮，每一级增加10:
  for (int fadeValue = 0; fadeValue <= 1023; fadeValue += 10) {
    // sets the value (range from 0 to 1023):
    analogWrite(APIN, fadeValue);
    // wait for 30 milliseconds to see the dimming effect
    delay(20);
  }

  // 从亮到暗，每一级减少10:
  for (int fadeValue = 1023; fadeValue >= 0; fadeValue -= 10) {
    // sets the value (range from 0 to 1023):
    analogWrite(APIN, fadeValue);
    // wait for 30 milliseconds to see the dimming effect
    delay(20);
  }
}