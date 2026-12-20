#pragma once
#include <stdint.h>

// All times are microseconds. No Arduino dependencies: the host test uses this code.
namespace spin {
enum class State : uint8_t {
  Open, Ready, Slow, Rise, Fast, Fall, Done, Stopped, LidFault, TimingFault
};
struct Phase {
  State state;
  uint32_t duration;
  int32_t fromRpm, toRpm;
};
constexpr uint32_t STEPS = 200;  // full steps; confirm one revolution on the bench
constexpr int32_t LOW_RPM = 12, HIGH_RPM = 30;
constexpr Phase RECIPE[] = {
  {State::Slow, 10000000, LOW_RPM, LOW_RPM},
  {State::Rise,  2000000, LOW_RPM, HIGH_RPM},
  {State::Fast, 15000000, HIGH_RPM, HIGH_RPM},
  {State::Fall,  2000000, HIGH_RPM, 0}
};
constexpr uint32_t CLOSED_US = 150000, BUTTON_US = 25000;
constexpr uint32_t MAX_GAP_US = 5000;
static_assert(LOW_RPM > 0 && HIGH_RPM >= LOW_RPM, "Invalid recipe");
static_assert(HIGH_RPM * STEPS * MAX_GAP_US <= 30000000UL,
              "Timing margin too low, check hardware and scheduler");

// Integrate the linear speed profile. Round cumulative angle to the nearest
// whole step so irregular loop timing does not accumulate phase drift.
struct Demand { State state; uint32_t rpm10; uint32_t steps; };
inline Demand demand(uint32_t elapsed) {
  int64_t area2 = 0;  // 2 x RPM x us
  State state = State::Done;
  uint32_t rpm10 = 0;
  for (const auto& p : RECIPE) {
    if (elapsed >= p.duration) {
      area2 += int64_t(p.fromRpm + p.toRpm) * p.duration;
      elapsed -= p.duration;
      continue;
    }
    const int64_t delta = int64_t(p.toRpm - p.fromRpm) * elapsed;
    area2 += 2LL * p.fromRpm * elapsed + delta * elapsed / p.duration;
    rpm10 = uint32_t(10 * p.fromRpm + 10 * delta / p.duration);
    state = p.state;
    break;
  }
  return {state, rpm10, uint32_t((area2 * STEPS + 60000000LL) / 120000000LL)};
}

class Controller {
 public:
  State state() const { return state_; }
  bool running() const { return state_ >= State::Slow && state_ <= State::Fall; }
  bool fault() const { return state_ == State::LidFault || state_ == State::TimingFault; }
  bool led(uint32_t now) const {
    if (fault()) return (now / 100000) % 2 == 0;
    if (running()) return (now / 500000) % 2 == 0;
    return state_ != State::Open;
  }
  uint32_t pulses() const { return pulses_; }
  uint32_t rpm10() const { return rpm10_; }
  uint32_t elapsed() const { return elapsed_; }
  void pulseSent() { ++pulses_; }

  // Called again immediately before a rising STEP edge if the lid changed.
  void openLid() {
    closing_ = closed_ = armed_ = false;
    if (running()) stop(State::LidFault);
    else if (!fault()) state_ = State::Open;
  }

  // Return true for at most one pulse. Confirm it with pulseSent() after output.
  bool tick(uint32_t now, bool closed, bool down) {
    const uint32_t gap = now - lastTick_;
    lastTick_ = now;
    if (running()) elapsed_ = now - start_;
    if (down != wasDown_) {
      wasDown_ = down;
      changedAt_ = now;
    }
    if (!closed) {
      openLid();  // no debounce on opening or an interrupted wire
      return false;
    }
    if (!closing_) {
      closing_ = true;
      closedAt_ = now;
    }
    if (!closed_) {
      if (uint32_t(now - closedAt_) < CLOSED_US) return false;
      closed_ = true;
      if (state_ == State::Open) state_ = State::Ready;
    }
    if (running() && gap > MAX_GAP_US) {
      stop(State::TimingFault);
      return false;
    }
    // A held key during power-up, closing or acknowledgement never starts a run.
    if (uint32_t(now - changedAt_) >= BUTTON_US) {
      if (!down) armed_ = true;
      else if (armed_) {
        armed_ = false;
        if (running()) {
          stop(State::Stopped);
          return false;
        }
        if (fault()) {
          state_ = State::Ready;  // acknowledgement consumes this press
          return false;
        }
        start_ = now;
        pulses_ = elapsed_ = 0;
        state_ = State::Slow;
      }
    }
    if (!running()) return false;
    const Demand d = demand(elapsed_);
    if (d.steps > pulses_ + 1 || (d.state == State::Done && pulses_ != d.steps)) {
      stop(State::TimingFault);  // never issue a burst to recover missed steps
      return false;
    }
    if (d.state == State::Done) {
      stop(State::Done);  // consume a press that began just before completion
      return false;
    }
    state_ = d.state;
    rpm10_ = d.rpm10;
    return d.steps > pulses_;
  }

 private:
  void stop(State reason) {
    state_ = reason;
    rpm10_ = 0;
    armed_ = false;
  }
  State state_ = State::Open;
  bool closing_ = false, closed_ = false, armed_ = false, wasDown_ = false;
  uint32_t closedAt_ = 0, changedAt_ = 0, lastTick_ = 0, start_ = 0;
  uint32_t pulses_ = 0, elapsed_ = 0, rpm10_ = 0;
};
}  // namespace spin
