#pragma once

#include <Arduino.h>
#include "config.h"
#include "states.h"

struct UiModel {
  SystemState state = ST_IDLE;
  bool autoMode = false;
  bool estopActive = false;
  uint16_t actualRpm = 0;
  uint16_t targetRpm = 0;
  uint16_t p1Rpm = DEFAULT_P1_RPM;
  uint16_t p2Rpm = DEFAULT_P2_RPM;
  uint8_t t1Sec = DEFAULT_T1_SEC;
  uint8_t t2Sec = DEFAULT_T2_SEC;
  uint8_t selectedField = 0;
  uint32_t stateElapsedMs = 0;
  uint16_t potRaw = 0;
};

class Ui {
 public:
  void begin();
  void setPage(uint8_t page);
  uint8_t page() const { return page_; }
  void update(const UiModel& m);

 private:
  void drawHeader(const char* title, uint8_t pageNo);
  void drawRunStatic();
  void drawRun(const UiModel& m);
  void drawSetStatic();
  void drawSet(const UiModel& m);

  uint8_t page_ = 0;
  uint8_t lastPage_ = 255;
};
