/*
 * test_main.c - 上电自检（小白版）
 *
 * 用法：改下面这一行的数字 -> 重新编译 -> 下载 -> 看串口
 *   0 = 只打印 hello（验证能下载、串口能通）
 *   1 = 电机正反转（不接编码器）
 *   2 = 编码器计数（手转轮子）
 *   3 = 陀螺仪（静止看漂移）
 *   4 = 键盘（按键看返回值）
 *   5 = 五路红外（白纸/黑线）
 *   6 = 电机 + 编码器联动（看符号对不对）
 */
#include "hal.h"
#include <stdio.h>

#define TEST 4

int main(void)
{
    hal_init();
    printf("\r\n=== TEST %d ===\r\n", TEST);

#if TEST == 0
    for (;;) {
        printf("hello %lu ms\r\n", (unsigned long)hal_ms());
        hal_delay_ms(500);
    }

#elif TEST == 1
    for (;;) {
        printf("forward\r\n");
        hal_pwm(600, 600);
        hal_delay_ms(1500);
        printf("stop\r\n");
        hal_pwm(0, 0);
        hal_delay_ms(800);
        printf("backward\r\n");
        hal_pwm(-600, -600);
        hal_delay_ms(1500);
        printf("stop\r\n");
        hal_pwm(0, 0);
        hal_delay_ms(1200);
    }

#elif TEST == 2
    for (;;) {
        int32_t l, r;
        hal_enc(&l, &r);
        printf("L=%ld  R=%ld\r\n", (long)l, (long)r);
        hal_delay_ms(200);
    }

#elif TEST == 3
    {
        printf("keep still, calibrating 2s...\r\n");
        hal_gyro_calib();
        printf("calib done\r\n");
        for (;;) {
            uint32_t t0 = hal_ms();
            while ((uint32_t)(hal_ms() - t0) < 200u) {
                hal_poll();
                hal_delay_ms(5);
            }
            printf("yaw=%ld  rate=%ld   (unit 0.01 deg)\r\n",
                   (long)(hal_yaw() * 5729.58f),
                   (long)(hal_yaw_rate() * 5729.58f));
        }
    }

#elif TEST == 4
    for (;;) {
        uint8_t k;
        hal_poll();
        k = hal_key();
        if (k) printf("key = %d\r\n", (int)k);
        hal_delay_ms(5);
    }

#elif TEST == 5
    for (;;) {
        uint8_t m = hal_ir();
        printf("ir = %d %d %d %d %d\r\n",
               (int)((m >> 0) & 1u), (int)((m >> 1) & 1u), (int)((m >> 2) & 1u),
               (int)((m >> 3) & 1u), (int)((m >> 4) & 1u));
        hal_delay_ms(200);
    }

#elif TEST == 6
    for (;;) {
        int32_t l0, r0, l1, r1;
        hal_enc(&l0, &r0);
        hal_pwm(250, 250);
        hal_delay_ms(1500);
        hal_pwm(0, 0);
        hal_delay_ms(300);
        hal_enc(&l1, &r1);
        printf("dL=%ld  dR=%ld\r\n", (long)(l1 - l0), (long)(r1 - r0));
        hal_delay_ms(1200);
    }
#endif
}
