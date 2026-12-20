#pragma once

#include <Arduino.h>
#include "config.h"

class Buzzer {
 public:
  void begin();
  void play(uint8_t count, uint16_t onMs, uint16_t offMs, bool repeat = false);
  void update(uint32_t now);
  void stop();

 private:
  void setOn(bool on);

  uint8_t count_ = 0;
  uint8_t remaining_ = 0;
  uint16_t onMs_ = 0;
  uint16_t offMs_ = 0;
  bool repeat_ = false;
  bool active_ = false;
  bool on_ = false;
  uint32_t phaseStartMs_ = 0;
};
