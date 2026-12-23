/*
 * square.c - XY 方框轨迹演示实现（简化 XY 版）
 */

#include "square.h"
#include "console.h"

void Square_Init(void)
{
}

uint8_t Square_Run(Axis_t *x, Axis_t *y, int count)
{
    int i;
    int t;

    if (count < 1) {
        count = 1;
    }

    for (i = 0; i < count; i++) {
        if (g_estopFlag) {
            return 0U;
        }

        Console_Printf("  方框 #%d/%d\r\n", i + 1, count);

        // 一笔闭合方框：X+ → Y+ → X- → Y-
        if (!Axis_MoveMM(x, SQUARE_SIDE_MM, SQUARE_DELAY_US)) return 0U;
        if (!Axis_MoveMM(y, SQUARE_SIDE_MM, SQUARE_DELAY_US)) return 0U;
        if (!Axis_MoveMM(x, -SQUARE_SIDE_MM, SQUARE_DELAY_US)) return 0U;
        if (!Axis_MoveMM(y, -SQUARE_SIDE_MM, SQUARE_DELAY_US)) return 0U;

        // 框间停顿（分片延时，便于急停标志生效）
        if (i < count - 1) {
            for (t = 0; t < (int)(SQUARE_PAUSE_MS / 10U); t++) {
                if (g_estopFlag) {
                    return 0U;
                }
                HAL_Delay(10U);
            }
        }
    }
    return 1U;
}
