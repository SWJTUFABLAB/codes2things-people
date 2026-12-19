// ESP32 + DRV8825 步进电机风扇控制
// 引脚：STEP=18, DIR=19, EN=21（低电平使能）
// 调速：GPIO34 接电位器中间脚，两端接 3.3V 和 GND
// 启停：GPIO4 接按键到 GND（内部上拉）

#include <Arduino.h>

const int STEP_PIN = 18;
const int DIR_PIN  = 19;
const int EN_PIN   = 21;
const int POT_PIN  = 34;
const int BTN_PIN  = 4;

// 脉冲间隔（微秒）：越小转速越快
const uint32_t MIN_INTERVAL_US = 800;    // 约 1250 step/s
const uint32_t MAX_INTERVAL_US = 6000;   // 约 167 step/s

uint32_t stepInterval = 2500;
uint32_t lastStep = 0;
bool running = true;
int lastBtn = HIGH;

void setup() {
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(EN_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  digitalWrite(STEP_PIN, LOW);
  digitalWrite(DIR_PIN, LOW);
  digitalWrite(EN_PIN, LOW);   // DRV8825 低电平使能

  Serial.begin(115200);
  Serial.println("Fan controller ready");
}

void loop() {
  // 按键：启停切换
  int btn = digitalRead(BTN_PIN);
  if (btn == LOW && lastBtn == HIGH) {
    running = !running;
    digitalWrite(EN_PIN, running ? LOW : HIGH);
    Serial.println(running ? "RUN" : "STOP");
    delay(20);   // 简单消抖
  }
  lastBtn = btn;

  // 电位器：调速
  int pot = analogRead(POT_PIN);
  stepInterval = map(pot, 0, 4095, MAX_INTERVAL_US, MIN_INTERVAL_US);
  stepInterval = constrain(stepInterval, MIN_INTERVAL_US, MAX_INTERVAL_US);

  // 输出 STEP 脉冲
  if (running && (micros() - lastStep >= stepInterval)) {
    lastStep = micros();
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(5);
    digitalWrite(STEP_PIN, LOW);
  }
}
