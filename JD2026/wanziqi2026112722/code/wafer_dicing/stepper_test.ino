/*
 * ESP32-S2 Mini + 2x DRV8825 spin test (X + Y)
 *
 * X axis (1/16 microstep):
 *   STEP=6, DIR=8, EN=14
 *   SLP=9, RST=11, M0=12, M1=16, M2=17
 *
 * Y axis (1/16 microstep):
 *   STEP=10, DIR=13, EN=5
 *   SLP=1, RST=2, M0=3, M1=4, M2=7
 *
 * Onboard "0" button (GPIO0) toggles both X and Y.
 * Press once  -> enable both drivers, start rotation
 * Press again -> stop and disable both drivers
 *
 * Both axes use the same setting:
 *   1/16 microstep, 1 ms/step -> 1000 microsteps/s = 18.75 rpm
 *
 * DRV8825: SLP=HIGH, RST=HIGH, VDD=3.3V, VMOT=12V, common GND.
 *
 * 调试备注（2026-12-19/20）:
 *   - 第一颗电机不转：SLP/RST/M0/M1/M2 要给固定电平、EN 拉低，按
 *     "使能 -> 供电 -> 电流(Vref) -> 脉冲(STEP/DIR) -> 线圈" 顺序排查.
 *   - 原地摆动：6 线单极只取两组端线 (4/6, 3/1)，2、5 中心抽头悬空.
 *   - 第二颗卡顿：比较 2ms / 1.5ms / 1ms，最后 1ms/步最顺；X/Y 同频.
 *   - 调速：改下面的 X_STEP_INTERVAL_US / Y_STEP_INTERVAL_US（单位 us），
 *     两轴一起改才能保持同频.
 *   - 两颗 DRV8825 的 STEP/DIR 都由同一块 ESP32-S2 Mini 发出.
 */

#include <Arduino.h>

// X axis
static const uint8_t X_STEP = 6;
static const uint8_t X_DIR  = 8;
static const uint8_t X_EN   = 14;
static const uint8_t X_SLP  = 9;
static const uint8_t X_RST  = 11;
static const uint8_t X_M0   = 12;
static const uint8_t X_M1   = 16;
static const uint8_t X_M2   = 17;

// Y axis
static const uint8_t Y_STEP = 10;
static const uint8_t Y_DIR  = 13;
static const uint8_t Y_EN   = 5;
static const uint8_t Y_SLP  = 1;
static const uint8_t Y_RST  = 2;
static const uint8_t Y_M0   = 3;
static const uint8_t Y_M1   = 4;
static const uint8_t Y_M2   = 7;

static const uint8_t BTN_PIN = 0;          // onboard "0" button, active LOW

// Both axes: 1/16 microstep -> 3200 microsteps/rev; 1 ms/step = 18.75 rpm.
static const uint32_t X_STEP_INTERVAL_US = 1000;
static const uint32_t Y_STEP_INTERVAL_US = 1000;

static bool running = false;
static bool lastReading = HIGH;
static bool stableState = HIGH;
static uint32_t lastChangeMs = 0;
static uint32_t lastStepXUs = 0;
static uint32_t lastStepYUs = 0;

static void configureDriver(uint8_t slp, uint8_t rst, uint8_t m0, uint8_t m1, uint8_t m2, bool sixteenth) {
  pinMode(slp, OUTPUT); digitalWrite(slp, HIGH);
  pinMode(rst, OUTPUT); digitalWrite(rst, HIGH);
  pinMode(m0, OUTPUT);
  pinMode(m1, OUTPUT);
  pinMode(m2, OUTPUT);
  if (sixteenth) {
    digitalWrite(m0, LOW);
    digitalWrite(m1, LOW);
    digitalWrite(m2, HIGH);
  } else {
    digitalWrite(m0, HIGH);
    digitalWrite(m1, HIGH);
    digitalWrite(m2, LOW);
  }
}

void setup() {
  // Both axes: 1/16 microstep.
  configureDriver(X_SLP, X_RST, X_M0, X_M1, X_M2, true);
  configureDriver(Y_SLP, Y_RST, Y_M0, Y_M1, Y_M2, true);

  pinMode(X_STEP, OUTPUT); digitalWrite(X_STEP, LOW);
  pinMode(X_DIR, OUTPUT);  digitalWrite(X_DIR, LOW);
  pinMode(X_EN, OUTPUT);   digitalWrite(X_EN, HIGH);   // disabled until button start

  pinMode(Y_STEP, OUTPUT); digitalWrite(Y_STEP, LOW);
  pinMode(Y_DIR, OUTPUT);  digitalWrite(Y_DIR, LOW);
  pinMode(Y_EN, OUTPUT);   digitalWrite(Y_EN, HIGH);   // disabled until button start

  pinMode(BTN_PIN, INPUT_PULLUP);

  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("DRV8825 X+Y spin test started.");
  Serial.println("X: STEP=6, DIR=8, EN=14; SLP=9, RST=11, M0=12, M1=16, M2=17 (1/16)");
  Serial.println("Y: STEP=10, DIR=13, EN=5; SLP=1, RST=2, M0=3, M1=4, M2=7 (1/16)");
  Serial.println("Both: 1/16 microstep, 1 ms/step -> 18.75 rpm");
  Serial.println("Press the onboard 0 button to start/stop both axes.");
}

void loop() {
  bool reading = digitalRead(BTN_PIN);
  uint32_t now = millis();

  if (reading != lastReading) {
    lastChangeMs = now;
    lastReading = reading;
  }

  if ((now - lastChangeMs) >= 30 && reading != stableState) {
    stableState = reading;

    if (stableState == LOW) {
      running = !running;

      if (running) {
        digitalWrite(X_EN, LOW);
        digitalWrite(Y_EN, LOW);
        Serial.println("RUN: X + Y motors rotating.");
      } else {
        digitalWrite(X_EN, HIGH);
        digitalWrite(Y_EN, HIGH);
        Serial.println("STOP: X + Y motors disabled.");
      }
    }
  }

  if (running) {
    uint32_t nowUs = micros();

    if ((uint32_t)(nowUs - lastStepXUs) >= X_STEP_INTERVAL_US) {
      lastStepXUs = nowUs;
      digitalWrite(X_STEP, HIGH);
      delayMicroseconds(4);
      digitalWrite(X_STEP, LOW);
    }

    if ((uint32_t)(nowUs - lastStepYUs) >= Y_STEP_INTERVAL_US) {
      lastStepYUs = nowUs;
      digitalWrite(Y_STEP, HIGH);
      delayMicroseconds(4);
      digitalWrite(Y_STEP, LOW);
    }
  }
}
