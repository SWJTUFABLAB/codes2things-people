/*
 * console.h - 双路控制台（USART1 + USB CDC 虚拟串口）
 * 负责输入字节汇聚成行、输出同时走 UART 与 USB。
 */

#ifndef CONSOLE_H
#define CONSOLE_H

#include "stm32f1xx_hal.h"

extern UART_HandleTypeDef huart1;

void Console_Init(void);

// 由 USART1 中断和 USB CDC 接收回调调用，写入环形缓冲
void Console_PushRx(uint8_t byte);

// 取出一整行（不含换行符）。返回 1 表示拿到完整行
uint8_t Console_GetLine(char *out, uint16_t maxLen);

// 输出到两路串口
void Console_Write(const uint8_t *data, uint16_t len);
void Console_Puts(const char *s);
void Console_Printf(const char *fmt, ...);

// 打印带两位小数的位置，例如 "X=-12.34"
void Console_PrintMM(const char *prefix, float mm);

// 按当前坐标模式打印位置：单位模式 "X=0.500 u"，mm 模式 "X=98.00 mm"
void Console_PrintCoord(const char *prefix, float mm);

// 打印 "0.500 u" 或 "98.00 mm" 后面不带前缀/换行，便于拼接
void Console_PrintCoordValue(float mm);

#endif // CONSOLE_H
