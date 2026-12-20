#pragma once

#include <Arduino.h>

// 带消抖的数字输入。默认 GPIO —— 开关 —— GND，内部上拉，按下 LOW。
// 急停分压检测用 pullup=false（外部 100k/33k 分压）。
class DebouncedInput {
 public:
  void begin(uint8_t pin, bool activeLow = true, uint16_t debounceMs = 30,
             bool pullup = true);
  bool update(uint32_t now);     // 刚按下的那一次返回 true
  bool isActive() const { return stable_; }

 private:
  uint8_t pin_ = 255;
  bool activeLow_ = true;
  uint16_t debounceMs_ = 30;
  bool stable_ = false;
  bool lastRaw_ = false;
  bool justActivated_ = false;
  uint32_t lastRawChangeMs_ = 0;
};
