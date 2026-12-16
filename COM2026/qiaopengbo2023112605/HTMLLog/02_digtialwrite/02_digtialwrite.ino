/*esp32 led blink 
 * 本例用来演示digitalWrite，也就是数字输出的使用方法。esp32中的数字输出与arduino uno是类似的。
 * 函数使用方法：https://www.arduino.cc/reference/en/language/functions/digital-io/digitalwrite/
 * 使用开发板：ESP32C3，https://wiki.luatos.com/chips/esp32c3/board.html
 * 内置led使用的IO口编号为22。
 * 下载这一程序到开发板上，你将看到D4 LED开始闪动，亮灭间隔0.1秒。
 * by bloomlj,2022.9.9
 * update by bloomlj,2024.3.24
*/
#define LEDPIN 40
void setup() {
  // put your setup code here, to run once:
  pinMode(LEDPIN,OUTPUT);
}

void loop() {
  // put your main code here, to run repeatedly:
  digitalWrite(LEDPIN,HIGH);
  delay(100);
 digitalWrite(LEDPIN,LOW);
  delay(100);

}
