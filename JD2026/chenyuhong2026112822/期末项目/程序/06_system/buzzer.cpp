#include "buzzer.h"

void Buzzer::begin() {
  pinMode(PIN_BUZZER, OUTPUT);
  setOn(false);
}

void Buzzer::setOn(bool on) {
  on_ = on;
#if BUZZER_ACTIVE_HIGH
  digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
#else
  digitalWrite(PIN_BUZZER, on ? LOW : HIGH);
#endif
}

void Buzzer::play(uint8_t count, uint16_t onMs, uint16_t offMs, bool repeat) {
  if (count == 0) {
    stop();
    return;
  }
  count_ = count;
  remaining_ = count;
  onMs_ = onMs;
  offMs_ = offMs;
  repeat_ = repeat;
  active_ = true;
  phaseStartMs_ = millis();
  setOn(true);
}

void Buzzer::stop() {
  active_ = false;
  remaining_ = 0;
  setOn(false);
}

void Buzzer::update(uint32_t now) {
  if (!active_) return;

  if (on_) {
    if ((uint32_t)(now - phaseStartMs_) >= onMs_) {
      setOn(false);
      phaseStartMs_ = now;
      if (remaining_ > 0) remaining_--;
      if (remaining_ == 0 && !repeat_) {
        active_ = false;
      }
    }
  } else {
    if ((uint32_t)(now - phaseStartMs_) >= offMs_) {
      if (remaining_ == 0) {
        remaining_ = count_;
      }
      if (remaining_ > 0) {
        setOn(true);
        phaseStartMs_ = now;
      } else {
        active_ = false;
      }
    }
  }
}
