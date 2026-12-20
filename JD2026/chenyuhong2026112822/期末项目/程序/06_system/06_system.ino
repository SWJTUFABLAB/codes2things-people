#include <math.h>
#include "config.h"
#include "states.h"
#include "inputs.h"
#include "speed.h"
#include "motor.h"
#include "buzzer.h"
#include "ui.h"

// ============================================================
//  06_system · SpinCoat Mini 最终控制程序
//  S2 Mini + 1.8" ST7735（SCK9/MOSI10/CS12/DC11/RST EN）
//  5 键：上1 下2 左3 右17 OK18；电位器4
//  电机：PWM5 DIR6 FG7；蜂鸣器21；急停分压14
// ============================================================

DebouncedInput keyUp, keyDown, keyLeft, keyRight, keyOk;
#if HAS_ESTOP
DebouncedInput estopSense;
#endif

SpeedSensor speedSensor;
MotorController motor;
Buzzer buzzer;
Ui ui;

SystemState state = ST_IDLE;
bool autoMode = DEFAULT_AUTO_MODE;
bool estopActive = false;

uint16_t p1Rpm = DEFAULT_P1_RPM;
uint16_t p2Rpm = DEFAULT_P2_RPM;
uint8_t t1Sec = DEFAULT_T1_SEC;
uint8_t t2Sec = DEFAULT_T2_SEC;

uint16_t potRaw = 0;
uint16_t manualTarget = 0;
float currentTarget = 0.0f;

uint32_t stateStartMs = 0;
uint32_t lastCtrlMs = 0;
uint32_t lastUiMs = 0;
uint32_t lastLogMs = 0;
uint32_t lastPotMs = 0;

uint8_t page = 0;
uint8_t selectedField = 0;

static bool canEdit() {
  return (state == ST_IDLE || state == ST_DONE);
}

static uint16_t clampRpm(int v) {
  if (v < 0) return 0;
  if (v > RPM_SETTING_MAX) return RPM_SETTING_MAX;
  return (uint16_t)v;
}

static uint8_t clampTime(int v) {
  if (v < 1) return 1;
  if (v > TIME_SETTING_MAX) return TIME_SETTING_MAX;
  return (uint8_t)v;
}

static void printHelp() {
  Serial.println();
  Serial.println("=== SpinCoat Mini 06_system / S2 Mini ===");
  Serial.println("5 键：上1 下2 左3 右17 OK18；电位器4");
  Serial.println("运行页：OK=启动/停止；左/右=翻页");
  Serial.println("设置页：上/下=选项；左/右=调值；OK=返回");
  Serial.println("模式：MANUAL=电位器直接调速；AUTO=500x5s -> 1200x15s");
  Serial.println("串口命令：s启动 x停止 m切模式 l状态 h帮助");
  Serial.println("10 Hz 日志：LOG,ms,state,mode,target,rpm,fg,duty,pot,estop");
  Serial.println();
}

static void enterIdle(uint32_t now) {
  state = ST_IDLE;
  stateStartMs = now;
  currentTarget = 0.0f;
  motor.stop();
  buzzer.stop();
}

static void enterEstop(uint32_t now) {
  if (state == ST_ESTOP) return;
  state = ST_ESTOP;
  stateStartMs = now;
  currentTarget = 0.0f;
  motor.stop();
  buzzer.play(6, 80, 80, false);
  page = 0;
  ui.setPage(0);
  Serial.println("EVT E-STOP");
}

static void requestStart(uint32_t now) {
  if (HAS_ESTOP && estopActive) return;

  if (state == ST_ESTOP) {
    // 急停已经松开，按 START 才清掉 ESTOP 并启动
    state = ST_IDLE;
  }
  if (state == ST_DONE) {
    enterIdle(now);
  }
  if (state != ST_IDLE) return;

  if (autoMode) {
    state = ST_SPIN1;
    stateStartMs = now;
    currentTarget = (float)p1Rpm;
    motor.setTarget((float)p1Rpm);
    buzzer.play(1, 80, 0, false);
    Serial.println("EVT START AUTO SPIN1");
  } else {
    state = ST_MANUAL;
    stateStartMs = now;
    currentTarget = (float)manualTarget;
    motor.setTarget((float)manualTarget);
    buzzer.play(1, 80, 0, false);
    Serial.println("EVT START MANUAL");
  }
}

static void requestStop(uint32_t now) {
  if (state == ST_ESTOP) {
    if (estopActive) return;      // 急停还按着：不许复位
    enterIdle(now);
    Serial.println("EVT RESET");
    return;
  }
  if (state == ST_IDLE) {
    buzzer.stop();
    return;
  }
  enterIdle(now);
  Serial.println("EVT STOP");
}

static void toggleOk(uint32_t now) {
  if (HAS_ESTOP && estopActive) {
    if (state != ST_ESTOP) enterEstop(now);
    return;                       // 急停按着，OK 无效
  }
  if (state == ST_ESTOP) {
    requestStart(now);            // 松开后按 OK 才启动
    return;
  }
  if (state == ST_IDLE) {
    requestStart(now);
    return;
  }
  if (state == ST_DONE) {
    enterIdle(now);
    requestStart(now);
    return;
  }
  // MANUAL / SPIN1 / SPIN2：OK = 停止
  enterIdle(now);
  Serial.println("EVT STOP");
}

static void updatePot(uint32_t now) {
  if ((uint32_t)(now - lastPotMs) < 100) return;
  lastPotMs = now;

  potRaw = (uint16_t)analogRead(PIN_POT);
  long v = map((long)potRaw, 0L, 4095L, 0L, (long)POT_MAX_RPM);
  if (v < 0) v = 0;
  if (v > POT_MAX_RPM) v = POT_MAX_RPM;
  manualTarget = (uint16_t)v;
  if (potRaw < POT_DEADBAND_ADC) manualTarget = 0;
}

static void adjustSelectedField(int dir) {
  if (!canEdit()) return;
  switch (selectedField) {
    case 0: p1Rpm = clampRpm((int)p1Rpm + dir * RPM_SETTING_STEP); break;
    case 1: p2Rpm = clampRpm((int)p2Rpm + dir * RPM_SETTING_STEP); break;
    case 2: t1Sec = clampTime((int)t1Sec + dir); break;
    case 3: t2Sec = clampTime((int)t2Sec + dir); break;
    case 4: autoMode = !autoMode; break;
  }
}

static void handleKeyEvents(uint32_t now, bool up, bool down, bool left,
                            bool right, bool ok) {
  if (page == 1) {
    if (up) {
      selectedField = (uint8_t)((selectedField + 4) % 5);
      return;
    }
    if (down) {
      selectedField = (uint8_t)((selectedField + 1) % 5);
      return;
    }
    if (left) {
      adjustSelectedField(-1);
      return;
    }
    if (right) {
      adjustSelectedField(+1);
      return;
    }
    if (ok) {
      page = 0;
      ui.setPage(0);
    }
    return;
  }

  // page 0
  if (left || right) {
    page = 1;
    ui.setPage(1);
    return;
  }
  if (ok) {
    toggleOk(now);
  }
}

static void printStatus(uint32_t now) {
  Serial.printf(
      "STATUS t=%lu state=%s mode=%s target=%.0f rpm=%.1f fg=%.1f duty=%u "
      "pot=%u estop=%d auto=%d p1=%u p2=%u t1=%u t2=%u\n",
      (unsigned long)now, stateName(state), autoMode ? "AUTO" : "MANUAL",
      currentTarget, speedSensor.rpm(), speedSensor.fgRpm(), motor.duty(),
      potRaw, estopActive ? 1 : 0, autoMode ? 1 : 0,
      p1Rpm, p2Rpm, t1Sec, t2Sec);
}

static void handleSerial(uint32_t now) {
  while (Serial.available() > 0) {
    int c = Serial.read();
    if (c == '\r' || c == '\n' || c == ' ' || c == '\t') continue;

    switch (c) {
      case 's':
      case 'S':
        requestStart(now);
        break;
      case 'x':
      case 'X':
      case 'r':
      case 'R':
        requestStop(now);
        break;
      case 'm':
      case 'M':
        if (canEdit()) {
          autoMode = !autoMode;
          Serial.printf("EVT MODE %s\n", autoMode ? "AUTO" : "MANUAL");
        } else {
          Serial.println("EVT MODE BLOCKED: stop first");
        }
        break;
      case 'l':
      case 'L':
        printStatus(now);
        break;
      case 'h':
      case 'H':
      case '?':
        printHelp();
        break;
      default:
        Serial.printf("EVT UNKNOWN '%c'\n", (char)c);
        break;
    }
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1500);

  pinMode(PIN_POT, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_POT, ADC_11db);

  keyUp.begin(PIN_KEY_UP, true, INPUT_DEBOUNCE_MS, true);
  keyDown.begin(PIN_KEY_DOWN, true, INPUT_DEBOUNCE_MS, true);
  keyLeft.begin(PIN_KEY_LEFT, true, INPUT_DEBOUNCE_MS, true);
  keyRight.begin(PIN_KEY_RIGHT, true, INPUT_DEBOUNCE_MS, true);
  keyOk.begin(PIN_KEY_OK, true, INPUT_DEBOUNCE_MS, true);

#if HAS_ESTOP
  // 分压输出：不要在 GPIO14 开内部上拉
  estopSense.begin(PIN_ESTOP, true, ESTOP_DEBOUNCE_MS, false);
#endif

  motor.begin();
  speedSensor.begin();
  buzzer.begin();
  ui.begin();
  ui.setPage(0);

  delay(600);

  Serial.println();
  Serial.println("========================================");
  Serial.println("  SpinCoat Mini  06_system  S2 Mini");
  Serial.println("  TFT 1.8 ST7735 | 5 keys | pot | FG");
  Serial.println("========================================");
  Serial.printf("CFG: TFT_TAB=%d TFT_ROT=%d HAS_ESTOP=%d FG_PPR=%d\n",
                TFT_TAB, TFT_ROTATION, HAS_ESTOP, FG_PPR);
  Serial.printf("PID: RPM_AT_FULL=%.0f KP=%.3f KI=%.3f PWM_MIN=%d KICK=%d/%dms\n",
                MOTOR_RPM_AT_FULL, MOTOR_PID_KP, MOTOR_PID_KI, MOTOR_PWM_MIN,
                MOTOR_KICK_DUTY, MOTOR_KICK_MS);
  printHelp();

  state = ST_IDLE;
  stateStartMs = millis();
  autoMode = DEFAULT_AUTO_MODE;
  manualTarget = 0;
  currentTarget = 0.0f;

  // 上电时急停已经按下：直接显示 E-STOP
#if HAS_ESTOP
  estopSense.update(millis());
  estopActive = estopSense.isActive();
  if (estopActive) {
    state = ST_ESTOP;
    stateStartMs = millis();
    buzzer.play(6, 80, 80, false);
  } else {
    buzzer.play(2, 80, 80, false);
  }
#else
  buzzer.play(2, 80, 80, false);
#endif

  lastCtrlMs = millis();
  lastUiMs = millis();
  lastLogMs = millis();
  lastPotMs = millis();
}

void loop() {
  uint32_t now = millis();

  bool up = keyUp.update(now);
  bool down = keyDown.update(now);
  bool left = keyLeft.update(now);
  bool right = keyRight.update(now);
  bool ok = keyOk.update(now);

  updatePot(now);
  speedSensor.update(now);

#if HAS_ESTOP
  estopSense.update(now);
  estopActive = estopSense.isActive();
#else
  estopActive = false;
#endif

  // 急停最高优先级
  if (estopActive && state != ST_ESTOP) {
    enterEstop(now);
  }

  handleKeyEvents(now, up, down, left, right, ok);
  handleSerial(now);

  // 状态机
  switch (state) {
    case ST_IDLE:
      break;

    case ST_MANUAL:
      currentTarget = (float)manualTarget;
      motor.setTarget((float)manualTarget);
      break;

    case ST_SPIN1:
      if ((uint32_t)(now - stateStartMs) >= (uint32_t)t1Sec * 1000UL) {
        state = ST_SPIN2;
        stateStartMs = now;
        currentTarget = (float)p2Rpm;
        motor.setTarget((float)p2Rpm);
        buzzer.play(2, 70, 70, false);
        Serial.println("EVT SPIN2");
      }
      break;

    case ST_SPIN2:
      if ((uint32_t)(now - stateStartMs) >= (uint32_t)t2Sec * 1000UL) {
        state = ST_DONE;
        stateStartMs = now;
        currentTarget = 0.0f;
        motor.setTarget(0.0f);
        buzzer.play(3, 90, 90, false);
        Serial.println("EVT DONE");
      }
      break;

    case ST_DONE:
      break;

    case ST_ESTOP:
      break;
  }

  // 电机控制
  if (state == ST_ESTOP) {
    motor.stop();
  } else {
    if ((uint32_t)(now - lastCtrlMs) >= CTRL_PERIOD_MS) {
      lastCtrlMs = now;
      motor.loop(now, speedSensor.rpm());
    }
  }

  buzzer.update(now);

  // 屏幕
  if ((uint32_t)(now - lastUiMs) >= UI_PERIOD_MS) {
    lastUiMs = now;
    UiModel m;
    m.state = state;
    m.autoMode = autoMode;
    m.estopActive = estopActive;
    m.actualRpm = (uint16_t)(speedSensor.rpm() + 0.5f);
    m.targetRpm = (uint16_t)(currentTarget + 0.5f);
    m.p1Rpm = p1Rpm;
    m.p2Rpm = p2Rpm;
    m.t1Sec = t1Sec;
    m.t2Sec = t2Sec;
    m.selectedField = selectedField;
    m.stateElapsedMs = (uint32_t)(now - stateStartMs);
    m.potRaw = potRaw;
    ui.update(m);
  }

  // 串口 10 Hz
  if ((uint32_t)(now - lastLogMs) >= LOG_PERIOD_MS) {
    lastLogMs = now;
    Serial.printf("LOG,%lu,%s,%s,%u,%.1f,%.1f,%u,%u,%d\n",
                  (unsigned long)now, stateName(state),
                  autoMode ? "AUTO" : "MANUAL",
                  (unsigned)(currentTarget + 0.5f), speedSensor.rpm(),
                  speedSensor.fgRpm(), (unsigned)motor.duty(),
                  (unsigned)potRaw, estopActive ? 1 : 0);
  }
}
