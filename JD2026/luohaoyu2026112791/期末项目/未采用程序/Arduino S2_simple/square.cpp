/*
 * square.cpp - XY 方框轨迹演示实现（简化 XY 版）
 */

#include "square.h"

Square::Square(Axis& x, Axis& y) : _x(x), _y(y) {}

void Square::init() {}

bool Square::run(int count) {
    if (count < 1) count = 1;

    for (int i = 0; i < count; i++) {
        if (Axis::g_estopFlag) return false;

        Serial.print(F("  方框 #"));
        Serial.print(i + 1);
        Serial.print(F("/"));
        Serial.println(count);

        // 一笔闭合方框：X+ → Y+ → X- → Y-
        if (!_x.moveMM(SQUARE_SIDE_MM, SQUARE_DELAY_US)) return false;
        if (!_y.moveMM(SQUARE_SIDE_MM, SQUARE_DELAY_US)) return false;
        if (!_x.moveMM(-SQUARE_SIDE_MM, SQUARE_DELAY_US)) return false;
        if (!_y.moveMM(-SQUARE_SIDE_MM, SQUARE_DELAY_US)) return false;

        // 框间停顿（分片延时，便于急停标志生效）
        if (i < count - 1) {
            for (int t = 0; t < SQUARE_PAUSE_MS / 10; t++) {
                if (Axis::g_estopFlag) return false;
                delay(10);
            }
        }
    }
    return true;
}
