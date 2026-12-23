/*
 * square.h - XY 方框轨迹演示（简化 XY 版）
 * 动作：X 前 → Y 前 → X 后 → Y 后（闭合方框），可连续画 count 个。
 */

#ifndef SQUARE_H
#define SQUARE_H

#include <Arduino.h>
#include "config.h"
#include "axis.h"

class Square {
public:
    Square(Axis& x, Axis& y);

    void init();

    // 画 count 个边长 SQUARE_SIDE_MM 的方框；急停时返回 false
    bool run(int count);

private:
    Axis& _x;
    Axis& _y;
};

#endif // SQUARE_H
