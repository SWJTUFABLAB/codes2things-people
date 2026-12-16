/*esp32 led blink 
 * 内置led使用的IO口编号为40。
 * 下载这一程序到开发板上，看到LED开始闪动，亮灭间隔0.1秒。
 * by bloomlj,2022.9.9
 * update by ztx,2026.10.14
*/
#define LEDPIN 40//引脚
void setup() {
  // put your setup code here, to run once:
  pinMode(LEDPIN,OUTPUT);
}

void loop() {
  // put your main code here, to run repeatedly:
  digitalWrite(LEDPIN,HIGH);// HIGH=3.3V，LED两端电压一样，不亮
  delay(100);
  digitalWrite(LEDPIN,LOW); // LOW=0V，灯点亮
  delay(100);
}