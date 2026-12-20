/*
 * serial_cmd.h - 串口命令解析（ESP32-S2 版，USB CDC）
 *
 * ESP32-S2 的 Serial 直接走原生 USB CDC，无需外部 USB-TTL。
 * 波特率对 USB CDC 不生效，任意值均可（保留兼容）。
 *
 * 命令：
 *   H             回零
 *   G0 Xn Yn Zn An  快速移动（mm / °）
 *   G1 Xn Yn Zn An  进给移动（切割速度）
 *   JOG X+/- [n]  点动（默认 100 步）
 *   M3 / M5       主轴 使能 / 禁用
 *   M8 / M9       水泵 开 / 关
 *   CUT           运行自动切割
 *   S?            查询状态
 *   Q             急停
 *   ?             帮助
 */

#ifndef SERIAL_CMD_H
#define SERIAL_CMD_H

#include <Arduino.h>
#include "config.h"
#include "axis.h"
#include "cutting.h"
#include "peripherals.h"

class SerialCmd {
public:
    SerialCmd(Axis& x, Axis& y, Axis& z, Axis& theta,
              Cutting& cutting, Peripherals& periph);

    void init();
    void poll();

private:
    Axis& _x;
    Axis& _y;
    Axis& _z;
    Axis& _theta;
    Cutting& _cutting;
    Peripherals& _periph;

    char _line[96];
    int _lineIdx;

    void processLine();

    void cmdG(bool fast);
    void cmdHome();
    void cmdSpindle(bool on);
    void cmdPump(bool on);
    void cmdStatus();
    void cmdJog();
    void cmdEStop();
    void cmdHelp();

    float parseAxisParam(char axisLetter);
};

#endif // SERIAL_CMD_H
