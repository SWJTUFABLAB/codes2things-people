/*
 * 安心起夜灯  ·  ESP32-S2 Mini（LOLIN S2 MINI）
 * 为爷爷奶奶设计的感应小夜灯：天黑自动亮、天亮自动灭，按键切换模式
 *
 * 接线：
 *   光敏电阻 5516 —— 10kΩ 电阻分压，中点接 GPIO1（ADC1）
 *   按键 —— 一端接 GPIO2，另一端接 GND（用内部上拉，不用外接电阻）
 *   LED —— 板载 LED 就是 GPIO15；外接 LED 也接 GPIO15 并串 220Ω 电阻
 *
 * 模式：0=自动（随光线明暗）  1=常亮  2=关闭
 */

#define LED_PIN 15    // 板载 LED
#define LDR_PIN 1     // 光敏分压输入
#define BTN_PIN 2     // 按键

int mode = 0;         // 上电默认自动模式

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);   // 按下 = LOW
  Serial.println("安心起夜灯已启动");
}

void loop() {
  // 按键切换模式，300ms 简单防抖
  static unsigned long lastPress = 0;
  if (digitalRead(BTN_PIN) == LOW && millis() - lastPress > 300) {
    lastPress = millis();
    mode = (mode + 1) % 3;
    Serial.print("切换到模式 ");
    Serial.println(mode);
    while (digitalRead(BTN_PIN) == LOW) delay(10);  // 等松手，避免连跳
  }

  int light = analogRead(LDR_PIN);   // 0(全黑) ~ 4095(很亮)

  if (mode == 1) {
    analogWrite(LED_PIN, 255);       // 常亮
  } else if (mode == 2) {
    analogWrite(LED_PIN, 0);         // 关闭
  } else {
    // 自动模式：越暗越亮。若现象相反（越亮越亮），把 2500 和 400 对调
    int bri = map(light, 2500, 400, 0, 255);
    bri = constrain(bri, 0, 255);
    analogWrite(LED_PIN, bri);
  }

  Serial.printf("光强=%d  模式=%d\n", light, mode);
  delay(100);
}
