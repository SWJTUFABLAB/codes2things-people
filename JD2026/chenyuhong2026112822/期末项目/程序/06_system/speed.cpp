#include "speed.h"

static volatile uint32_t s_fgLastUs = 0;
static volatile uint32_t s_fgPeriodUs = 0;

static void IRAM_ATTR fgIsr() {
  uint32_t nowUs = micros();
  uint32_t d = nowUs - s_fgLastUs;
  if (s_fgLastUs != 0 && d > 0) {
    s_fgPeriodUs = d;
  }
  s_fgLastUs = nowUs;
}

void SpeedSensor::begin() {
#if FEATURE_FG
  pinMode(PIN_MOTOR_FG, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_MOTOR_FG), fgIsr, RISING);
#endif
  lastEncSampleMs_ = millis();
}

void SpeedSensor::update(uint32_t now) {
  (void)now;
#if FEATURE_FG
  noInterrupts();
  uint32_t period = s_fgPeriodUs;
  s_fgPeriodUs = 0;
  uint32_t lastEdge = s_fgLastUs;
  interrupts();

  if (period > 0 && FG_PPR > 0) {
    fgRpm_ = 60000000.0f / ((float)FG_PPR * (float)period);
  } else if (lastEdge == 0 ||
             (uint32_t)(micros() - lastEdge) > FG_TIMEOUT_US) {
    fgRpm_ = 0.0f;
  }
#endif
  rpm_ = fgRpm_;
}
