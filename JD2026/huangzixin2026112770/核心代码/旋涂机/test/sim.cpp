// Compile as a desktop C++17 program. Substitute only the physical I/O and clock.
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_ISR_ATTR
constexpr int LOW = 0, HIGH = 1, LED_BUILTIN = 15, OUTPUT = 2, INPUT_PULLUP = 3, RISING = 4;
uint32_t clockUs = 0, lastHigh = 0;
int pins[20] = {}, modes[20] = {};
std::vector<uint32_t> edges;
void (*onOpen)() = nullptr;
bool abortAtEdge = false;
int reads = 0;
void noInterrupts() {}
void interrupts() {}
void pinMode(int pin, int mode) { modes[pin] = mode; }
void digitalWrite(int pin, int value) {
  CHECK(modes[pin] == OUTPUT);
  if (pin == 3 && value == HIGH) {
    CHECK(pins[4] == LOW && pins[3] == LOW && pins[2] == HIGH);
    lastHigh = clockUs;
    edges.push_back(clockUs);
  }
  if (pin == 3 && value == LOW && pins[3] == HIGH) CHECK(clockUs - lastHigh == 50);
  pins[pin] = value;
}
int digitalRead(int pin) {
  CHECK(modes[pin] == INPUT_PULLUP);
  if (pin == 4 && abortAtEdge && ++reads == 2) pins[4] = HIGH;
  return pins[pin];
}
int digitalPinToInterrupt(int pin) { return pin; }
void attachInterrupt(int pin, void (*fn)(), int mode) {
  CHECK(pin == 4 && mode == RISING);
  onOpen = fn;
}
uint32_t micros() { return clockUs; }
void delayMicroseconds(uint32_t us) { clockUs += us; }
void delay(uint32_t ms) { clockUs += ms * 1000; }
struct MockUSB {
  bool attached = true;
  int available = 64;
  std::string log;
  void begin(int baud) { CHECK(baud == 115200); }
  void setTxTimeoutMs(int m) { CHECK(m == 0); }
  int availableForWrite() { return available; }
  explicit operator bool() const { return attached; }
  void write(const uint8_t* data, int n) {
    CHECK(attached && n <= available);
    log.append(reinterpret_cast<const char*>(data), n);
  }
} Serial;

#include "../SpinS2/SpinS2.ino"
using spin::State;

void runFor(uint32_t us) {
  const auto start = clockUs;
  while (clockUs - start < us) {
    reads = 0;
    loop();
    CHECK(pins[PUL] == LOW && motor.pulses() <= edges.size());
  }
}
void key(bool down) { pins[KEY] = down ? LOW : HIGH; }
void closeLid(bool closed) {
  if (!closed && pins[LID] == LOW) onOpen();
  pins[LID] = closed ? LOW : HIGH;
}
void press() {
  key(true); runFor(40000);
  key(false); runFor(40000);
}
void boot(bool closed = true, bool hold = false, uint32_t start = 0) {
  clockUs = start;
  motor = spin::Controller{};
  lidEdge = false;
  abortAtEdge = false;
  edges.clear();
  Serial = MockUSB{};
  pins[LID] = closed ? LOW : HIGH;
  key(hold);
  setup();
  CHECK(onOpen && pins[DIR] == HIGH && pins[PUL] == LOW);
  runFor(180000);
}
void testProfile() {
  struct Case { uint32_t us; State state; uint32_t rpm10, steps; };
  const Case points[] = {
    {0, State::Slow, 120, 0}, {10000000, State::Rise, 120, 400},
    {11000000, State::Rise, 210, 455}, {12000000, State::Fast, 300, 540},
    {27000000, State::Fall, 300, 2040}, {28000000, State::Fall, 150, 2115},
    {29000000, State::Done, 0, 2140}
  };
  for (auto p : points) {
    const auto d = spin::demand(p.us);
    CHECK(d.state == p.state && d.rpm10 == p.rpm10 && d.steps == p.steps);
  }
  boot();
  CHECK(motor.state() == State::Ready && pins[15] == HIGH);
  press();
  runFor(30000000);
  CHECK(motor.state() == State::Done && edges.size() == 2140 && motor.pulses() == 2140);
  CHECK(motor.elapsed() >= 29000000 && motor.elapsed() < 29002000);
  CHECK(Serial.log.find("DONE,") != std::string::npos);
  for (size_t i = 1; i < edges.size(); i++) CHECK(edges[i] - edges[i-1] >= 8900);
  std::puts("PASS profile / STEP waveform / 2140 edges / USB log");
  std::printf("state,elapsed_ms,set_rpm,pulses\n%s", Serial.log.c_str());
}
int main() {
  testProfile();
  boot(false);
  CHECK(motor.state() == State::Open && pins[15] == LOW);
  press();
  key(true); closeLid(true); runFor(300000);
  CHECK(edges.empty());
  key(false); runFor(40000);
  for (int i = 0; i < 5; i++) { key(true); runFor(5000); key(false); runFor(5000); }
  runFor(50000);
  CHECK(edges.empty() && motor.state() == State::Ready);
  boot(true, true); runFor(2000000);
  CHECK(edges.empty());
  key(false); runFor(30000); press(); CHECK(motor.running());
  press(); CHECK(motor.state() == State::Stopped);
  const auto oldSize = edges.size(); runFor(500000); CHECK(edges.size() == oldSize);
  std::puts("PASS open / held key / bounce / manual stop");

  for (uint32_t t : {1000000u, 11000000u, 20000000u, 28000000u}) {
    boot(); press(); runFor(t);
    const auto count = edges.size();
    closeLid(false); loop();
    CHECK(motor.state() == State::LidFault);
    press(); closeLid(true); runFor(1500000);
    CHECK(motor.state() == State::LidFault && edges.size() == count);
    press(); CHECK(motor.state() == State::Ready && edges.size() == count);
    press(); CHECK(motor.running() && edges.size() > count);
  }
  boot(); press(); closeLid(false); closeLid(true); loop();
  CHECK(motor.state() == State::LidFault);
  boot(); press(); abortAtEdge = true;
  const auto count = edges.size(); runFor(40000);
  CHECK(motor.state() == State::LidFault && edges.size() == count);
  std::puts("PASS four phase interlocks / latch / acknowledge / short edge / final resample");

  boot(); press(); delay(10); loop();
  CHECK(motor.state() == State::TimingFault);
  boot(); press(); runFor(28930000); key(true); runFor(100000);
  CHECK(motor.state() == State::Done && edges.size() == 2140);
  std::puts("PASS timing fault / key pressed just before completion");

  for (int i = 0; i < 2; i++) {
    boot(true, false, UINT32_MAX - 11000000);
    Serial.attached = i != 0;
    Serial.available = 0;
    Serial.log.clear();
    press(); runFor(31000000);
    CHECK(motor.state() == State::Done && edges.size() == 2140 && Serial.log.empty());
  }
  std::puts("PASS micros wrap / disconnected USB / full TX buffer");
}
