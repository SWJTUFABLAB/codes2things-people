#pragma once

#include <Arduino.h>
#include "config.h"

// B3040M FG 测速：GPIO7 上升沿，周期法。
class SpeedSensor {
 public:
  void begin();
  void update(uint32_t now);

  float rpm() const { return rpm_; }
  float fgRpm() const { return fgRpm_; }

 private:
  float rpm_ = 0.0f;
  float fgRpm_ = 0.0f;
  uint32_t lastEncSampleMs_ = 0;
};
