#pragma once

#include <Arduino.h>

enum SystemState : uint8_t {
  ST_IDLE = 0,
  ST_MANUAL,
  ST_SPIN1,
  ST_SPIN2,
  ST_DONE,
  ST_ESTOP
};

inline const char *stateName(SystemState s) {
  switch (s) {
    case ST_IDLE:   return "IDLE";
    case ST_MANUAL: return "MANUAL";
    case ST_SPIN1:  return "SPIN1";
    case ST_SPIN2:  return "SPIN2";
    case ST_DONE:   return "DONE";
    case ST_ESTOP:  return "ESTOP";
    default:        return "?";
  }
}
