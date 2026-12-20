/*
  GPIO5 / 板载LED 对照测试

  - GPIO15：板上自带的 LED（慢闪 1Hz），用来证明程序在跑
  - GPIO5 ：排针上的普通 IO（快闪 5Hz），如果你外接了 LED 到 5 脚，它会跟着快闪
  结论对照：
    15 闪 + 5 不闪  -> 程序正常，GPIO5 上没接东西（或外接 LED 接反/没接电阻）
    都不闪          -> 程序没跑起来（串口看看有没有输出）
*/
#define ONBOARD_LED 15   // 板载 LED
#define EXT_LED      5   // 排针 GPIO5

void setup() {
  Serial.begin(115200);
  pinMode(ONBOARD_LED, OUTPUT);
  pinMode(EXT_LED, OUTPUT);
  Serial.println("pin test start: GPIO15 slow / GPIO5 fast");
}

void loop() {
  // 板载灯：1Hz 慢闪
  digitalWrite(ONBOARD_LED, HIGH);
  // 外接灯：每 100ms 翻转一次（5Hz）
  for (int i = 0; i < 5; i++) {
    digitalWrite(EXT_LED, HIGH); delay(100);
    digitalWrite(EXT_LED, LOW);  delay(100);
  }
  digitalWrite(ONBOARD_LED, LOW);
  delay(500);
}