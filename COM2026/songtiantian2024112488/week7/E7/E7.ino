#include <ESP32Servo.h>
Servo myservo;
#define SERVO_PIN 8

void setup() {
  Serial.begin(115200);
  myservo.attach(SERVO_PIN, 500, 2500);
}

void loop() {
  myservo.write(0);
  Serial.println("0°");
  delay(1000);

  myservo.write(90);
  Serial.println("90°");
  delay(1000);

  myservo.write(180);
  Serial.println("180°");
  delay(1000);
}