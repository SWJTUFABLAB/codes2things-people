#include "motor.h"

void MotorController::begin() {
  pinMode(PIN_MOTOR_DIR, OUTPUT);
  digitalWrite(PIN_MOTOR_DIR, MOTOR_DIR_LEVEL);

  ledcAttach(PIN_MOTOR_PWM, MOTOR_PWM_FREQ, MOTOR_PWM_BITS);
  writeDuty(0);
  lastMs_ = millis();
}

void MotorController::writeDuty(uint16_t d) {
  if (d > MOTOR_PWM_MAX) d = MOTOR_PWM_MAX;
  duty_ = d;
#if MOTOR_PWM_INVERTED
  ledcWrite(PIN_MOTOR_PWM, (uint32_t)(MOTOR_PWM_MAX - d));
#else
  ledcWrite(PIN_MOTOR_PWM, (uint32_t)d);
#endif
}

void MotorController::setTarget(float rpm, bool immediate) {
  if (rpm < 0.0f) rpm = 0.0f;
  if (rpm > (float)RPM_SETTING_MAX) rpm = (float)RPM_SETTING_MAX;

  float old = target_;
  target_ = rpm;

  if (rpm > 0.5f && old <= 0.5f) {
    kickPending_ = true;
  }
  if (rpm <= 0.5f) {
    kickPending_ = false;
    kickActive_ = false;
    integral_ = 0.0f;
    ramped_ = 0.0f;
  } else if (immediate) {
    ramped_ = rpm;
    kickPending_ = false;
  }
}

void MotorController::stop(bool immediate) {
  (void)immediate;
  target_ = 0.0f;
  ramped_ = 0.0f;
  integral_ = 0.0f;
  kickPending_ = false;
  kickActive_ = false;
  writeDuty(0);
}

void MotorController::loop(uint32_t now, float measuredRpm) {
  float dt = (float)(uint32_t)(now - lastMs_) / 1000.0f;
  lastMs_ = now;
  if (dt <= 0.0f) return;
  if (dt > 0.1f) dt = 0.1f;

  if (target_ <= 0.5f) {
    kickPending_ = false;
    kickActive_ = false;
    ramped_ = 0.0f;
    integral_ = 0.0f;
    writeDuty(0);
    return;
  }

#if MOTOR_KICK_ENABLE
  if (kickActive_) {
    if ((uint32_t)(now - kickStartMs_) < (uint32_t)MOTOR_KICK_MS) {
      writeDuty((uint16_t)MOTOR_KICK_DUTY);
      return;
    }
    kickActive_ = false;
    integral_ = 0.0f;
    float kickRpm = MOTOR_RPM_AT_FULL * (float)MOTOR_KICK_DUTY /
                    (float)MOTOR_PWM_MAX;
    ramped_ = (target_ > kickRpm) ? target_ : kickRpm;
  }
  if (kickPending_) {
    kickPending_ = false;
    kickActive_ = true;
    kickStartMs_ = now;
    writeDuty((uint16_t)MOTOR_KICK_DUTY);
    return;
  }
#endif

  float step = MOTOR_RAMP_RPM_PER_SEC * dt;
  if (ramped_ < target_) {
    ramped_ += step;
    if (ramped_ > target_) ramped_ = target_;
  } else if (ramped_ > target_) {
    ramped_ -= step;
    if (ramped_ < target_) ramped_ = target_;
  }

  float ff = 0.0f;
#if MOTOR_USE_FEEDFORWARD
  if (MOTOR_RPM_AT_FULL > 0.0f) {
    ff = ramped_ * (float)MOTOR_PWM_MAX / MOTOR_RPM_AT_FULL;
  }
#endif

  float error = ramped_ - measuredRpm;
  float trialIntegral = integral_ + error * dt;
  if (trialIntegral > MOTOR_PID_I_LIMIT) trialIntegral = MOTOR_PID_I_LIMIT;
  if (trialIntegral < -MOTOR_PID_I_LIMIT) trialIntegral = -MOTOR_PID_I_LIMIT;

  float out = ff + MOTOR_PID_KP * error + MOTOR_PID_KI * trialIntegral;

  if (out > (float)MOTOR_PWM_MAX && error > 0.0f) {
    trialIntegral = integral_;
    out = ff + MOTOR_PID_KP * error + MOTOR_PID_KI * trialIntegral;
  } else if (out < 0.0f && error < 0.0f) {
    trialIntegral = integral_;
    out = ff + MOTOR_PID_KP * error + MOTOR_PID_KI * trialIntegral;
  }
  integral_ = trialIntegral;

  if (out < 0.0f) out = 0.0f;
  if (out > (float)MOTOR_PWM_MAX) out = (float)MOTOR_PWM_MAX;
  if (out > 0.0f && out < (float)MOTOR_PWM_MIN) {
    out = (float)MOTOR_PWM_MIN;
  }
  writeDuty((uint16_t)out);
}
