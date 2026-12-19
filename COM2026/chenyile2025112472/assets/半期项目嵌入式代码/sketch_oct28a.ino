
#include <ESP32Servo.h>

Servo myServo;

const int servoPin = 21;

void setup() {
  myServo.setPeriodHertz(50);  // 舵机通常使用 50Hz
  myServo.attach(servoPin, 500, 2400);
}

void loop() {
  myServo.write(0);
  delay(1000);

  myServo.write(90);
  delay(1000);

  myServo.write(180);
  delay(1000);
}
