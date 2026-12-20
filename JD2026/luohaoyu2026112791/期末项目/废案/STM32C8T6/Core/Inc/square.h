/*
 * square.h - XY 方框轨迹演示（简化 XY 版）
 * 动作：X 前 → Y 前 → X 后 → Y 后（闭合方框），可连续画 count 个。
 */

#ifndef SQUARE_H
#define SQUARE_H

#include "axis.h"

void Square_Init(void);

// 画 count 个边长 SQUARE_SIDE_MM 的方框；急停时返回 0
uint8_t Square_Run(Axis_t *x, Axis_t *y, int count);

#endif // SQUARE_H
