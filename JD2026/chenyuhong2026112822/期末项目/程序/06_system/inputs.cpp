#include "inputs.h"

void DebouncedInput::begin(uint8_t pin, bool activeLow, uint16_t debounceMs,
                           bool pullup) {
  pin_ = pin;
  activeLow_ = activeLow;
  debounceMs_ = debounceMs;
  pinMode(pin_, pullup ? INPUT_PULLUP : INPUT);
  lastRaw_ = (digitalRead(pin_) == (activeLow_ ? LOW : HIGH));
  stable_ = lastRaw_;
  justActivated_ = false;
  lastRawChangeMs_ = millis();
}

bool DebouncedInput::update(uint32_t now) {
  bool raw = (digitalRead(pin_) == (activeLow_ ? LOW : HIGH));

  if (raw != lastRaw_) {
    lastRaw_ = raw;
    lastRawChangeMs_ = now;
  }

  justActivated_ = false;
  if ((uint32_t)(now - lastRawChangeMs_) >= debounceMs_) {
    if (raw != stable_) {
      stable_ = raw;
      if (stable_) {
        justActivated_ = true;
      }
    }
  }
  return justActivated_;
}
