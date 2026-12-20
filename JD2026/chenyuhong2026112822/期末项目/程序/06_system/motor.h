#pragma once

#include <Arduino.h>
#include "config.h"

class MotorController {
 public:
  void begin();

  void setTarget(float rpm, bool immediate = false);
  void stop(bool immediate = true);
  void loop(uint32_t now, float measuredRpm);

  uint16_t duty() const { return duty_; }
  float target() const { return target_; }
  float rampedTarget() const { return ramped_; }

 private:
  void writeDuty(uint16_t d);

  float target_ = 0.0f;
  float ramped_ = 0.0f;
  float integral_ = 0.0f;
  uint16_t duty_ = 0;
  uint32_t lastMs_ = 0;

  bool kickPending_ = false;
  bool kickActive_ = false;
  uint32_t kickStartMs_ = 0;
};
