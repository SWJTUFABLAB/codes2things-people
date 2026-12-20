// ESP32-S2 dry demonstration. Software pulse inhibit only, no hardware cutoff.
#include "Controller.h"

#if !ARDUINO_USB_CDC_ON_BOOT
#error Enable USB CDC On Boot for the LOLIN S2 Mini.
#endif
constexpr uint8_t PUL = 3, DIR = 2, LID = 4, KEY = 0;
static_assert(LED_BUILTIN == 15, "Select LOLIN S2 Mini");
constexpr uint32_t HIGH_US = 50;
spin::Controller motor;
volatile bool lidEdge = false;
void ARDUINO_ISR_ATTR onLidOpen() { lidEdge = true; }

// This single-core S2 latches short open events between visits to loop().
bool lidClosed() {
  noInterrupts();
  const bool opened = lidEdge;
  lidEdge = false;
  interrupts();
  return !opened && digitalRead(LID) == LOW;
}

void logState(uint32_t now) {
  static const char* const names[] = {
    "OPEN", "READY", "SLOW", "RISE", "FAST", "FALL",
    "DONE", "STOPPED", "LID_FAULT", "TIMING_FAULT"
  };
  static int previous = -1;
  static uint32_t last = 0;
  const int state = int(motor.state());
  const uint32_t interval = motor.running() ? 1000000 : 3000000;
  if (previous == state && uint32_t(now - last) < interval) return;
  previous = state;
  last = now;
  if (!Serial) return;  // USB cable may be power only
  char line[64];
  const int n = snprintf(line, sizeof(line), "%s,%lu,%lu.%lu,%lu\r\n",
    names[state], (unsigned long)(motor.elapsed() / 1000),
    (unsigned long)(motor.rpm10() / 10), (unsigned long)(motor.rpm10() % 10),
    (unsigned long)motor.pulses());
  if (n > 0 && n < int(sizeof(line)) && Serial.availableForWrite() >= n)
    Serial.write(reinterpret_cast<const uint8_t*>(line), n);
}

void setup() {
  pinMode(PUL, OUTPUT);
  digitalWrite(PUL, LOW);
  pinMode(DIR, OUTPUT);
  digitalWrite(DIR, HIGH);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  pinMode(KEY, INPUT_PULLUP);
  pinMode(LID, INPUT_PULLUP);  // COM to GND, NO to GPIO4, pressed when locked
  attachInterrupt(digitalPinToInterrupt(LID), onLidOpen, RISING);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
}

void loop() {
  const uint32_t now = micros();
  if (motor.tick(now, lidClosed(), digitalRead(KEY) == LOW)) {
    // One last check directly before the edge. There is no autonomous pulse train.
    if (lidClosed()) {
      digitalWrite(PUL, HIGH);
      delayMicroseconds(HIGH_US);
      digitalWrite(PUL, LOW);
      motor.pulseSent();
    } else {
      motor.openLid();
    }
  }
  digitalWrite(LED_BUILTIN, motor.led(now) ? HIGH : LOW);
  logState(now);
  delay(1);  // give USB and the scheduler time; do not wait for a serial monitor
}
