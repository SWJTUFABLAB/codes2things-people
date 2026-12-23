/*
  TB6600 chip-transfer wiring bring-up test
  ------------------------------------------
  Board: LOLIN S2 Mini (ESP32-S2)
  Wiring: the retained-TB6600 scheme, not the A4988 scheme.

  Safe defaults at boot:
      pump OFF (GPIO21 LOW)
      STEP idle LOW (GPIO3)
      servo PWM not started until a servo command is sent
      no automatic motor, servo or pump actions

  This sketch is ONLY for checking one peripheral at a time after rewiring.
  It does not run the transfer sequence. Upload TB6600Transfer.ino for that.

  Serial monitor: 115200 baud, no line ending.
  Commands are single characters; see '?' after opening the serial monitor.
*/

#include <Arduino.h>
#include <Wire.h>
#include "OledMini.h"

// Existing TB6600 wiring: keep these pin numbers unchanged.
constexpr uint8_t STEP_PIN = 3;
constexpr uint8_t DIR_PIN = 2;

// Added peripherals.
constexpr uint8_t OLED_SDA_PIN = 33;
constexpr uint8_t OLED_SCL_PIN = 35;
constexpr uint8_t IR_PIN = 4;
constexpr uint8_t SERVO_PIN = 18;
constexpr uint8_t PUMP_PIN = 21;
constexpr uint8_t BOOT_BUTTON_PIN = 0;
constexpr uint8_t OLED_HEIGHT = 64;
constexpr uint8_t OLED_ADDRESS = 0x3C;

// SG90 PWM. Only +/- jogging and centering are implemented in this test.
constexpr uint32_t SERVO_PWM_HZ = 50;
constexpr uint8_t SERVO_PWM_BITS = 14;
constexpr uint16_t SERVO_MIN_US = 500;
constexpr uint16_t SERVO_MAX_US = 2400;
constexpr float SERVO_JOG_DEG = 5.0f;
constexpr float SERVO_START_ANGLE = 90.0f;

// Relay-only test: energized for a limited time and then forced OFF.
constexpr uint32_t PUMP_TEST_MS = 1200;

// Motor-only test: a slow medium-angle out-and-back move, not a full rotation.
// Existing TB6600 is assumed to be set to 400 pulses/rev.
constexpr uint32_t JOG_PULSES = 100;     // 100 pulses = 90 degrees at 400 pulses/rev
constexpr uint32_t HALF_TURN_PULSES = 200; // 200 pulses = 180 degrees at 400 pulses/rev
constexpr uint32_t START_HZ = 60;
constexpr uint32_t CRUISE_HZ = 240;      // 240 pulses/s = 36 rpm at 400 pulses/rev
constexpr uint16_t RAMP_PULSES = 12;     // accelerate/decelerate over 12 pulses
constexpr uint16_t STEP_PULSE_US = 20;
// As in the original Motor60 sketch: DIR HIGH is the first test direction.
constexpr bool DIR_FORWARD_HIGH = true;

constexpr int IR_SAMPLES = 32;

OledMini oled;

bool pumpOn = false;
bool servoAttached = false;
float servoAngle = SERVO_START_ANGLE;
uint16_t lastIrRaw = 0;
bool irMeasured = false;
char stateText[24] = "READY ALL OFF";

void refreshDisplay() {
  if (!oled.ready()) return;
  char line[40];
  oled.printLine(0, "TB6600 BRING-UP TEST");
  oled.printLine(1, stateText);
  if (irMeasured) {
    snprintf(line, sizeof(line), "IR RAW:%u AVG%d", lastIrRaw, IR_SAMPLES);
  } else {
    snprintf(line, sizeof(line), "IR:-- PRESS I TO READ");
  }
  oled.printLine(2, line);
  if (servoAttached) {
    snprintf(line, sizeof(line), "SERVO:%u DEG PUMP:%s", (unsigned)lroundf(servoAngle),
             pumpOn ? "ON" : "OFF");
  } else {
    snprintf(line, sizeof(line), "SERVO:-- PUMP:%s", pumpOn ? "ON" : "OFF");
  }
  oled.printLine(3, line);
  oled.flush();
}

void setState(const char *text) {
  strncpy(stateText, text, sizeof(stateText) - 1);
  stateText[sizeof(stateText) - 1] = '\0';
  refreshDisplay();
}

uint16_t readIrAverage() {
  uint32_t sum = 0;
  for (int i = 0; i < IR_SAMPLES; ++i) {
    sum += analogRead(IR_PIN);
    delayMicroseconds(150);
  }
  return (uint16_t)(sum / IR_SAMPLES);
}

// During a blocking test, BOOT or any received serial character stops it.
bool stopRequested() {
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) return true;
  while (Serial.available()) {
    Serial.read();
    return true;
  }
  return false;
}

void printHelp() {
  Serial.println();
  Serial.println(F("=== TB6600 BRING-UP TEST : commands, single character, no line ending ==="));
  Serial.println(F("  ?  status                 h  help"));
  Serial.println(F("  i  read GP2Y0A41 raw ADC now (press again with chip absent/present)"));
  Serial.println(F("  o  redraw the OLED test screen"));
  Serial.println(F("  p  pump ON for 1.2 s, then automatic OFF (BOOT or any serial key stops)"));
  Serial.println(F("  +  servo +5 deg           -  servo -5 deg     c  servo to 90 deg"));
  Serial.println(F("  m  motor: 100 pulses slow forward (about 90 deg), then 100 pulses back"));
  Serial.println(F("  n  motor: 200 pulses slow forward (about 180 deg), then 200 pulses back"));
  Serial.println(F("  x  stop an active test / force pump OFF"));
  Serial.println(F("No action is automatic. Servo PWM starts on the first +, - or c."));
  Serial.println(F("During p/m only stop input is polled; other keys are discarded."));
  Serial.println();
}

void printStatus() {
  Serial.println();
  Serial.println(F("=== STATUS / SAFE BRING-UP TEST ==="));
  Serial.printf("STEP=GPIO%u (idle LOW)  DIR=GPIO%u (%s)  ENABLE not wired\n", STEP_PIN, DIR_PIN,
                DIR_FORWARD_HIGH ? "HIGH first" : "LOW first");
  Serial.printf("IR GPIO%u: raw=%u%s (12-bit ADC, 0..4095)\n", IR_PIN, lastIrRaw,
                irMeasured ? "" : " [not sampled yet - send i]");
  Serial.printf("Servo GPIO%u: pinned=%s current=%u deg, PWM=%s\n", SERVO_PIN,
                servoAttached ? "yes" : "no", (unsigned)lroundf(servoAngle),
                servoAttached ? "running" : "not started");
  Serial.printf("Pump GPIO%u: %s (HIGH should mean ON through S8050 + low-trigger relay)\n", PUMP_PIN,
                pumpOn ? "ON" : "OFF");
  Serial.printf("BOOT/GPIO%u: abort input, active LOW | state=%s\n", BOOT_BUTTON_PIN, stateText);
  Serial.println(F("Test order: OLED -> IR -> relay click/pump -> servo jog -> motor jog."));
}

void readInfrared() {
  lastIrRaw = readIrAverage();
  irMeasured = true;
  Serial.printf("[IR] GPIO%u averaged raw=%u (32 samples, 12-bit ADC)\n", IR_PIN, lastIrRaw);
  Serial.println(F("     Measure once with no chip, then again with the chip at the real sensing position."));
  Serial.println(F("     Expect a clear, repeatable difference; the test program applies no threshold."));
  setState("IR SAMPLE DONE");
}

void redrawOled() {
  lastIrRaw = readIrAverage();
  irMeasured = true;
  setState("OLED TEST OK");
  if (oled.ready()) {
    Serial.println(F("[oled] SSD1306 acknowledged and screen refreshed."));
  } else {
    Serial.println(F("[oled] No response at 0x3C. Check 3V3, GND, SDA=GPIO33, SCL=GPIO35."));
  }
}

bool ensureServoAttached() {
  if (servoAttached) return true;
  if (!ledcAttach(SERVO_PIN, SERVO_PWM_HZ, SERVO_PWM_BITS)) {
    Serial.println(F("[fault] LEDC attach failed on GPIO18."));
    return false;
  }
  servoAttached = true;
  return true;
}

bool writeServoAngle(float angle) {
  if (angle < 0.0f) angle = 0.0f;
  if (angle > 180.0f) angle = 180.0f;
  if (!ensureServoAttached()) return false;
  const float pulseUs = SERVO_MIN_US + (SERVO_MAX_US - SERVO_MIN_US) * angle / 180.0f;
  const uint32_t maxDuty = (1UL << SERVO_PWM_BITS) - 1;
  const uint32_t duty = (uint32_t)lroundf(pulseUs * (float)maxDuty / 20000.0f);
  if (!ledcWrite(SERVO_PIN, duty)) {
    Serial.println(F("[fault] LEDC write failed on GPIO18."));
    return false;
  }
  servoAngle = angle;
  return true;
}

void moveServo(float delta) {
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    Serial.println(F("[blocked] BOOT is held low."));
    return;
  }
  const float target = constrain(servoAngle + delta, 0.0f, 180.0f);
  if (!writeServoAngle(target)) return;
  const unsigned pulse = (unsigned)lroundf(SERVO_MIN_US + (SERVO_MAX_US - SERVO_MIN_US) * servoAngle / 180.0f);
  Serial.printf("[servo] command=%u deg, PWM approx %u us at 50 Hz\n", (unsigned)lroundf(servoAngle), pulse);
  Serial.println(F("        First move is centered near 90 deg. Jog in 5 deg steps; keep mechanism clear."));
  setState("SERVO JOG OK");
}

// Momentary relay/pump test. It cannot be left ON by p.
void testPumpMomentary() {
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    Serial.println(F("[blocked] BOOT is held low."));
    return;
  }
  setState("PUMP TEST ON");
  pumpOn = true;
  digitalWrite(PUMP_PIN, HIGH);
  refreshDisplay();
  Serial.println(F("[pump] GPIO21 HIGH for 1.2 s. Expected: S8050 on -> IN low -> relay closes -> pump runs."));

  const uint32_t start = millis();
  bool stopped = false;
  while ((uint32_t)(millis() - start) < PUMP_TEST_MS) {
    if (stopRequested()) {
      stopped = true;
      break;
    }
    delay(5);
  }
  digitalWrite(PUMP_PIN, LOW);
  pumpOn = false;
  setState(stopped ? "PUMP STOPPED" : "PUMP TEST DONE");
  if (stopped) {
    Serial.println(F("[pump] STOPPED early. GPIO21 forced LOW."));
  } else {
    Serial.println(F("[pump] OFF again. If it ran backwards in logic, do not power the pump until HW-803 trigger/S8050 is checked."));
  }
}

void setMotorDirection(bool forward) {
  bool high = forward ? DIR_FORWARD_HIGH : !DIR_FORWARD_HIGH;
  digitalWrite(DIR_PIN, high ? HIGH : LOW);
  delayMicroseconds(20);
}

bool moveTestPulses(uint32_t count) {
  const uint32_t ramp = min<uint32_t>(RAMP_PULSES, max<uint32_t>(1, count / 2));
  uint32_t next = micros();
  for (uint32_t i = 0; i < count; ++i) {
    if (stopRequested()) return false;
    const uint32_t edge = min(i, count - 1 - i);
    uint32_t hz = CRUISE_HZ;
    if (ramp > 1 && edge < ramp) {
      hz = START_HZ + (CRUISE_HZ - START_HZ) * edge / (ramp - 1);
    }
    const uint32_t interval = 1000000UL / hz;
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(STEP_PULSE_US);
    digitalWrite(STEP_PIN, LOW);
    next += interval;
    while ((int32_t)(micros() - next) < 0) {
      if (stopRequested()) return false;
      delayMicroseconds(20);
    }
  }
  return true;
}

void testMotorJog(bool halfTurn) {
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    Serial.println(F("[blocked] BOOT is held low."));
    return;
  }
  const uint32_t count = halfTurn ? HALF_TURN_PULSES : JOG_PULSES;
  if (halfTurn) {
    Serial.println(F("[motor] Half-turn out-and-back test: 200 pulses each way, 400 pulses/rev assumed."));
    Serial.println(F("        About 180 deg out, then 200 pulses back to the start. TB6600 12 V must be ON."));
  } else {
    Serial.println(F("[motor] Medium out-and-back test: 100 pulses each way, 400 pulses/rev assumed."));
    Serial.println(F("        About 90 deg out, then back. TB6600 12 V must be ON."));
  }
  setState("MOTOR OUT");
  setMotorDirection(true);
  bool ok = moveTestPulses(count);
  if (ok) {
    setState("MOTOR BACK");
    const uint32_t pauseStart = millis();
    while ((uint32_t)(millis() - pauseStart) < 150) {
      if (stopRequested()) {
        ok = false;
        break;
      }
      delay(5);
    }
  }
  if (ok) {
    setMotorDirection(false);
    ok = moveTestPulses(count);
  }
  digitalWrite(STEP_PIN, LOW);
  if (ok) {
    setState("MOTOR TEST DONE");
    Serial.println(F("[motor] Out-and-back finished. It should be near the starting angle."));
    Serial.println(F("        No motion? Check 12 V, TB6600 PUL+/DIR+ wiring and current setting."));
  } else {
    setState("STOPPED - CHECK");
    Serial.println(F("[motor] STOPPED mid-test. Do not assume it is back at start."));
    Serial.println(F("        Remove 12 V if needed, reposition mechanism at 0 deg, then retest."));
  }
}

void handleCommand(char c) {
  if (c == '\r' || c == '\n' || c == ' ' || c == '\t') return;
  if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');

  switch (c) {
    case '?':
      lastIrRaw = readIrAverage();
      irMeasured = true;
      printStatus();
      refreshDisplay();
      break;
    case 'H':
      printHelp();
      break;
    case 'I':
      readInfrared();
      break;
    case 'O':
      redrawOled();
      break;
    case 'P':
      testPumpMomentary();
      break;
    case '+':
      moveServo(SERVO_JOG_DEG);
      break;
    case '-':
      moveServo(-SERVO_JOG_DEG);
      break;
    case 'C':
      if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
        Serial.println(F("[blocked] BOOT is held low."));
      } else {
        // Center command: after boot servoAngle is already 90, so write it now.
        if (writeServoAngle(90.0f)) {
          Serial.println(F("[servo] command=90 deg (approx 1450 us at 50 Hz)."));
          setState("SERVO CENTER 90");
        }
      }
      break;
    case 'M':
      testMotorJog(false);
      break;
    case 'N':
      testMotorJog(true);
      break;
    case 'X':
      digitalWrite(PUMP_PIN, LOW);
      pumpOn = false;
      digitalWrite(STEP_PIN, LOW);
      setState("STOP ALL ACTIVE");
      Serial.println(F("[stop] Idle: pump forced OFF, STEP LOW. An active p/m test is stopped by any serial byte."));
      break;
    default:
      Serial.println(F("[serial] Unknown command. Send ? for status or h for help."));
      break;
  }
}

void setup() {
  // Establish safe output levels before doing anything else.
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);
  pinMode(STEP_PIN, OUTPUT);
  digitalWrite(STEP_PIN, LOW);
  pinMode(DIR_PIN, OUTPUT);
  digitalWrite(DIR_PIN, DIR_FORWARD_HIGH ? HIGH : LOW);
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

  Serial.begin(115200);
  delay(300);

  analogReadResolution(12);
  analogSetPinAttenuation(IR_PIN, ADC_11db);

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  Wire.setClock(400000);
  const bool oledOk = oled.begin(OLED_HEIGHT, OLED_ADDRESS, Wire);

  lastIrRaw = readIrAverage();
  irMeasured = true;
  refreshDisplay();

  Serial.println(F("\nTB6600 BRING-UP TEST ready. All outputs safe: pump OFF, STEP idle, servo PWM not started."));
  Serial.printf("[oled] SSD1306 at 0x%02X: %s\n", OLED_ADDRESS, oledOk ? "OK" : "not found; serial tests still work");
  Serial.printf("[safe] pump=GPIO%u LOW, STEP=GPIO%u LOW, servo=GPIO%u not attached yet\n", PUMP_PIN, STEP_PIN, SERVO_PIN);
  printHelp();
  printStatus();
}

void loop() {
  while (Serial.available()) {
    handleCommand((char)Serial.read());
  }
  delay(10);
}
