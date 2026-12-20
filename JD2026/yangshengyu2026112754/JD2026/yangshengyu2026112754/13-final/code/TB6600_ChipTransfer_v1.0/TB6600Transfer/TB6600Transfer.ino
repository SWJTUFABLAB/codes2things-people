/*
  Chip transfer mechanism for LOLIN S2 Mini + TB6600
  ---------------------------------------------------
  Keeps the existing TB6600 wiring:
      GPIO3 -> PUL+, GPIO2 -> DIR+, PUL-/DIR- -> S2 GND, ENA unused.
  Adds:
      OLED SDA/SCL   GPIO33 / GPIO35
      IR divider tap GPIO4  (ADC1)
      SG90 signal    GPIO18 (LEDC 50 Hz PWM)
      Relay driver   GPIO21 -> 1 kOhm -> S8050 base
      BOOT button    GPIO0  (active-low stop while a motion is running)

  Board in Arduino IDE: "LOLIN S2 Mini"
  Library requirement: none beyond the installed ESP32 Arduino core.

  IMPORTANT - configuration verified on this mechanism (2026-12-20)
  - TB6600 DIP: S1 ON, S2 OFF, S3 ON = 2/A, 400 pulses/rev (1.8 deg motor).
    S4 ON, S5 ON, S6 ON = 0.5 A conservative current limit for the
    BOHONG 42HB34F08AB-14 motor (approx. 0.8 A rated; no resistance test).
    180 degrees = 200 STEP pulses.
  - IR calibration accepts EITHER polarity and detects it automatically.
    On this mechanism calibrated EMPTY=3289, CHIP=2838, threshold=3063,
    so chip presence is "ADC below threshold".
  - POWER-ON AUTO START: with saved U/D and E/C calibration, the firmware
    commands the servo to UP, waits for a plausible IR reading, then arms
    automatic detection after AUTO_ARM_DELAY_MS (5000 ms) without serial input.
    It does NOT run a cycle at boot by itself; a chip must be detected while
    armed. All supplies (USB, external 5 V, pump supply, TB6600 12 V) must be
    present before a chip is placed. BOOT or 'A' during the delay cancels it.
  - OLED now shows AUTO state, current stage, live IR/threshold, pump and servo.
  - The TB6600 ENABLE input is not wired, so stopping pulses does NOT remove
    motor holding current. Turn off the 12 V motor supply when necessary.
    The motor had previously overheated; low current and short tests are safer,
    but replacement is still recommended if winding insulation was damaged.
  - Hardware bring-up: the replacement SG90 moved; U=105 deg (raised) and
    D=90 deg (lowered) were saved and the servo T test completed. IR E/C was
    calibrated. Both manual G and automatic A were run with a real chip and
    the user confirmed the revised transfer result was correct.
  - REVISED CYCLE (current code): start at 0 deg, servo raised, pump OFF ->
    rotate +180 deg to the CHIP position -> pump ON -> servo DOWN -> hold at
    the CHIP position for ~20 s -> servo UP lifting chip -> rotate -180 deg
    back to 0 deg PLACE position -> servo DOWN -> pump OFF and vent 1.5 s ->
    servo UP -> finish at 0 deg, raised, pump OFF. Automatic detection remains
    at the 0-degree idle position, as explicitly requested. The power-on
    auto-start and new OLED status layout are compile-tested; fresh upload and
    bench confirmation are still required.
*/

#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include "OledMini.h"

// -----------------------------------------------------------------------------
// Existing wiring: do not change these two GPIO numbers.
// -----------------------------------------------------------------------------
constexpr uint8_t STEP_PIN = 3;
constexpr uint8_t DIR_PIN = 2;

// New peripherals.
constexpr uint8_t OLED_SDA_PIN = 33;
constexpr uint8_t OLED_SCL_PIN = 35;
constexpr uint8_t IR_PIN = 4;
constexpr uint8_t SERVO_PIN = 18;
constexpr uint8_t PUMP_PIN = 21;
constexpr uint8_t BOOT_BUTTON_PIN = 0;
constexpr uint8_t OLED_HEIGHT = 64;
constexpr uint8_t OLED_ADDRESS = 0x3C;

// -----------------------------------------------------------------------------
// Mechanical / driver settings. Change only after understanding each item.
// -----------------------------------------------------------------------------
constexpr uint32_t PULSES_PER_REV = 400;  // verified DIP now: 2/A, 400 pulses/rev
constexpr uint32_t HALF_TURN_PULSES = PULSES_PER_REV / 2;  // 200 pulses = 180 degrees

// TB6600 needs no ENABLE wire for this design. Going from the 0-degree
// idle/place position toward the 180-degree chip position uses DIR HIGH, as
// in the original Motor60 sketch. Send 'V' on the serial monitor if the
// physical rotation is reversed (then reset/reposition at 0 degrees).
constexpr bool DIR_TO_CHIP_HIGH = true;
constexpr uint32_t STEP_START_HZ = 80;
constexpr uint32_t STEP_CRUISE_HZ = 400;  // 400 pulses/s = 60 rpm at 400 pulses/rev
constexpr uint16_t STEP_RAMP_PULSES = 60; // acceleration and deceleration length each
constexpr uint16_t STEP_PULSE_US = 20;

// SG90 PWM calibration. The two named positions are learned through serial 'U'/'D'.
constexpr uint32_t SERVO_PWM_HZ = 50;
constexpr uint8_t SERVO_PWM_BITS = 14;
constexpr uint16_t SERVO_MIN_US = 500;
constexpr uint16_t SERVO_MAX_US = 2400;
constexpr float SERVO_JOG_DEG = 5.0f;
constexpr float SERVO_START_ANGLE = 90.0f;

// Revised process timing (requested 2026-12-20):
// rotate to chip position FIRST, then pump ON and lower; stay at the chip
// contact position for about 20 seconds with vacuum applied. Then lift,
// carry back to 0 deg, place, pump OFF and vent.
constexpr uint32_t SERVO_TRAVEL_MS = 500;
constexpr uint32_t CHIP_HOLD_MS = 20000;  // ~20 s at CHIP position, pump ON, servo at DOWN
constexpr uint32_t VENT_MS = 1500;

// GP2Y0A41 is nonlinear; only an occupied/empty threshold is used.
constexpr int IR_SAMPLES = 32;
constexpr uint16_t IR_MIN_SPAN = 120;  // required ADC separation for calibration
// A raw reading far outside the calibrated EMPTY/CHIP range means the analog
// front end is unpowered, disconnected or saturated. It must never be
// mistaken for a chip just because "below threshold = chip".
constexpr uint16_t IR_PLAUSIBLE_MARGIN = 300;

// Power-on automatic detection (requested 2026-12-20):
// after calibration is present and the IR reading is plausible for a short
// settling interval, the firmware arms itself without any serial command.
constexpr bool AUTO_START_ON_BOOT = true;
constexpr uint32_t AUTO_ARM_DELAY_MS = 5000;

constexpr const char *NVS_NAMESPACE = "chipmove";

OledMini oled;
Preferences prefs;

bool pumpOn = false;
bool servoAttached = false;
bool dirInverted = false;

bool upValid = false;
bool downValid = false;
uint8_t upAngle = 90;
uint8_t downAngle = 90;
float servoAngle = SERVO_START_ANGLE;

bool emptyValid = false;
bool chipValid = false;
uint16_t irEmptyRaw = 0;
uint16_t irChipRaw = 0;
uint16_t lastIrRaw = 0;

bool autoEnabled = false;
bool autoArmed = true;
bool running = false;
bool abortFlag = false;
bool autoStartPending = false;
uint32_t autoReadyAt = 0;

char stageText[24] = "STANDBY";

// -----------------------------------------------------------------------------
// Small helpers
// -----------------------------------------------------------------------------
bool servoCalibrated() {
  return upValid && downValid && abs((int)upAngle - (int)downAngle) >= 5;
}

uint16_t irSpan() {
  const int difference = (int)irChipRaw - (int)irEmptyRaw;
  return (uint16_t)(difference < 0 ? -difference : difference);
}

bool irCalibrated() {
  return emptyValid && chipValid && irSpan() >= IR_MIN_SPAN;
}

uint16_t irThreshold() {
  return (uint16_t)(((uint32_t)irEmptyRaw + irChipRaw) / 2);
}

bool irReadingPlausible(uint16_t raw) {
  if (!irCalibrated()) return false;
  const int calibratedLow = min(irEmptyRaw, irChipRaw);
  const int calibratedHigh = max(irEmptyRaw, irChipRaw);
  const int low = max(0, calibratedLow - (int)IR_PLAUSIBLE_MARGIN);
  const int high = min(4095, calibratedHigh + (int)IR_PLAUSIBLE_MARGIN);
  return raw >= low && raw <= high;
}

bool irPresent(uint16_t raw) {
  if (!irReadingPlausible(raw)) return false;
  // The real mechanism reads high on an empty table and LOW with a chip.
  // Supporting both directions also makes the calibration independent of
  // mounting geometry, reflectivity and sensor batch.
  return (irChipRaw < irEmptyRaw) ? (raw < irThreshold()) : (raw > irThreshold());
}

uint16_t readIrAverage() {
  uint32_t sum = 0;
  for (int i = 0; i < IR_SAMPLES; ++i) {
    sum += analogRead(IR_PIN);
    delayMicroseconds(150);
  }
  return (uint16_t)(sum / IR_SAMPLES);
}

void setPump(bool on) {
  pumpOn = on;
  digitalWrite(PUMP_PIN, pumpOn ? HIGH : LOW);
  refreshDisplay();
}

const char *autoStatusText() {
  if (autoStartPending) return "STARTING";
  if (running) return "RUNNING";
  if (autoEnabled) return autoArmed ? "ARMED" : "WAIT CLEAR";
  return "OFF";
}

void refreshDisplay() {
  if (!oled.ready()) return;
  char line[40];
  snprintf(line, sizeof(line), "TB6600 AUTO:%s", autoStatusText());
  oled.printLine(0, line);
  snprintf(line, sizeof(line), "STATE:%s", stageText);
  oled.printLine(1, line);
  if (irCalibrated()) {
    if (!irReadingPlausible(lastIrRaw)) {
      snprintf(line, sizeof(line), "IR:%u SENSOR FAULT", lastIrRaw);
    } else {
      snprintf(line, sizeof(line), "IR:%u TH:%u %s", lastIrRaw, irThreshold(),
               irPresent(lastIrRaw) ? "CHIP" : "EMPTY");
    }
  } else {
    snprintf(line, sizeof(line), "IR:%u TH:-- CAL E/C", lastIrRaw);
  }
  oled.printLine(2, line);
  if (servoAttached) {
    snprintf(line, sizeof(line), "PUMP:%s SERVO:%u DEG", pumpOn ? "ON" : "OFF",
             (unsigned)lroundf(servoAngle));
  } else {
    snprintf(line, sizeof(line), "PUMP:%s SERVO:--", pumpOn ? "ON" : "OFF");
  }
  oled.printLine(3, line);
  oled.flush();
}

void setStage(const char *text) {
  if (strcmp(stageText, text) == 0) return;
  strncpy(stageText, text, sizeof(stageText) - 1);
  stageText[sizeof(stageText) - 1] = '\0';
  refreshDisplay();
}

bool abortRequested() {
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) return true;
  while (Serial.available()) {
    int c = Serial.read();
    if (c == 'X' || c == 'x' || c == '!') abortFlag = true;
  }
  return abortFlag;
}

bool waitAbortable(uint32_t durationMs) {
  const uint32_t start = millis();
  while ((uint32_t)(millis() - start) < durationMs) {
    if (abortRequested()) return false;
    delay(5);
  }
  return !abortRequested();
}

bool beginAction() {
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    Serial.println(F("[blocked] BOOT button is held low."));
    return false;
  }
  abortFlag = false;
  return true;
}

// -----------------------------------------------------------------------------
// SG90: hardware PWM generated by LEDC, no Servo library needed.
// -----------------------------------------------------------------------------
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

bool servoGoto(float angle) {
  if (!writeServoAngle(angle)) return false;
  Serial.printf("[servo] target %u deg\n", (unsigned)lroundf(servoAngle));
  return true;
}

void saveServoUp() {
  upAngle = (uint8_t)lroundf(servoAngle);
  upValid = true;
  prefs.putUShort("upDeg", upAngle);
  prefs.putBool("upOK", true);
  Serial.printf("[cal] UP/raised position saved: %u deg\n", upAngle);
  if (!servoCalibrated()) {
    Serial.println(F("[cal] Servo not ready: save a different DOWN position with 'D' (>=5 deg apart)."));
  }
  refreshDisplay();
}

void saveServoDown() {
  downAngle = (uint8_t)lroundf(servoAngle);
  downValid = true;
  prefs.putUShort("dnDeg", downAngle);
  prefs.putBool("dnOK", true);
  Serial.printf("[cal] DOWN/lowered position saved: %u deg\n", downAngle);
  if (!servoCalibrated()) {
    Serial.println(F("[cal] Servo not ready: save a different UP position with 'U' (>=5 deg apart)."));
  }
  refreshDisplay();
}

// -----------------------------------------------------------------------------
// TB6600: original GPIO3 = PUL+, GPIO2 = DIR+, no ENABLE connection.
// -----------------------------------------------------------------------------
void setDirection(bool towardChip) {
  bool high = towardChip ? DIR_TO_CHIP_HIGH : !DIR_TO_CHIP_HIGH;
  if (dirInverted) high = !high;
  digitalWrite(DIR_PIN, high ? HIGH : LOW);
  delayMicroseconds(20);  // TB6600 DIR setup time is far shorter than this.
}

// Move exactly one calibrated half-turn with a trapezoidal speed profile.
bool moveHalfTurn(bool towardChip) {
  setDirection(towardChip);
  const uint32_t count = HALF_TURN_PULSES;
  const uint32_t ramp = min<uint32_t>(STEP_RAMP_PULSES, max<uint32_t>(1, count / 2));
  uint32_t next = micros();

  for (uint32_t i = 0; i < count; ++i) {
    if (abortRequested()) return false;
    const uint32_t edge = min(i, count - 1 - i);
    uint32_t hz = STEP_CRUISE_HZ;
    if (ramp > 1 && edge < ramp) {
      hz = STEP_START_HZ + (STEP_CRUISE_HZ - STEP_START_HZ) * edge / (ramp - 1);
    }
    const uint32_t interval = 1000000UL / hz;

    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(STEP_PULSE_US);
    digitalWrite(STEP_PIN, LOW);

    next += interval;
    while ((int32_t)(micros() - next) < 0) {
      if (abortRequested()) return false;
      delayMicroseconds(20);
    }
  }
  return true;
}

// -----------------------------------------------------------------------------
// One complete transfer cycle.
// -----------------------------------------------------------------------------
bool runOneCycle(bool automatic) {
  if (!servoCalibrated()) {
    Serial.println(F("[not ready] Calibrate servo: '+'/'-', 'U' for raised, 'D' for lowered."));
    return false;
  }
  if (!beginAction()) return false;

  running = true;
  Serial.println(automatic ? F("[cycle] automatic start") : F("[cycle] manual start"));
  Serial.printf("[cycle] servo UP=%u, DOWN=%u, directionInverted=%d, half-turn=%lu pulses\n",
                upAngle, downAngle, dirInverted, (unsigned long)HALF_TURN_PULSES);
  Serial.printf("[cycle] NEW ORDER: rotate to CHIP -> pump ON -> lower -> hold %lu ms -> lift -> return to PLACE -> pump OFF/vent -> lift\n",
                (unsigned long)CHIP_HOLD_MS);

  auto sequence = [&]() -> bool {
    // 1) Rotate to the chip position with suction cup raised and pump OFF.
    setStage("ROTATE TO CHIP");
    if (!moveHalfTurn(true)) return false;

    // 2) Only after arriving: switch the vacuum pump ON.
    setStage("PUMP ON");
    setPump(true);

    // 3) Lower to the real chip contact position while the pump is running.
    setStage("LOWER TO PICK");
    if (!servoGoto(downAngle)) return false;
    if (!waitAbortable(SERVO_TRAVEL_MS)) return false;

    // 4) Stay at the chip position, pump ON and servo DOWN, for about 20 s.
    setStage("VACUUM HOLD 20S");
    if (!waitAbortable(CHIP_HOLD_MS)) return false;

    // 5) Lift the picked chip; vacuum stays ON.
    setStage("LIFT CHIP");
    if (!servoGoto(upAngle)) return false;
    if (!waitAbortable(SERVO_TRAVEL_MS)) return false;

    // 6) Carry it back through 180 degrees to the 0-degree place position.
    setStage("RETURN TO PLACE");
    if (!moveHalfTurn(false)) return false;

    // 7) Lower at the place position, then release vacuum and vent.
    setStage("LOWER TO PLACE");
    if (!servoGoto(downAngle)) return false;
    if (!waitAbortable(SERVO_TRAVEL_MS)) return false;

    setStage("PUMP OFF VENT");
    setPump(false);
    if (!waitAbortable(VENT_MS)) return false;

    // 8) Lift at 0 degrees. Already back at the starting position: no extra turn.
    setStage("LIFT RELEASE");
    if (!servoGoto(upAngle)) return false;
    if (!waitAbortable(SERVO_TRAVEL_MS)) return false;
    return true;
  };

  const bool ok = sequence();
  setPump(false);
  running = false;

  if (ok) {
    setStage("DONE AT ZERO");
    Serial.println(F("[cycle] DONE: back at 0 deg, pump off, servo raised."));
  } else {
    autoEnabled = false;
    autoArmed = false;
    setStage("STOPPED - RESET");
    Serial.println(F("[cycle] STOPPED / FAULT. Pump is OFF. Motor may still hold torque."));
    Serial.println(F("[cycle] Driver position is no longer guaranteed: reset, reposition at 0 deg, re-arm."));
  }
  return ok;
}

// -----------------------------------------------------------------------------
// Serial calibration and status
// -----------------------------------------------------------------------------
void printHelp() {
  Serial.println();
  Serial.println(F("=== TB6600 CHIP TRANSFER / serial commands (no line ending) ==="));
  Serial.println(F("  ?   status and current calibration"));
  Serial.println(F("  +   servo angle +5 deg       -   servo angle -5 deg"));
  Serial.println(F("  U   save current angle as UP/raised"));
  Serial.println(F("  D   save current angle as DOWN/lowered"));
  Serial.println(F("  T   test saved UP -> DOWN -> UP (no motor/pump)"));
  Serial.println(F("  P   toggle pump while idle (bench test; keep pump load safe)"));
  Serial.println(F("  E   teach IR EMPTY reading   C   teach IR CHIP reading"));
  Serial.println(F("  V   reverse motor half-turn direction (persistent)"));
  Serial.println(F("  G   run one cycle: rotate to CHIP -> pump -> lower -> hold 20s -> lift -> back -> place/vent -> lift"));
  Serial.println(F("  A   toggle auto mode; during boot arming it cancels auto-start"));
  Serial.println(F("  X   stop during a cycle; BOOT button also stops"));
  Serial.println(F("During a cycle only X/BOOT is polled. Pump is forced OFF on stop."));
  Serial.println(F("If stopped mid-cycle: reset, manually restore 0 deg, then re-arm."));
  Serial.println();
}

void printStatus() {
  Serial.println();
  Serial.println(F("=== STATUS ==="));
  Serial.printf("TB6600: STEP=GPIO%u DIR=GPIO%u, ENA unused, %lu pulses/rev, half-turn=%lu pulses\n",
                STEP_PIN, DIR_PIN, (unsigned long)PULSES_PER_REV, (unsigned long)HALF_TURN_PULSES);
  Serial.printf("Motor speed: start=%lu Hz cruise=%lu Hz; toward-CHIP DIR level=%s%s\n",
                (unsigned long)STEP_START_HZ, (unsigned long)STEP_CRUISE_HZ,
                DIR_TO_CHIP_HIGH ? "HIGH" : "LOW", dirInverted ? " (INVERTED by V)" : "");
  const char *sensorState = !irCalibrated() ? "NOT CALIBRATED"
                            : (!irReadingPlausible(lastIrRaw) ? "SENSOR FAULT / CHECK 5V"
                                                               : (irPresent(lastIrRaw) ? "CHIP PRESENT" : "EMPTY"));
  Serial.printf("IR GPIO%u: raw(avg %d)=%u | empty=%u%s chip=%u%s | threshold=%s | sensor=%s\n",
                IR_PIN, IR_SAMPLES, lastIrRaw,
                irEmptyRaw, emptyValid ? "" : "(?)", irChipRaw, chipValid ? "" : "(?)",
                irCalibrated() ? String(irThreshold()).c_str() : "--",
                sensorState);
  if (emptyValid && chipValid) {
    Serial.printf("IR calibration: |chip-empty|=%u counts (need >=%u), direction=%s\n",
                  irSpan(), IR_MIN_SPAN,
                  (irChipRaw < irEmptyRaw) ? "CHIP LOWERS ADC" : "CHIP RAISES ADC");
  }
  Serial.printf("Servo GPIO%u: current=%d deg | UP=%u%s DOWN=%u%s | PWM attached=%s | calibrated=%s\n",
                SERVO_PIN, (int)lroundf(servoAngle), upAngle, upValid ? "" : "(?)",
                downAngle, downValid ? "" : "(?)", servoAttached ? "yes" : "no",
                servoCalibrated() ? "yes" : "no");
  Serial.printf("Pump GPIO%u: %s | automatic=%s bootStarting=%s armed=%s | stage=%s\n",
                PUMP_PIN, pumpOn ? "ON" : "OFF", autoEnabled ? "ON" : "OFF",
                autoStartPending ? "yes" : "no", autoArmed ? "yes" : "no", stageText);
  Serial.println(F("Calibration is stored in NVS; '?' is status, 'G' is manual cycle, 'A' is auto."));
  Serial.println(F("AUTO_START_ON_BOOT: waits for a plausible IR reading, then arms after the boot delay."));
}

void teachEmpty() {
  if (pumpOn) {
    Serial.println(F("[cal] Turn pump OFF with P before teaching EMPTY."));
    return;
  }
  irEmptyRaw = readIrAverage();
  lastIrRaw = irEmptyRaw;
  emptyValid = true;
  prefs.putUShort("irEmpty", irEmptyRaw);
  prefs.putBool("emptyOK", true);
  Serial.printf("[cal] EMPTY saved: %u\n", irEmptyRaw);
  if (emptyValid && chipValid) {
    if (irCalibrated()) {
      Serial.printf("[cal] IR ready. threshold=%u; %s\n", irThreshold(),
                    (irChipRaw < irEmptyRaw) ? "CHIP LOWERS ADC (below threshold = present)"
                                             : "CHIP RAISES ADC (above threshold = present)");
    } else {
      Serial.printf("[cal] Invalid IR pair: |chip-empty|=%u counts, need >=%u. Repeat E/C.\n",
                    irSpan(), IR_MIN_SPAN);
    }
  }
  refreshDisplay();
}

void teachChip() {
  if (pumpOn) {
    Serial.println(F("[cal] Turn pump OFF with P before teaching CHIP. Hold a real chip at the sensing position."));
    return;
  }
  irChipRaw = readIrAverage();
  lastIrRaw = irChipRaw;
  chipValid = true;
  prefs.putUShort("irChip", irChipRaw);
  prefs.putBool("chipOK", true);
  Serial.printf("[cal] CHIP saved: %u\n", irChipRaw);
  if (emptyValid && chipValid) {
    if (irCalibrated()) {
      Serial.printf("[cal] IR ready. threshold=%u; %s\n", irThreshold(),
                    (irChipRaw < irEmptyRaw) ? "CHIP LOWERS ADC (below threshold = present)"
                                             : "CHIP RAISES ADC (above threshold = present)");
    } else {
      Serial.printf("[cal] Invalid IR pair: |chip-empty|=%u counts, need >=%u. Check power/divider/position and repeat E/C.\n",
                    irSpan(), IR_MIN_SPAN);
    }
  }
  refreshDisplay();
}

void handleCommand(char c) {
  if (c == '\r' || c == '\n' || c == ' ' || c == '\t') return;
  if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');

  if (c == '?') {
    lastIrRaw = readIrAverage();
    printStatus();
    refreshDisplay();
    return;
  }

  if (c == 'X' || c == '!') {
    if (running) {
      abortFlag = true;
      return;
    }
    abortFlag = false;
    if (pumpOn) {
      setPump(false);
      setStage("PUMP TEST OFF");
      Serial.println(F("[pump] OFF."));
    } else {
      Serial.println(F("[stop] Nothing is running."));
    }
    return;
  }

  if (running) return;
  if ((autoEnabled || autoStartPending) && c != 'A') {
    Serial.println(F("[auto] Automatic mode/arming is active. Send A first to cancel it for manual commands."));
    return;
  }

  switch (c) {
    case '+':
    case '-': {
      if (!beginAction()) return;
      float target = servoAngle + ((c == '+') ? SERVO_JOG_DEG : -SERVO_JOG_DEG);
      if (target < 0.0f) target = 0.0f;
      if (target > 180.0f) target = 180.0f;
      if (writeServoAngle(target)) {
        Serial.printf("[servo] angle=%u deg, approx pulse=%u us\n", (unsigned)lroundf(servoAngle),
                      (unsigned)lroundf(SERVO_MIN_US + (SERVO_MAX_US - SERVO_MIN_US) * servoAngle / 180.0f));
        setStage("SERVO CAL");
      }
      break;
    }
    case 'U':
      if (!servoAttached) {
        Serial.println(F("[cal] Move servo with + or - first, then save its position."));
      } else {
        saveServoUp();
      }
      break;
    case 'D':
      if (!servoAttached) {
        Serial.println(F("[cal] Move servo with + or - first, then save its position."));
      } else {
        saveServoDown();
      }
      break;
    case 'T': {
      if (!servoCalibrated()) {
        Serial.println(F("[not ready] Save distinct UP and DOWN angles with U and D first."));
        break;
      }
      if (pumpOn) {
        Serial.println(F("[test] Pump is ON; turn it OFF with P first."));
        break;
      }
      if (!beginAction()) return;
      running = true;
      bool ok = servoGoto(upAngle);
      if (ok) { setStage("SERVO TEST UP"); ok = waitAbortable(SERVO_TRAVEL_MS * 2); }
      if (ok) { ok = servoGoto(downAngle); setStage("SERVO TEST DOWN"); }
      if (ok) ok = waitAbortable(SERVO_TRAVEL_MS * 2);
      if (ok) { ok = servoGoto(upAngle); setStage("SERVO TEST UP"); }
      if (ok) ok = waitAbortable(SERVO_TRAVEL_MS * 2);
      running = false;
      setStage(ok ? "SERVO TEST DONE" : "STOPPED - RESET");
      Serial.println(ok ? F("[test] Done. Expected: raised -> lowered -> raised.") : F("[test] Stopped."));
      break;
    }
    case 'P':
      setPump(!pumpOn);
      setStage(pumpOn ? "PUMP TEST ON" : "PUMP TEST OFF");
      Serial.printf("[pump] %s%s\n", pumpOn ? "ON" : "OFF",
                    pumpOn ? " (GPIO21 HIGH -> S8050 on -> IN low)" : "");
      break;
    case 'E':
      teachEmpty();
      break;
    case 'C':
      teachChip();
      break;
    case 'V':
      dirInverted = !dirInverted;
      prefs.putBool("dirInv", dirInverted);
      Serial.printf("[motor] toward-CHIP rotation direction is now %s. Reset and manually reposition at 0 deg before testing.\n",
                    dirInverted ? "REVERSED" : "normal");
      break;
    case 'G':
      if (!servoCalibrated()) {
        Serial.println(F("[not ready] Calibrate servo first: +/- jog, U=raised, D=lowered."));
      } else {
        runOneCycle(false);
      }
      break;
    case 'A':
      if (autoStartPending) {
        autoStartPending = false;
        autoReadyAt = 0;
        autoEnabled = false;
        autoArmed = true;
        setStage("STANDBY");
        Serial.println(F("[auto] Boot auto-start CANCELLED by A."));
      } else if (autoEnabled) {
        autoEnabled = false;
        autoArmed = true;
        setStage("STANDBY");
        Serial.println(F("[auto] OFF. Send A again to re-arm, or reset for power-on auto-start."));
      } else {
        if (!servoCalibrated() || !irCalibrated()) {
          Serial.println(F("[not ready] Auto needs servo U/D calibration and IR E/C calibration."));
        } else if (pumpOn) {
          Serial.println(F("[auto] Turn pump OFF with P first."));
        } else {
          autoEnabled = true;
          autoArmed = true;
          autoStartPending = false;
          abortFlag = false;
          setStage("WAIT CHIP");
          Serial.println(F("[auto] ARMED. A cycle starts when IR detects a chip; after a cycle, remove the chip to re-arm."));
        }
      }
      break;
    default:
      Serial.println(F("[serial] Unknown command. Send ? for help."));
      break;
  }
}

// -----------------------------------------------------------------------------
// NVS calibration
// -----------------------------------------------------------------------------
void loadCalibration() {
  prefs.begin(NVS_NAMESPACE, false);
  upValid = prefs.getBool("upOK", false);
  downValid = prefs.getBool("dnOK", false);
  upAngle = (uint8_t)prefs.getUShort("upDeg", 90);
  downAngle = (uint8_t)prefs.getUShort("dnDeg", 90);
  emptyValid = prefs.getBool("emptyOK", false);
  chipValid = prefs.getBool("chipOK", false);
  irEmptyRaw = prefs.getUShort("irEmpty", 0);
  irChipRaw = prefs.getUShort("irChip", 0);
  dirInverted = prefs.getBool("dirInv", false);
  if (upAngle > 180) upAngle = 180;
  if (downAngle > 180) downAngle = 180;
  if (irEmptyRaw > 4095) emptyValid = false;
  if (irChipRaw > 4095) chipValid = false;
}

// -----------------------------------------------------------------------------
// Power-on automatic detection
// -----------------------------------------------------------------------------
void beginBootAutoStart() {
  autoStartPending = false;
  autoEnabled = false;
  autoReadyAt = 0;
  if (!AUTO_START_ON_BOOT) {
    setStage(servoCalibrated() && irCalibrated() ? "STANDBY" : "CAL REQUIRED");
    return;
  }
  if (!servoCalibrated() || !irCalibrated()) {
    setStage("CAL REQUIRED");
    Serial.println(F("[auto] Power-on auto-start NOT armed: saved servo and/or IR calibration is missing."));
    Serial.println(F("       Complete U/D and E/C calibration, then send A for this session (or reset after calibrating)."));
    return;
  }

  // Start from the known-safe raised position. This is a PWM command only;
  // the servo still needs its own external 5 V supply to move.
  if (!writeServoAngle(upAngle)) {
    setStage("SERVO FAULT");
    Serial.println(F("[auto] Power-on auto-start NOT armed: could not attach servo PWM on GPIO18."));
    return;
  }
  autoStartPending = true;
  autoArmed = true;
  setStage("WAIT 5V SENSOR");
  Serial.printf("[auto] Power-on auto-start requested: servo commanded to raised UP=%u deg.\n", upAngle);
  Serial.println(F("       Waiting for a plausible IR reading before arming; all supplies must be present."));
}

void serviceAutoStart() {
  if (!autoStartPending || running) return;
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    autoStartPending = false;
    autoEnabled = false;
    autoReadyAt = 0;
    setStage("AUTO START CANCEL");
    Serial.println(F("[auto] Boot auto-start CANCELLED by BOOT button. Release it; send A or reset to auto-start again."));
    return;
  }
  lastIrRaw = readIrAverage();
  if (!irReadingPlausible(lastIrRaw)) {
    if (autoReadyAt != 0) {
      Serial.printf("[auto] Boot arming paused: IR raw=%u is outside the plausible calibrated range. Check external 5 V, sensor and common GND.\n", lastIrRaw);
    }
    autoReadyAt = 0;
    setStage("CHECK IR 5V/GND");
    return;
  }

  const uint32_t now = millis();
  if (autoReadyAt == 0) {
    autoReadyAt = now + AUTO_ARM_DELAY_MS;
    Serial.printf("[auto] Boot: plausible IR=%u, TH=%u. Arming in %lu ms if supplies remain present.\n",
                  lastIrRaw, irThreshold(), (unsigned long)AUTO_ARM_DELAY_MS);
    Serial.println(F("       Make sure external 5 V, pump power and TB6600 12 V are ON before a chip is placed."));
  }

  const int32_t remaining = (int32_t)(autoReadyAt - now);
  if (remaining > 0) {
    char pending[24];
    snprintf(pending, sizeof(pending), "ARM IN %u S", (unsigned)((remaining + 999) / 1000));
    setStage(pending);
    return;
  }

  autoStartPending = false;
  autoEnabled = true;
  autoArmed = true;
  abortFlag = false;
  setStage("WAIT CHIP");
  Serial.printf("[auto] POWER-ON AUTO ARMED. IR=%u TH=%u; place a chip to start.\n", lastIrRaw, irThreshold());
}

// -----------------------------------------------------------------------------
// Arduino entry points
// -----------------------------------------------------------------------------
void setup() {
  // Safe states first. The external 10k base-to-GND pulldown also keeps the
  // relay off while the MCU pins are high impedance during reset.
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);
  pinMode(STEP_PIN, OUTPUT);
  digitalWrite(STEP_PIN, LOW);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

  Serial.begin(115200);
  delay(300);
  loadCalibration();

  bool chipHigh = DIR_TO_CHIP_HIGH;
  if (dirInverted) chipHigh = !chipHigh;
  digitalWrite(DIR_PIN, chipHigh ? HIGH : LOW);

  analogReadResolution(12);
  analogSetPinAttenuation(IR_PIN, ADC_11db);

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  Wire.setClock(400000);
  const bool displayOk = oled.begin(OLED_HEIGHT, OLED_ADDRESS, Wire);
  lastIrRaw = readIrAverage();

  Serial.println(F("\nTB6600 CHIP TRANSFER firmware ready. Outputs start safe."));
  Serial.printf("[oled] SSD1306 at 0x%02X: %s\n", OLED_ADDRESS, displayOk ? "OK" : "not found (logic still works)");
  Serial.printf("[ir] raw=%u, calibrated=%s\n", lastIrRaw, irCalibrated() ? "yes" : "no");
  Serial.printf("[servo] calibrated=%s, U=%u D=%u\n", servoCalibrated() ? "yes" : "no", upAngle, downAngle);
  beginBootAutoStart();
  printHelp();
  printStatus();
}

void loop() {
  while (Serial.available()) {
    handleCommand((char)Serial.read());
  }

  serviceAutoStart();

  if (!autoStartPending && autoEnabled && !running) {
    if (!servoCalibrated() || !irCalibrated() || pumpOn) {
      autoEnabled = false;
      Serial.println(F("[auto] Disarmed because calibration/pump state changed."));
    } else {
      lastIrRaw = readIrAverage();
      if (!irReadingPlausible(lastIrRaw)) {
        setStage("SENSOR FAULT");
      } else {
        const bool chipHere = irPresent(lastIrRaw);
        if (autoArmed && chipHere) {
          const char *comparison = (irChipRaw < irEmptyRaw) ? "<" : ">";
          Serial.printf("[auto] Chip detected: IR=%u %s TH=%u (%s threshold = present)\n",
                        lastIrRaw, comparison, irThreshold(),
                        (irChipRaw < irEmptyRaw) ? "below" : "above");
          if (runOneCycle(true)) {
            autoArmed = false;  // wait for the placed chip to be removed before another run
          }
        } else if (!autoArmed && !chipHere) {
          autoArmed = true;
          setStage("WAIT CHIP");
          Serial.println(F("[auto] Sensor clear again; armed for next chip."));
        } else if (autoArmed) {
          setStage("WAIT CHIP");
        } else {
          setStage("WAIT REMOVE");
        }
      }
    }
  }

  static uint32_t lastRefreshMs = 0;
  const uint32_t now = millis();
  if (!running && (uint32_t)(now - lastRefreshMs) >= 500) {
    lastRefreshMs = now;
    lastIrRaw = readIrAverage();
    refreshDisplay();
  }
  delay(15);
}
