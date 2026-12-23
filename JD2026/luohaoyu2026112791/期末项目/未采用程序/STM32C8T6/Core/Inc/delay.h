/*
 * delay.h - 微秒级延时（DWT 周期计数器，不占用定时器）
 */

#ifndef DELAY_H
#define DELAY_H

#include "stm32f1xx_hal.h"

// 必须在系统时钟配置完成后调用一次
void DelayUs_Init(void);

// 忙等延时，基于 DWT->CYCCNT，精度与主频一致
void DelayUs(uint32_t us);

#endif // DELAY_H
