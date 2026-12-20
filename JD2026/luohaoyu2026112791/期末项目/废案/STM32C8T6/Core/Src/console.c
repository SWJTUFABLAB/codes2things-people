/*
 * console.c - 双路控制台实现
 * USART1（PA9/PA10，115200 8N1）中断接收 + USB CDC 接收回调，
 * 输出同时写 USART1 与 USB CDC。
 */

#include "console.h"
#include "usbd_cdc_if.h"
#include "usb_device.h"
#include "config.h"
#include "main.h"

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

UART_HandleTypeDef huart1;

#define CONSOLE_RX_BUF_SIZE   256U
#define CONSOLE_LINE_MAX      96U

static uint8_t s_rxBuf[CONSOLE_RX_BUF_SIZE];
static volatile uint16_t s_rxHead = 0;
static volatile uint16_t s_rxTail = 0;

static uint8_t s_rxByte;
static char s_line[CONSOLE_LINE_MAX];
static uint16_t s_lineLen = 0;

void Console_Init(void)
{
    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = UART_SERIAL_BAUD;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&huart1) != HAL_OK) {
        Error_Handler();
    }

    // 单字节中断接收，逐字节进入环形缓冲
    (void)HAL_UART_Receive_IT(&huart1, &s_rxByte, 1);
}

void Console_PushRx(uint8_t byte)
{
    uint16_t next = (uint16_t)((s_rxHead + 1U) % CONSOLE_RX_BUF_SIZE);
    if (next == s_rxTail) {
        return;   // 缓冲满，丢弃新字节
    }
    s_rxBuf[s_rxHead] = byte;
    s_rxHead = next;
}

uint8_t Console_GetLine(char *out, uint16_t maxLen)
{
    while (s_rxTail != s_rxHead) {
        char c = (char)s_rxBuf[s_rxTail];
        s_rxTail = (uint16_t)((s_rxTail + 1U) % CONSOLE_RX_BUF_SIZE);

        if (c == '\n' || c == '\r') {
            if (s_lineLen == 0U) {
                continue;   // 忽略空行和 \r\n 的后半个
            }
            s_line[s_lineLen] = '\0';
            strncpy(out, s_line, (size_t)maxLen - 1U);
            out[maxLen - 1U] = '\0';
            s_lineLen = 0U;
            return 1U;
        }

        if (s_lineLen < (uint16_t)(CONSOLE_LINE_MAX - 1U)) {
            s_line[s_lineLen++] = c;
        }
    }
    return 0U;
}

void Console_Write(const uint8_t *data, uint16_t len)
{
    if (data == NULL || len == 0U) {
        return;
    }

    // USART1 阻塞发送，保证不丢
    (void)HAL_UART_Transmit(&huart1, (uint8_t *)data, len, 200U);

    // USB CDC：上一包没发完时等一小会儿，避免连续打印被丢段
    if (USB_IsConfigured()) {
        uint32_t t0 = HAL_GetTick();
        while (CDC_Transmit_FS((uint8_t *)data, len) == (uint8_t)USBD_BUSY) {
            if (!USB_IsConfigured() || (HAL_GetTick() - t0) > 50U) {
                break;
            }
            HAL_Delay(1U);
        }
    }
}

void Console_Puts(const char *s)
{
    if (s == NULL) {
        return;
    }
    Console_Write((const uint8_t *)s, (uint16_t)strlen(s));
}

void Console_Printf(const char *fmt, ...)
{
    static char buf[192];
    va_list args;
    int n;

    va_start(args, fmt);
    n = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (n <= 0) {
        return;
    }
    if (n > (int)sizeof(buf) - 1) {
        n = (int)sizeof(buf) - 1;
    }
    Console_Write((const uint8_t *)buf, (uint16_t)n);
}

void Console_PrintMM(const char *prefix, float mm)
{
    long hundredths = (long)(mm >= 0.0f ? (mm * 100.0f + 0.5f) : (mm * 100.0f - 0.5f));
    long absH = labs(hundredths);

    Console_Printf("%s%s%ld.%02ld", (prefix != NULL) ? prefix : "",
                   (hundredths < 0) ? "-" : "", absH / 100, absH % 100);
}

void Console_PrintCoordValue(float mm)
{
#if (USE_UNIT_COORD)
    // 0.001 单位分辨率
    long milliUnits = (long)(mm * 1000.0f / MACHINE_UNIT_MM
                             + ((mm >= 0.0f) ? 0.5f : -0.5f));
    long absU = labs(milliUnits);

    Console_Printf("%s%ld.%03ld u", (milliUnits < 0) ? "-" : "",
                   absU / 1000, absU % 1000);
#else
    Console_PrintMM(NULL, mm);
    Console_Puts(" mm");
#endif
}

void Console_PrintCoord(const char *prefix, float mm)
{
    Console_Puts((prefix != NULL) ? prefix : "");
    Console_PrintCoordValue(mm);
}

// USART1 接收完成回调：收一个字节再挂一个，保持中断接收
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        Console_PushRx(s_rxByte);
        (void)HAL_UART_Receive_IT(&huart1, &s_rxByte, 1);
    }
}

// 溢出/噪声等错误后重新挂接收，避免接收停摆
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        __HAL_UART_CLEAR_OREFLAG(huart);
        (void)HAL_UART_Receive_IT(&huart1, &s_rxByte, 1);
    }
}
