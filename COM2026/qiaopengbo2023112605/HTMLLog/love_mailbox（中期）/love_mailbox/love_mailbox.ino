#include <ESP32Servo.h>

const int SERVO_PIN = 5;
const int LIGHT_PIN = 3;
const int BUTTON_PIN = 7;

// 先不装爱心测试；根据实际舵机和安装方向调整这两个角度。
const int CLOSED_ANGLE = 0;
const int OPEN_ANGLE = 180;
const unsigned long HOLD_MS = 3000;
const unsigned long STEP_MS = 5;

Servo servo;
int position = CLOSED_ANGLE;
int target = CLOSED_ANGLE;
int lightValue = 0;
int darkThreshold = 0;
int releaseThreshold = 0;
bool covered = false;
bool showing = false;
unsigned long lastActivity = 0;
unsigned long lastSample = 0;
unsigned long lastStep = 0;
unsigned long lastReport = 0;

bool buttonReading = HIGH;
bool buttonState = HIGH;
unsigned long buttonChangedAt = 0;

void showHeart() {
  showing = true;
  target = OPEN_ANGLE;
  lastActivity = millis();
  Serial.println("Triggered");
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  analogReadResolution(12);
  analogSetPinAttenuation(LIGHT_PIN, ADC_11db);

  servo.setPeriodHertz(50);
  servo.attach(SERVO_PIN, 900, 2100);
  servo.write(CLOSED_ANGLE);

  Serial.println("Calibrating: leave the light sensor uncovered for 3 seconds");
  long sum = 0;
  for (int i = 0; i < 120; i++) {
    sum += analogRead(LIGHT_PIN);
    delay(25);
  }
  lightValue = sum / 120;
  darkThreshold = lightValue * 50 / 100;
  releaseThreshold = lightValue * 70 / 100;
  Serial.printf("Baseline=%d, cover below %d, release above %d\n",
                lightValue, darkThreshold, releaseThreshold);
  if (lightValue < 200) {
    Serial.println("Low baseline: check wiring or use brighter ambient light, then restart");
  }
}

void loop() {
  unsigned long now = millis();

  if (now - lastSample >= 25) {
    lastSample = now;
    lightValue = (lightValue * 3 + analogRead(LIGHT_PIN)) / 4;
    if (!covered && lightValue < darkThreshold) {
      covered = true;
      showHeart();
    } else if (covered && lightValue > releaseThreshold) {
      covered = false;
    }
    if (showing && covered) {
      lastActivity = now;
    }
  }

  bool reading = digitalRead(BUTTON_PIN);
  if (reading != buttonReading) {
    buttonReading = reading;
    buttonChangedAt = now;
  }
  if (now - buttonChangedAt >= 40 && reading != buttonState) {
    buttonState = reading;
    if (buttonState == LOW) {
      showHeart();
    }
  }

  if (showing && !covered && now - lastActivity >= HOLD_MS) {
    showing = false;
    target = CLOSED_ANGLE;
  }

  if (now - lastStep >= STEP_MS && position != target) {
    lastStep = now;
    position += position < target ? 1 : -1;
    servo.write(position);
  }

  if (now - lastReport >= 1000) {
    lastReport = now;
    Serial.printf("light=%d, covered=%d, angle=%d\n", lightValue, covered, position);
  }
}
