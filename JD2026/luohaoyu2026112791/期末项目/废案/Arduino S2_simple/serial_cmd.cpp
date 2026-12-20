/*
 * serial_cmd.cpp - 串口命令解析实现（简化 XY 版）
 */

#include "serial_cmd.h"

// 归一化坐标（0~1）→ mm
static float unitToMM(float u) { return u * TRACK_UNIT_MM; }

static bool unitInRange(float u) {
    return u >= AXIS_POS_MIN_UNIT && u <= AXIS_POS_MAX_UNIT;
}

static void printUnitRangeError(char axis, float u) {
    Serial.print(F("  [!] "));
    Serial.print(axis);
    Serial.print(F("="));
    Serial.print(u, 3);
    Serial.print(F(" 超出坐标范围 ["));
    Serial.print(AXIS_POS_MIN_UNIT, 1);
    Serial.print(F(", "));
    Serial.print(AXIS_POS_MAX_UNIT, 1);
    Serial.println(F("]，已拒绝"));
}

SerialCmd::SerialCmd(Axis& x, Axis& y, Square& square, Peripherals& periph)
    : _x(x), _y(y), _square(square), _periph(periph), _lineIdx(0)
{
    memset(_line, 0, sizeof(_line));
}

void SerialCmd::init() {
    Serial.begin(USB_SERIAL_BAUD);
    unsigned long t0 = millis();
    while (!Serial && (millis() - t0) < 3000) delay(10);

    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  Wafer Scriber  XY-Simple  (LOLIN S2 Mini)"));
    Serial.println(F("  两轴步进 · 方框轨迹演示 · 原生USB"));
    Serial.print(F("  坐标单位 1 = "));
    Serial.print(TRACK_UNIT_MM, 1);
    Serial.println(F(" mm，范围 0~1，原点=右上交点"));
    Serial.println(F("========================================"));
    Serial.println(F("H 回零 | SQUARE 画方框 | S? 状态 | ? 帮助"));
    Serial.println();
    _lineIdx = 0;
}

void SerialCmd::poll() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            _line[_lineIdx] = '\0';
            processLine();
            _lineIdx = 0;
            memset(_line, 0, sizeof(_line));
        } else if (_lineIdx < (int)sizeof(_line) - 1) {
            _line[_lineIdx++] = c;
        }
    }
}

void SerialCmd::processLine() {
    char* cmd = _line;
    while (*cmd == ' ' || *cmd == '\t') cmd++;
    if (*cmd == '\0') return;

    char upper[96];
    strncpy(upper, cmd, sizeof(upper) - 1);
    upper[sizeof(upper) - 1] = '\0';
    for (char* p = upper; *p; p++) *p = toupper(*p);

    Serial.print(F("> "));
    Serial.println(cmd);

    if (upper[0] == 'Q' || strcmp(upper, "ESTOP") == 0) { cmdEStop(); return; }
    if (upper[0] == '?' || strcmp(upper, "HELP") == 0) { cmdHelp(); return; }
    if (upper[0] == 'S' && upper[1] == '?') { cmdStatus(); return; }
    if (strncmp(upper, "SQUARE", 6) == 0) { cmdSquare(); return; }
    if (upper[0] == 'H') { cmdHome(); return; }
    if (upper[0] == 'G' && (upper[1] == '0' || upper[1] == '1')) {
        cmdG(upper[1] == '0'); return;
    }
    if (upper[0] == 'M' && upper[1] == '3') { cmdSpindle(true);  return; }
    if (upper[0] == 'M' && upper[1] == '5') { cmdSpindle(false); return; }
    if (upper[0] == 'M' && upper[1] == '8') { cmdPump(true);  return; }
    if (upper[0] == 'M' && upper[1] == '9') { cmdPump(false); return; }
    if (strncmp(upper, "JOG ", 4) == 0) { cmdJog(); return; }

    Serial.print(F("未知命令: "));
    Serial.println(cmd);
}

// 从原始命令行解析 "X123.4" 这类参数；找不到返回 NAN
float SerialCmd::parseAxisParam(char axisLetter) {
    char target = toupper(axisLetter);
    for (char* p = _line; *p; p++) {
        if (toupper(*p) == target) {
            char* numStart = p + 1;
            while (*numStart == ' ') numStart++;
            if (isdigit((unsigned char)*numStart) || *numStart == '-' ||
                *numStart == '+' || *numStart == '.') {
                return atof(numStart);
            }
        }
    }
    return NAN;
}

void SerialCmd::cmdG(bool fast) {
    if (!_x.isHomed() || !_y.isHomed()) {
        Serial.println(F("  [!] 尚未回零，请先输入 H"));
        return;
    }

    // 命令参数为归一化坐标（0~1），内部换算成 mm
    float x = parseAxisParam('X');
    float y = parseAxisParam('Y');
    unsigned long delayUs = fast ? SQUARE_DELAY_US : HOMING_DELAY_US_X;

    if (!isnan(x)) {
        if (!unitInRange(x)) { printUnitRangeError('X', x); return; }
        Serial.print(F("  X → ")); Serial.print(x, 3);
        Serial.print(F(" (")); Serial.print(unitToMM(x), 1); Serial.println(F(" mm)"));
        if (!_x.moveToMM(unitToMM(x), delayUs)) return;
    }
    if (!isnan(y)) {
        if (!unitInRange(y)) { printUnitRangeError('Y', y); return; }
        Serial.print(F("  Y → ")); Serial.print(y, 3);
        Serial.print(F(" (")); Serial.print(unitToMM(y), 1); Serial.println(F(" mm)"));
        if (!_y.moveToMM(unitToMM(y), delayUs)) return;
    }
    Serial.println(F("  完成"));
}

void SerialCmd::cmdHome() {
    Serial.println(F("开始回零（先 X 后 Y）..."));
    _periph.allOff();

    Serial.println(F("  X → 原点"));
    if (!_x.home(HOMING_DELAY_US_X, X_HOME_MAX_STEPS)) {
        Serial.println(F("  [!] X 回零失败"));
        return;
    }

    Serial.println(F("  Y → 原点"));
    if (!_y.home(HOMING_DELAY_US_Y, Y_HOME_MAX_STEPS)) {
        Serial.println(F("  [!] Y 回零失败"));
        return;
    }

    Serial.println(F("回零完成"));

#if HOME_GOTO_START
    // 按《轨道坐标.md》回到图示起始位置 (0.1, 0)，便于直接按图下坐标
    Serial.print(F("走到起始位置 ("));
    Serial.print(START_X_UNIT, 3);
    Serial.print(F(", "));
    Serial.print(START_Y_UNIT, 3);
    Serial.println(F(")"));
    if (!_x.moveToMM(unitToMM(START_X_UNIT), HOMING_DELAY_US_X)) return;
    if (!_y.moveToMM(unitToMM(START_Y_UNIT), HOMING_DELAY_US_Y)) return;
#endif
}

void SerialCmd::cmdSpindle(bool on) {
    if (!on) { _periph.spindleDisable(); return; }

    float s = parseAxisParam('S');
    _periph.spindleEnable();
    if (!isnan(s)) {
        int d = constrain((int)s, 0, 255);
        _periph.spindleSetDuty((uint8_t)d);
        Serial.print(F("  占空比 → "));
        Serial.println(d);
    }
}

void SerialCmd::cmdPump(bool on) {
    if (on) _periph.pumpOn();
    else _periph.pumpOff();
}

void SerialCmd::cmdSquare() {
    // 解析 "SQUARE [n]" 的次数，默认 1
    int count = 1;
    char* p = _line + 6;
    while (*p == ' ') p++;
    if (isdigit((unsigned char)*p)) count = atoi(p);

    if (Axis::g_estopFlag) {
        Serial.println(F("  [!] 急停中，重启设备后再试"));
        return;
    }

    Serial.print(F("开始画方框 x"));
    Serial.println(count);
    if (_square.run(count)) Serial.println(F("方框完成"));
    else Serial.println(F("方框中断"));
}

void SerialCmd::cmdStatus() {
    Serial.println(F("--- 状态 ---"));
    Serial.print(F("位置: X=")); Serial.print(_x.getCurrentMM() / TRACK_UNIT_MM, 3);
    Serial.print(F(" (")); Serial.print(_x.getCurrentMM(), 1); Serial.print(F(" mm)"));
    Serial.print(F("  Y=")); Serial.print(_y.getCurrentMM() / TRACK_UNIT_MM, 3);
    Serial.print(F(" (")); Serial.print(_y.getCurrentMM(), 1); Serial.println(F(" mm)"));

    Serial.print(F("限位: X=")); Serial.print(_x.isLimitPressed());
    Serial.print(F(" Y=")); Serial.println(_y.isLimitPressed());

    Serial.print(F("回零: "));
    Serial.print(_x.isHomed() ? "X" : "-");
    Serial.println(_y.isHomed() ? "Y" : "-");

    Serial.print(F("外设: 泵=")); Serial.print(_periph.isPumpOn() ? "ON" : "off");
    Serial.print(F(" B3040M="));
    if (_periph.isSpindleOn()) {
        Serial.print((int)_periph.spindleDuty());
        Serial.println(F("/255"));
    } else {
        Serial.println(F("off"));
    }

    Serial.print(F("急停: "));
    Serial.println(Axis::g_estopFlag ? "ACTIVE!" : "正常");
    Serial.println(F("------------"));
}

void SerialCmd::cmdJog() {
    // "JOG X+ 100" / "JOG Y-" 等
    char axis = toupper(_line[4]);
    char sign = _line[5];
    long steps = 100;

    char* p = _line + 6;
    while (*p == ' ') p++;
    if (*p && (isdigit((unsigned char)*p) || *p == '-')) steps = atol(p);

    int dir = (sign == '+') ? 1 : -1;

    Serial.print(F("  点动 ")); Serial.print(axis);
    Serial.print(sign);
    Serial.print(F(" x")); Serial.println(steps);

    long delta = dir * labs(steps);
    switch (axis) {
        case 'X': _x.moveSteps(delta, JOG_DELAY_US_FAST); break;
        case 'Y': _y.moveSteps(delta, JOG_DELAY_US_FAST); break;
        default: Serial.println(F("  未知轴（本版仅 X/Y）")); return;
    }
    Serial.println(F("  完成"));
}

void SerialCmd::cmdEStop() {
    Serial.println(F("!!! 急停 !!!"));
    Axis::g_estopFlag = true;
    _periph.allOff();
    Stepper::setAllEnabled(false);
    Serial.println(F("外设已关闭，步进已禁用。重启设备以恢复"));
}

void SerialCmd::cmdHelp() {
    Serial.println(F("=== 命令帮助（XY 简化版）==="));
    Serial.println(F("  坐标：单位 1 = 196 mm，范围 0~1，原点=右上交点"));
    Serial.println(F("  H              回零（先 X 后 Y），随后走到起始 (0.1,0)"));
    Serial.println(F("  G0 Xn Yn       快速移动到归一化坐标，如 G0 X0.5 Y0.3"));
    Serial.println(F("  G1 Xn Yn       进给移动（单位同上）"));
    Serial.println(F("  JOG X+/- [n]   点动（单位=步，默认 100 步=0.102 单位）"));
    Serial.println(F("  SQUARE [n]     画 n 个 0.1x0.1 单位方框（默认 1）"));
    Serial.println(F("  M3 [S<0-255>]  B3040M 起转 / 占空比（可选）"));
    Serial.println(F("  M5            B3040M 停转"));
    Serial.println(F("  M8 / M9        水泵 开 / 关"));
    Serial.println(F("  S?             查询状态"));
    Serial.println(F("  Q              急停"));
    Serial.println(F("  ?              帮助"));
    Serial.println(F("=========================="));
}
