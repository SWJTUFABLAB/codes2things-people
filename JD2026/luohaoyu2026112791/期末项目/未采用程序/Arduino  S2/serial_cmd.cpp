/*
 * serial_cmd.cpp - 串口命令解析实现（ESP32-S2 版）
 */

#include "serial_cmd.h"

SerialCmd::SerialCmd(Axis& x, Axis& y, Axis& z, Axis& theta,
                     Cutting& cutting, Peripherals& periph)
    : _x(x), _y(y), _z(z), _theta(theta),
      _cutting(cutting), _periph(periph), _lineIdx(0)
{
    memset(_line, 0, sizeof(_line));
}

void SerialCmd::init() {
    Serial.begin(USB_SERIAL_BAUD);
    // USB CDC 等待上位机连接，最多 3 秒
    unsigned long t0 = millis();
    while (!Serial && (millis() - t0) < 3000) delay(10);

    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  Wafer Scriber v2.0  (S2 Mini / ESP32-S2)"));
    Serial.println(F("  四轴步进 · B3040M 空转演示 · 原生USB"));
    Serial.println(F("========================================"));
    Serial.println(F("输入 H 回零，S? 看状态，? 看帮助"));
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

    // 复制一份用于大写匹配，同时保留原始用于数值解析
    char upper[96];
    strncpy(upper, cmd, sizeof(upper) - 1);
    upper[sizeof(upper) - 1] = '\0';
    for (char* p = upper; *p; p++) *p = toupper(*p);

    Serial.print(F("> "));
    Serial.println(cmd);

    if (upper[0] == 'Q' || strcmp(upper, "ESTOP") == 0) { cmdEStop(); return; }
    if (upper[0] == '?' || strcmp(upper, "HELP") == 0) { cmdHelp(); return; }
    if (upper[0] == 'S' && upper[1] == '?') { cmdStatus(); return; }
    if (upper[0] == 'H') { cmdHome(); return; }
    if (upper[0] == 'G' && (upper[1] == '0' || upper[1] == '1')) {
        cmdG(upper[1] == '0'); return;
    }
    if (upper[0] == 'M' && upper[1] == '3') { cmdSpindle(true);  return; }
    if (upper[0] == 'M' && upper[1] == '5') { cmdSpindle(false); return; }
    if (upper[0] == 'M' && upper[1] == '8') { cmdPump(true);  return; }
    if (upper[0] == 'M' && upper[1] == '9') { cmdPump(false); return; }
    if (strncmp(upper, "JOG ", 4) == 0) { cmdJog(); return; }

    if (strcmp(upper, "CUT") == 0) {
        if (!_x.isHomed() || !_y.isHomed() || !_z.isHomed() || !_theta.isHomed()) {
            Serial.println(F("尚未回零，请先输入 H"));
            return;
        }
        Serial.println(F("开始自动切割..."));
        if (_cutting.runGrid()) Serial.println(F("切割完成 ✓"));
        else Serial.println(F("切割中断"));
        return;
    }

    Serial.print(F("未知命令: "));
    Serial.println(cmd);
}

// 从原始命令行中解析 "X123.4" 这类参数；找不到返回 NAN
float SerialCmd::parseAxisParam(char axisLetter) {
    char target = toupper(axisLetter);
    for (char* p = _line; *p; p++) {
        if (toupper(*p) == target) {
            char* numStart = p + 1;
            // 跳过一个空格
            while (*numStart == ' ') numStart++;
            // 必须以数字、+、-、. 开头
            if (isdigit((unsigned char)*numStart) || *numStart == '-' ||
                *numStart == '+' || *numStart == '.') {
                return atof(numStart);
            }
        }
    }
    return NAN;
}

void SerialCmd::cmdG(bool fast) {
    // 安全保护：未回零前禁止自动移动
    if (!_x.isHomed() || !_y.isHomed() || !_z.isHomed() || !_theta.isHomed()) {
        Serial.println(F("  [!] 尚未回零，请先输入 H 执行回零"));
        return;
    }

    float x = parseAxisParam('X');
    float y = parseAxisParam('Y');
    float z = parseAxisParam('Z');
    float a = parseAxisParam('A');

    unsigned long delayUs = fast ? CUT_FEED_DELAY_US_FAST : CUT_FEED_DELAY_US;

    // 安全优先：平面移动前，若 Z 低于安全高度（Z 值大 = 更靠近工件），先抬 Z
    bool planarMove = !isnan(x) || !isnan(y);
    if (planarMove && _z.getCurrentMM() > Z_TOP_MM) {
        Serial.println(F("  → Z 先抬到安全高度"));
        if (!_z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST)) return;
    }

    if (!isnan(a)) {
        Serial.print(F("  θ → ")); Serial.println(a, 2);
        if (!_theta.moveToAngle(a, delayUs)) return;
    }
    if (!isnan(x)) {
        Serial.print(F("  X → ")); Serial.println(x, 2);
        if (!_x.moveToMM(x, delayUs)) return;
    }
    if (!isnan(y)) {
        Serial.print(F("  Y → ")); Serial.println(y, 2);
        if (!_y.moveToMM(y, delayUs)) return;
    }
    if (!isnan(z)) {
        Serial.print(F("  Z → ")); Serial.println(z, 3);
        if (!_z.moveToMM(z, delayUs)) return;
    }

    Serial.println(F("  完成"));
}

void SerialCmd::cmdHome() {
    Serial.println(F("开始回零..."));

    _periph.allOff();

    Serial.println(F("  Z → 上限位"));
    if (!_z.home(HOMING_DELAY_US_Z, Z_HOME_MAX_STEPS)) {
        Serial.println(F("  [!] Z 回零失败"));
        return;
    }

    Serial.println(F("  θ → 0°"));
    if (!_theta.home(HOMING_DELAY_US_THETA, THETA_HOME_MAX_STEPS)) {
        Serial.println(F("  [!] θ 回零失败"));
    }

    Serial.println(F("  X → 左端"));
    if (!_x.home(HOMING_DELAY_US_X, X_HOME_MAX_STEPS)) {
        Serial.println(F("  [!] X 回零失败"));
    }

    Serial.println(F("  Y → 前端"));
    if (!_y.home(HOMING_DELAY_US_Y, Y_HOME_MAX_STEPS)) {
        Serial.println(F("  [!] Y 回零失败"));
    }

    Serial.println(F("回零完成 ✓"));
}

void SerialCmd::cmdSpindle(bool on) {
    if (!on) { _periph.spindleDisable(); return; }

    // 支持 "M3 S<0-255>" 直接设定占空比；不带 S 则用默认低占空比起转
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

void SerialCmd::cmdStatus() {
    Serial.println(F("--- 状态 ---"));
    Serial.print(F("位置: X=")); Serial.print(_x.getCurrentMM(), 2);
    Serial.print(F(" Y=")); Serial.print(_y.getCurrentMM(), 2);
    Serial.print(F(" Z=")); Serial.println(_z.getCurrentMM(), 3);
    Serial.print(F("      θ=")); Serial.print(_theta.getCurrentAngle(), 1);
    Serial.println(F("°"));

    Serial.print(F("限位: X=")); Serial.print(_x.isLimitPressed());
    Serial.print(F(" Y=")); Serial.print(_y.isLimitPressed());
    Serial.print(F(" Z=")); Serial.print(_z.isLimitPressed());
    Serial.print(F(" θ=")); Serial.println(_theta.isLimitPressed());

    Serial.print(F("回零: "));
    Serial.print(_x.isHomed() ? "X" : "-");
    Serial.print(_y.isHomed() ? "Y" : "-");
    Serial.print(_z.isHomed() ? "Z" : "-");
    Serial.println(_theta.isHomed() ? "θ" : "-");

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
    // 合法格式如 "JOG X+ 100"、"JOG Y-"、"JOG Z+"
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
        case 'Z': _z.moveSteps(delta, JOG_DELAY_US_FAST); break;
        case 'A': _theta.moveSteps(delta, HOMING_DELAY_US_THETA); break;
        default: Serial.println(F("  未知轴")); return;
    }
    Serial.println(F("  完成"));
}

void SerialCmd::cmdEStop() {
    Serial.println(F("!!! 急停 !!!"));
    Axis::g_estopFlag = true;
    _periph.allOff();
    Stepper::setAllEnabled(false);
    Serial.println(F("所有外设已关闭，步进已禁用"));
    Serial.println(F("重启设备以恢复"));
}

void SerialCmd::cmdHelp() {
    Serial.println(F("=== 命令帮助 ==="));
    Serial.println(F("  H              回零"));
    Serial.println(F("  G0 Xn Yn Zn An 快速移动 (mm / 度)"));
    Serial.println(F("  G1 Xn Yn Zn An 进给移动 (切割速度)"));
    Serial.println(F("  JOG X+/- [n]   点动 (默认 100 步)"));
    Serial.println(F("  M3 [S<0-255>]  B3040M 起转 / 设定占空比"));
    Serial.println(F("  M5            B3040M 停转"));
    Serial.println(F("  M8 / M9        水泵 开 / 关"));
    Serial.println(F("  CUT            运行自动切割"));
    Serial.println(F("  S?             查询状态"));
    Serial.println(F("  Q              急停"));
    Serial.println(F("  ?              帮助"));
    Serial.println(F("=================="));
}
