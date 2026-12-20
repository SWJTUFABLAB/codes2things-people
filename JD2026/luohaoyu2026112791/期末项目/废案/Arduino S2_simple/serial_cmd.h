/*
 * serial_cmd.h - 串口命令解析（简化 XY 版，USB CDC）
 *
 * 坐标：按《轨道坐标.md》，单位 1 = 196 mm，范围 0~1，原点=右上交点。
 *
 * 命令：
 *   H              回零（先 X 后 Y），随后走到起始位置 (0.1, 0)
 *   G0 Xn Yn       快速移动（归一化坐标，如 G0 X0.5 Y0.3）
 *   G1 Xn Yn       进给移动（慢速）
 *   JOG X+/- [n]   点动（单位=步，默认 100 步）
 *   SQUARE [n]     画 n 个 0.1×0.1 单位方框（默认 1）
 *   M3 / M5        B3040M 起转 / 停（可选）
 *   M8 / M9        水泵 开 / 关
 *   S?             查询状态
 *   Q              急停
 *   ?              帮助
 */

#ifndef SERIAL_CMD_H
#define SERIAL_CMD_H

#include <Arduino.h>
#include "config.h"
#include "axis.h"
#include "square.h"
#include "peripherals.h"

class SerialCmd {
public:
    SerialCmd(Axis& x, Axis& y, Square& square, Peripherals& periph);

    void init();
    void poll();

private:
    Axis& _x;
    Axis& _y;
    Square& _square;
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
    void cmdSquare();

    float parseAxisParam(char axisLetter);
};

#endif // SERIAL_CMD_H
