#include <ESP32Servo.h>
Servo gripServo;
const int servoPin = 18;
const int GRIP_OPEN = 90;    // 松开角度
const int GRIP_CLOSE = 0;    // 夹紧角度

unsigned long gripTimer = 0;
bool isGripping = false;

void setup() {
  gripServo.setPeriodHertz(50);
  gripServo.attach(servoPin, 500, 2400);
  Serial.begin(115200);
  gripServo.write(GRIP_OPEN);
  delay(500);
  Serial.println("=== 自动循环夹持启动 ===");
  Serial.println("夹紧5秒 → 松开，持续循环");
  gripServo.write(GRIP_CLOSE);
  Serial.println("👉 夹紧开始计时");
  gripTimer = millis();
  isGripping = true;
}

void loop() {
  // 夹紧计时5秒
  if(isGripping && millis() - gripTimer >= 5000){
    gripServo.write(GRIP_OPEN);
    Serial.println("⏱ 5秒到，松开");
    isGripping = false;
    delay(500); // 给舵机一点时间走到松开位置
    // 松开后马上再次夹紧，开启新一轮计时
    gripServo.write(GRIP_CLOSE);
    Serial.println("👉 新一轮夹紧开始计时");
    gripTimer = millis();
    isGripping = true;
  }
}
