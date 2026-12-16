/* 使用ESP32C3
 * 函数使用方法：https://www.arduino.cc/reference/en/language/functions/analog-io/analogread/
 * 使用开发板：ESP32C3，https://wiki.luatos.com/chips/esp32c3/board.html
 * 输出“模拟信号”，实际上是PWM信号。
 * by bloomlj,2024.3.24
 * update by ztx,2026.10.14
*/

#define APIN 40

void setup() {
   //设置分辨率
   analogWriteResolution(APIN,10);
   //设置APIN端口的模拟信号
   analogWrite(APIN,64);
}

void loop() {
  //输出
   analogWrite(APIN,1023);
   delay(100);
   analogWrite(APIN,768);
   delay(100);
   analogWrite(APIN,512);
   delay(100);
   analogWrite(APIN,256);
   delay(100);
   analogWrite(APIN,128);
   delay(100);
   analogWrite(APIN,64);
   delay(100);
}
