/*
 * serial_cmd.cpp - 串口命令解析实现
 */

#include "serial_cmd.h"

SerialCmd::SerialCmd(Axis& x, Axis& y, Axis& z, Axis& theta,
                     Cutting& cutting, Peripherals& periph)
    : _x(x), _y(y), _z(z), _theta(theta),
      _cutting(cutting), _periph(periph),
      _lineIdx(0)
{
    memset(_line, 0, sizeof(_line));
}

void SerialCmd::init() {
    Serial.begin(115200);
    while (!Serial && millis() < 2000) {
        // 等待串口连接（最多 2s）
    }
    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  Wafer Scriber v1.0"));
    Serial.println(F("========================================"));
    Serial.println(F("输入 H 回零，S? 看状态，? 看帮助"));
    Serial.println();
    _lineIdx = 0;
}

void SerialCmd::poll() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            // 行结束
            _line[_lineIdx] = '\0';
            processLine();
            _lineIdx = 0;
            memset(_line, 0, sizeof(_line));
        } else if (_lineIdx < sizeof(_line) - 1) {
            _line[_lineIdx++] = c;
        }
    }
}

// ================================================================
// 处理一行命令
// ================================================================

void SerialCmd::processLine() {
    // 去掉前导空格
    char* cmd = _line;
    while (*cmd == ' ' || *cmd == '\t') cmd++;
    
    if (*cmd == '\0') return;  // 空行
    
    // 转大写方便比较
    for (char* p = cmd; *p; p++) *p = toupper(*p);
    
    Serial.print(F("> "));
    Serial.println(cmd);
    
    // === 急停（最高优先级）===
    if (cmd[0] == 'Q' || strcmp(cmd, "ESTOP") == 0) {
        cmdEStop();
        return;
    }
    
    // === 帮助 ===
    if (cmd[0] == '?' || strcmp(cmd, "HELP") == 0) {
        cmdHelp();
        return;
    }
    
    // === 状态查询 ===
    if (cmd[0] == 'S' && cmd[1] == '?') {
        cmdStatus();
        return;
    }
    
    // === 回零 ===
    if (cmd[0] == 'H') {
        cmdHome();
        return;
    }
    
    // === G0 / G1 移动 ===
    if (cmd[0] == 'G' && (cmd[1] == '0' || cmd[1] == '1')) {
        cmdG0(cmd[1] == '0');
        return;
    }
    
    // === 主轴 ===
    if (cmd[0] == 'M' && cmd[1] == '3') { cmdSpindle(true); return; }
    if (cmd[0] == 'M' && cmd[1] == '5') { cmdSpindle(false); return; }
    
    // === 水泵 ===
    if (cmd[0] == 'M' && cmd[1] == '8') { cmdPump(true); return; }
    if (cmd[0] == 'M' && cmd[1] == '9') { cmdPump(false); return; }
    
    // === 点动 ===
    if (strncmp(cmd, "JOG ", 4) == 0) {
        cmdJog();
        return;
    }
    
    // === 切割 ===
    if (strcmp(cmd, "CUT") == 0) {
        Serial.println(F("开始自动切割..."));
        // 在非阻塞模式下会更好，这里简化
        if (_cutting.runGrid()) {
            Serial.println(F("切割完成 ✓"));
        } else {
            Serial.println(F("切割中断"));
        }
        return;
    }
    
    // === 未知命令 ===
    Serial.print(F("未知命令: "));
    Serial.println(cmd);
}

// ================================================================
// 命令实现
// ================================================================

float SerialCmd::parseAxisParam(char axisLetter, float defaultValue) {
    // 命令中找 "X" 后跟数字
    char* p = _line;
    while (*p) {
        if (*p == axisLetter || *p == tolower(axisLetter)) {
            p++;
            return atof(p);
        }
        p++;
    }
    return defaultValue;
}

void SerialCmd::cmdG0(bool fast) {
    float x = parseAxisParam('X', NAN);
    float y = parseAxisParam('Y', NAN);
    float z = parseAxisParam('Z', NAN);
    float a = parseAxisParam('A', NAN);
    
    unsigned long delayUs = fast ? CUT_FEED_DELAY_US_FAST : CUT_FEED_DELAY_US;
    
    // Z 先抬高（安全优先）
    if (!isnan(z) || !isnan(x) || !isnan(y)) {
        if (!isnan(_z.getCurrentMM()) && _z.getCurrentMM() < Z_TOP_MM) {
            Serial.println(F("  → Z 先抬高"));
            _z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST);
        }
    }
    
    // θ 转动
    if (!isnan(a)) {
        Serial.print(F("  θ → ")); Serial.println(a);
        _theta.moveToAngle(a, delayUs);
    }
    
    // X / Y 移动
    if (!isnan(x)) {
        Serial.print(F("  X → ")); Serial.println(x);
        _x.moveToMM(x, delayUs);
    }
    if (!isnan(y)) {
        Serial.print(F("  Y → ")); Serial.println(y);
        _y.moveToMM(y, delayUs);
    }
    
    // Z 下降（最后做）
    if (!isnan(z)) {
        Serial.print(F("  Z → ")); Serial.println(z);
        _z.moveToMM(z, delayUs);
    }
    
    Serial.println(F("  完成"));
}

void SerialCmd::cmdHome() {
    Serial.println(F("开始回零..."));
    
    // 关闭所有外设
    _periph.allOff();
    
    // Z 先向上（防撞刀）
    Serial.println(F("  Z → 上限位"));
    if (!_z.home(true, HOMING_DELAY_US_Z, Z_HOME_MAX_STEPS)) {
        Serial.println(F("  [!] Z 回零失败"));
        return;
    }
    
    // θ 回 0°
    Serial.println(F("  θ → 0°"));
    if (!_theta.home(true, HOMING_DELAY_US_THETA, THETA_HOME_MAX_STEPS)) {
        Serial.println(F("  [!] θ 回零失败"));
    }
    
    // X 回零
    Serial.println(F("  X → 左端"));
    if (!_x.home(false, HOMING_DELAY_US_X, X_HOME_MAX_STEPS)) {
        Serial.println(F("  [!] X 回零失败"));
    }
    
    // Y 回零
    Serial.println(F("  Y → 前端"));
    if (!_y.home(false, HOMING_DELAY_US_Y, Y_HOME_MAX_STEPS)) {
        Serial.println(F("  [!] Y 回零失败"));
    }
    
    Serial.println(F("回零完成 ✓"));
}

void SerialCmd::cmdSpindle(bool on) {
    if (on) _periph.spindleEnable();
    else _periph.spindleDisable();
}

void SerialCmd::cmdPump(bool on) {
    if (on) _periph.pumpOn();
    else _periph.pumpOff();
}

void SerialCmd::cmdStatus() {
    Serial.println(F("--- 状态 ---"));
    Serial.print(F("位置(mm): X=")); Serial.print(_x.getCurrentMM(), 2);
    Serial.print(F(" Y=")); Serial.print(_y.getCurrentMM(), 2);
    Serial.print(F(" Z=")); Serial.println(_z.getCurrentMM(), 3);
    Serial.print(F("θ=")); Serial.print(_theta.getCurrentAngle(), 1); Serial.println(F("°"));
    
    Serial.print(F("限位: X=")); Serial.print(_x.isLimitPressed());
    Serial.print(F(" Y=")); Serial.print(_y.isLimitPressed());
    Serial.print(F(" Z=")); Serial.print(_z.isLimitPressed());
    Serial.print(F(" θ=")); Serial.println(_theta.isLimitPressed());
    
    Serial.print(F("外设: 泵=")); Serial.print(_periph.isPumpOn());
    Serial.print(F(" 主轴=")); Serial.println(_periph.isPumpOn() ? "?" : "off");  // TODO: 主轴状态
    
    Serial.print(F("急停: ")); Serial.println(Axis::g_estopFlag ? "ACTIVE!" : "正常");
    Serial.println(F("------------"));
}

void SerialCmd::cmdJog() {
    // 解析 "JOG X+" "JOG Y-" "JOG Z+ 5" 等
    char axis = _line[4];   // 'X', 'Y', 'Z', 'A'
    char sign = _line[5];   // '+' or '-'
    long steps = 100;
    
    // 可选步数
    char* p = _line + 6;
    while (*p == ' ') p++;
    if (*p) steps = atol(p);
    
    int dir = (sign == '+') ? 1 : -1;
    unsigned long delayUs = JOG_DELAY_US_FAST;
    
    Serial.print(F("  点动 ")); Serial.print(axis); Serial.print(sign);
    Serial.print(F(" x")); Serial.println(steps);
    
    Axis* target = nullptr;
    switch (axis) {
        case 'X': target = &_x; break;
        case 'Y': target = &_y; break;
        case 'Z': target = &_z; break;
        case 'A': target = &_theta; delayUs = HOMING_DELAY_US_THETA; break;
        default: Serial.println(F("  未知轴")); return;
    }
    
    target->moveSteps(dir * steps, delayUs);
    Serial.println(F("  完成"));
}

void SerialCmd::cmdEStop() {
    Serial.println(F("!!! 急停 !!!"));
    Axis::g_estopFlag = true;
    _periph.allOff();
    Stepper::setAllEnabled(false);
    Serial.println(F("所有外设已关闭，步进已禁用"));
    Serial.println(F("重启设备或发送 'RESET' 恢复"));
}

void SerialCmd::cmdHelp() {
    Serial.println(F("=== 命令帮助 ==="));
    Serial.println(F("  H          回零"));
    Serial.println(F("  G0 Xn Yn Zn An  快速移动 (mm / 度)"));
    Serial.println(F("  G1 Xn Yn Zn An  进给移动 (切割速度)"));
    Serial.println(F("  JOG X+/- [n]   手动点动 (100步/指定步)"));
    Serial.println(F("  M3           主轴使能"));
    Serial.println(F("  M5           主轴禁用"));
    Serial.println(F("  M8           开水泵"));
    Serial.println(F("  M9           关水泵"));
    Serial.println(F("  CUT          运行自动切割"));
    Serial.println(F("  S?           查询状态"));
    Serial.println(F("  Q            急停"));
    Serial.println(F("  ?            帮助"));
    Serial.println(F("=================="));
}
