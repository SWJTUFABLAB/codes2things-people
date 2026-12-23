/*
 * serial_cmd.c - 串口命令解析实现（简化 XY 版）
 */

#include "serial_cmd.h"
#include "square.h"
#include "console.h"

#include <ctype.h>
#include <string.h>
#include <stdlib.h>

static char s_line[96];

static void processLine(Axis_t *x, Axis_t *y);
static uint8_t parseAxisParam(char axisLetter, float *value);
static float userToMM(float value);

// 命令参数统一按“用户单位”解析，内部换算为 mm
static float userToMM(float value)
{
#if (USE_UNIT_COORD)
    return value * MACHINE_UNIT_MM;
#else
    return value;
#endif
}
static void cmdG(Axis_t *x, Axis_t *y, uint8_t fast);
static void cmdHome(Axis_t *x, Axis_t *y);
static void cmdSpindle(uint8_t on);
static void cmdPump(uint8_t on);
static void cmdStatus(Axis_t *x, Axis_t *y);
static void cmdJog(Axis_t *x, Axis_t *y);
static void cmdEStop(void);
static void cmdHelp(void);
static void cmdSquare(Axis_t *x, Axis_t *y);

void SerialCmd_Init(void)
{
    Console_Puts("\r\n");
    Console_Puts("========================================\r\n");
    Console_Puts("  Wafer Scriber  XY-Simple  (STM32F103C8T6)\r\n");
    Console_Puts("  两轴步进 · 方框轨迹演示 · UART + USB CDC\r\n");
    Console_Puts("========================================\r\n");
    Console_Puts("H 回零 | SQUARE 画方框 | S? 状态 | ? 帮助\r\n");
    Console_Puts("\r\n");
}

void SerialCmd_Poll(Axis_t *x, Axis_t *y)
{
    while (Console_GetLine(s_line, (uint16_t)sizeof(s_line))) {
        processLine(x, y);
    }
}

static void processLine(Axis_t *x, Axis_t *y)
{
    char *cmd = s_line;
    char upper[96];
    char *p;

    while (*cmd == ' ' || *cmd == '\t') {
        cmd++;
    }
    if (*cmd == '\0') {
        return;
    }

    strncpy(upper, cmd, sizeof(upper) - 1U);
    upper[sizeof(upper) - 1U] = '\0';
    for (p = upper; *p; p++) {
        *p = (char)toupper((unsigned char)*p);
    }

    Console_Printf("> %s\r\n", cmd);

    if (upper[0] == 'Q' || strcmp(upper, "ESTOP") == 0) {
        cmdEStop();
        return;
    }
    if (upper[0] == '?' || strcmp(upper, "HELP") == 0) {
        cmdHelp();
        return;
    }
    if (upper[0] == 'S' && upper[1] == '?') {
        cmdStatus(x, y);
        return;
    }
    if (strncmp(upper, "SQUARE", 6) == 0) {
        cmdSquare(x, y);
        return;
    }
    if (upper[0] == 'G' && (upper[1] == '0' || upper[1] == '1')) {
        cmdG(x, y, (upper[1] == '0') ? 1U : 0U);
        return;
    }
    if (upper[0] == 'H') {
        cmdHome(x, y);
        return;
    }
    if (upper[0] == 'M' && upper[1] == '3') {
        cmdSpindle(1U);
        return;
    }
    if (upper[0] == 'M' && upper[1] == '5') {
        cmdSpindle(0U);
        return;
    }
    if (upper[0] == 'M' && upper[1] == '8') {
        cmdPump(1U);
        return;
    }
    if (upper[0] == 'M' && upper[1] == '9') {
        cmdPump(0U);
        return;
    }
    if (strncmp(upper, "JOG ", 4) == 0) {
        cmdJog(x, y);
        return;
    }

    Console_Printf("未知命令: %s\r\n", cmd);
}

// 从原始命令行解析 "X123.4" 这类参数；找到返回 1
static uint8_t parseAxisParam(char axisLetter, float *value)
{
    char target = (char)toupper((unsigned char)axisLetter);
    char *p;

    for (p = s_line; *p; p++) {
        if ((char)toupper((unsigned char)*p) == target) {
            char *numStart = p + 1;
            while (*numStart == ' ') {
                numStart++;
            }
            if (isdigit((unsigned char)*numStart) || *numStart == '-' ||
                *numStart == '+' || *numStart == '.') {
                *value = (float)atof(numStart);
                return 1U;
            }
        }
    }
    return 0U;
}

static void cmdG(Axis_t *x, Axis_t *y, uint8_t fast)
{
    float fx = 0.0f;
    float fy = 0.0f;
    float xmm;
    float ymm;
    uint8_t hasX;
    uint8_t hasY;
    uint32_t delayUs;

    if (!Axis_IsHomed(x) || !Axis_IsHomed(y)) {
        Console_Puts("  [!] 尚未回零，请先输入 H\r\n");
        return;
    }

    hasX = parseAxisParam('X', &fx);
    hasY = parseAxisParam('Y', &fy);
    delayUs = fast ? SQUARE_DELAY_US : HOMING_DELAY_US_X;

    if (hasX) {
        xmm = userToMM(fx);
        if (xmm < 0.0f || xmm > X_MAX_TRAVEL_MM) {
            Console_Puts("  [!] X 超出范围 0 ~ ");
            Console_PrintCoordValue(X_MAX_TRAVEL_MM);
            Console_Puts("\r\n");
            return;
        }
        Console_PrintCoord("  X → ", xmm);
        Console_Puts("\r\n");
        if (!Axis_MoveToMM(x, xmm, delayUs)) {
            return;
        }
    }
    if (hasY) {
        ymm = userToMM(fy);
        if (ymm < 0.0f || ymm > Y_MAX_TRAVEL_MM) {
            Console_Puts("  [!] Y 超出范围 0 ~ ");
            Console_PrintCoordValue(Y_MAX_TRAVEL_MM);
            Console_Puts("\r\n");
            return;
        }
        Console_PrintCoord("  Y → ", ymm);
        Console_Puts("\r\n");
        if (!Axis_MoveToMM(y, ymm, delayUs)) {
            return;
        }
    }
    Console_Puts("  完成\r\n");
}

static void cmdHome(Axis_t *x, Axis_t *y)
{
    Console_Puts("开始回零（先 X 后 Y）...\r\n");
    Periph_AllOff();

    Console_Puts("  X → 原点\r\n");
    if (!Axis_Home(x, HOMING_DELAY_US_X, X_HOME_MAX_STEPS)) {
        Console_Puts("  [!] X 回零失败\r\n");
        return;
    }

    Console_Puts("  Y → 原点\r\n");
    if (!Axis_Home(y, HOMING_DELAY_US_Y, Y_HOME_MAX_STEPS)) {
        Console_Puts("  [!] Y 回零失败\r\n");
        return;
    }

    Console_Puts("回零完成\r\n");
}

static void cmdSpindle(uint8_t on)
{
    float s = 0.0f;
    int d;

    if (!on) {
        Periph_SpindleDisable();
        return;
    }

    Periph_SpindleEnable();
    if (parseAxisParam('S', &s)) {
        d = (int)s;
        if (d < 0) d = 0;
        if (d > 255) d = 255;
        Periph_SpindleSetDuty((uint8_t)d);
        Console_Printf("  占空比 → %d\r\n", d);
    }
}

static void cmdPump(uint8_t on)
{
    if (on) {
        Periph_PumpOn();
    } else {
        Periph_PumpOff();
    }
}

static void cmdSquare(Axis_t *x, Axis_t *y)
{
    int count = 1;
    char *p;

    // 解析 "SQUARE [n]" 的次数，默认 1
    p = s_line + 6;
    while (*p == ' ') {
        p++;
    }
    if (isdigit((unsigned char)*p)) {
        count = atoi(p);
    }

    if (g_estopFlag) {
        Console_Puts("  [!] 急停中，重启设备后再试\r\n");
        return;
    }

    Console_Printf("开始画方框 x%d\r\n", count);
    Console_PrintCoord("  边长 ", SQUARE_SIDE_MM);
    Console_Puts("\r\n");
    if (Square_Run(x, y, count)) {
        Console_Puts("方框完成\r\n");
    } else {
        Console_Puts("方框中断\r\n");
    }
}

static void cmdStatus(Axis_t *x, Axis_t *y)
{
    float xmm = Axis_GetCurrentMM(x);
    float ymm = Axis_GetCurrentMM(y);

    Console_Puts("--- 状态 ---\r\n");
    Console_PrintCoord("位置: X=", xmm);
    Console_PrintCoord("  Y=", ymm);
    Console_Puts("\r\n");
#if (USE_UNIT_COORD)
    Console_PrintMM("      X=", xmm);
    Console_PrintMM(" mm  Y=", ymm);
    Console_Puts(" mm\r\n");
#endif

    Console_Printf("限位: X=%u Y=%u\r\n",
                   (unsigned)Axis_IsLimitPressed(x),
                   (unsigned)Axis_IsLimitPressed(y));

    Console_Printf("回零: %s%s\r\n",
                   Axis_IsHomed(x) ? "X" : "-",
                   Axis_IsHomed(y) ? "Y" : "-");

    Console_Printf("外设: 泵=%s B3040M=", Periph_IsPumpOn() ? "ON" : "off");
    if (Periph_IsSpindleOn()) {
        Console_Printf("%u/255\r\n", (unsigned)Periph_SpindleDuty());
    } else {
        Console_Puts("off\r\n");
    }

    Console_Printf("急停: %s\r\n", g_estopFlag ? "ACTIVE!" : "正常");
    Console_Puts("------------\r\n");
}

static void cmdJog(Axis_t *x, Axis_t *y)
{
    char axis = (char)toupper((unsigned char)s_line[4]);
    char sign = s_line[5];
    long steps = JOG_STEPS_DEFAULT;
    char *p;
    int dir;
    long delta;

    p = s_line + 6;
    while (*p == ' ') {
        p++;
    }
    if (*p && (isdigit((unsigned char)*p) || *p == '-')) {
        steps = atol(p);
    }

    dir = (sign == '+') ? 1 : -1;

    Console_Printf("  点动 %c%c x%ld\r\n", axis, sign, steps);

    delta = (steps >= 0) ? (long)dir * steps : (long)dir * (-steps);
    switch (axis) {
        case 'X':
            (void)Axis_MoveSteps(x, delta, JOG_DELAY_US_FAST);
            break;
        case 'Y':
            (void)Axis_MoveSteps(y, delta, JOG_DELAY_US_FAST);
            break;
        default:
            Console_Puts("  未知轴（本版仅 X/Y）\r\n");
            return;
    }
    Console_Puts("  完成\r\n");
}

static void cmdEStop(void)
{
    Console_Puts("!!! 急停 !!!\r\n");
    g_estopFlag = 1U;
    Periph_AllOff();
    Stepper_EnableAll(0U);
    Console_Puts("外设已关闭，步进已禁用。重启设备以恢复\r\n");
}

static void cmdHelp(void)
{
    Console_Puts("=== 命令帮助（XY 简化版）===\r\n");
    Console_Puts("  H              回零（先 X 后 Y）\r\n");
#if (USE_UNIT_COORD)
    Console_Puts("  G0 Xu Yu       快速移动到（0~1 单位，1 单位=196mm）\r\n");
    Console_Puts("  G1 Xu Yu       进给移动到（同上，慢速）\r\n");
    Console_Puts("  SQUARE [n]     画 n 个 0.1x0.1 单位方框（默认 1）\r\n");
#else
    Console_Puts("  G0 Xn Yn       快速移动到 (mm)\r\n");
    Console_Puts("  G1 Xn Yn       进给移动到 (mm)\r\n");
    Console_Puts("  SQUARE [n]     画 n 个 19.6x19.6mm 方框（默认 1）\r\n");
#endif
    Console_Puts("  JOG X+/- [n]   点动（默认 100 步）\r\n");
    Console_Puts("  M3 [S<0-255>]  B3040M 起转 / 占空比（可选）\r\n");
    Console_Puts("  M5            B3040M 停转\r\n");
    Console_Puts("  M8 / M9        水泵 开 / 关\r\n");
    Console_Puts("  S?             查询状态\r\n");
    Console_Puts("  Q              急停\r\n");
    Console_Puts("  ?              帮助\r\n");
    Console_Puts("==========================\r\n");
}
