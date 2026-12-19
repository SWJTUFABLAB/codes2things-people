#define LEDPIN 40

void setup() {
  // 把 LED 引脚配置为输出
  pinMode(LEDPIN, OUTPUT);
}

void loop() {
  // 高电平点亮，低电平熄灭，各保持 100ms
  digitalWrite(LEDPIN, HIGH);
  delay(100);
  digitalWrite(LEDPIN, LOW);
  delay(100);
}
