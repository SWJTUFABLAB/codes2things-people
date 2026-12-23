/*
 * serial_cmd.h - 串口命令解析（简化 XY 版，USART1 + USB CDC 共用）
 *
 * 命令：
 *   H              回零（先 X 后 Y）
 *   G0 Xn Yn       快速移动（mm）
 *   G1 Xn Yn       进给移动（慢速）
 *   JOG X+/- [n]   点动（默认 100 步）
 *   SQUARE [n]     画 n 个 20×20 mm 方框（默认 1）
 *   M3 / M5        B3040M 起转 / 停（可选）
 *   M8 / M9        水泵 开 / 关
 *   S?             查询状态
 *   Q              急停
 *   ?              帮助
 */

#ifndef SERIAL_CMD_H
#define SERIAL_CMD_H

#include "axis.h"
#include "peripherals.h"

void SerialCmd_Init(void);
void SerialCmd_Poll(Axis_t *x, Axis_t *y);

#endif // SERIAL_CMD_H
