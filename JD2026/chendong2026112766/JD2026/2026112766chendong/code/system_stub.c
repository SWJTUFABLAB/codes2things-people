/*
 * system_stub.c - 最小系统文件
 *
 * 作用：启动文件 startup_stm32f10x_md.s 的 Reset_Handler 会调用 SystemInit，
 *       这里给一个空实现；真正的 72MHz 时钟在 hal_init() 里配置。
 *       这样就不依赖 StdPeriph / CMSIS 头文件，也不受 RTE 组件缺失影响。
 */
#include <stdint.h>

uint32_t SystemCoreClock = 8000000u;

void SystemInit(void)
{
    /* 什么都不做：时钟交给 hal_init() */
}

void SystemCoreClockUpdate(void)
{
    SystemCoreClock = 72000000u;
}
