/*
 * delay.c - DWT 周期计数器微秒延时
 * STM32F103（Cortex-M3）DWT->CYCCNT 每 HCLK 周期加 1，用于精确忙等。
 */

#include "delay.h"

void DelayUs_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void DelayUs(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000U);

    while ((DWT->CYCCNT - start) < ticks) {
        // 忙等
    }
}
