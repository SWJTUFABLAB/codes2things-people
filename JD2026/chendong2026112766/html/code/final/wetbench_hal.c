/*
 * wetbench_hal.c — STM32F103C8T6 (Blue Pill) low-level HAL
 *
 * - 72 MHz (8 MHz HSE, PLL x9)
 * - SysTick 1 ms
 * - USART1: PA9 TX / PA10 RX, 115200 8N1 (for CH340 USB-TTL)
 * - PA0/PA1: M03 inputs, internal pull-ups
 * - PA2:     TB6612FNG AIN1, high = pump on
 * - PA3:     active buzzer, high = on
 * - PC13:    onboard LED (active low), heartbeat
 *
 * No StdPeriph / CMSIS headers are required; only register operations.
 */
#include <stdint.h>
#include <stdio.h>
#include "wetbench_hal.h"

#define R32(a)      (*(volatile uint32_t *)(a))

/* ---------------- register map ---------------- */
#define RCC_CR      R32(0x40021000u)
#define RCC_CFGR    R32(0x40021004u)
#define RCC_APB2ENR R32(0x40021018u)
#define FLASH_ACR   R32(0x40022000u)

#define GPIOA_BASE  0x40010800u
#define GPIOC_BASE  0x40011000u
#define GPIOA_ODR   R32(0x4001080Cu)
#define GPIOA_IDR   R32(0x40010808u)
#define GPIOA_BSRR  R32(0x40010810u)
#define GPIOA_BRR   R32(0x40010814u)
#define GPIOC_ODR   R32(0x4001100Cu)

#define USART1_BASE 0x40013800u

#define SYST_CSR    R32(0xE000E010u)
#define SYST_RVR    R32(0xE000E014u)
#define SYST_CVR    R32(0xE000E018u)

#define OUT_PP      0x3u
#define IN_PU       0x8u
#define IN_FLT      0x4u
#define AF_PP       0xBu

static volatile uint32_t g_ms = 0;

void SysTick_Handler(void)
{
    g_ms++;
}

static void gpio_cfg(uint32_t base, uint8_t pin, uint32_t cfg)
{
    volatile uint32_t *cr;
    uint32_t sh;

    cr = (pin < 8u) ? (volatile uint32_t *)(base + 0x00u)
                    : (volatile uint32_t *)(base + 0x04u);
    sh = (uint32_t)(pin & 7u) * 4u;
    *cr = (*cr & ~(0xFu << sh)) | (cfg << sh);
}

static void clock_72mhz(void)
{
    if ((RCC_CFGR & 0xCu) == 0x8u) return;       /* already on PLL */
    RCC_CR |= (1u << 16);                       /* HSEON */
    while (!(RCC_CR & (1u << 17))) { }          /* HSERDY */
    FLASH_ACR = 0x12u;                          /* 2 wait states + prefetch */
    RCC_CFGR = (1u << 16) | (7u << 18) | (4u << 8); /* HSE, x9, APB1/2 */
    RCC_CR |= (1u << 24);                       /* PLLON */
    while (!(RCC_CR & (1u << 25))) { }          /* PLLRDY */
    RCC_CFGR |= 2u;                             /* SW = PLL */
    while ((RCC_CFGR & 0xCu) != 8u) { }
}

static void uart_init(void)
{
    RCC_APB2ENR |= (1u << 14);                  /* USART1 clock */
    gpio_cfg(GPIOA_BASE, 9, AF_PP);
    gpio_cfg(GPIOA_BASE, 10, IN_FLT);
    R32(USART1_BASE + 0x08u) = 0x271u;          /* 72 MHz / 115200 */
    R32(USART1_BASE + 0x0Cu) = 0x200Cu;         /* UE | TE | RE */
}

int fputc(int ch, FILE *f)
{
    (void)f;
    while (!(R32(USART1_BASE + 0x00u) & 0x80u)) { }  /* TXE */
    R32(USART1_BASE + 0x04u) = (uint32_t)(uint8_t)ch;
    return ch;
}

void hal_init(void)
{
    clock_72mhz();

    RCC_APB2ENR |= (1u << 2) | (1u << 4) | (1u << 14); /* GPIOA, GPIOC, USART1 */

    /* PA0/PA1: M03 outputs with internal pull-ups (dry = HIGH, wet = LOW) */
    gpio_cfg(GPIOA_BASE, 0, IN_PU);
    gpio_cfg(GPIOA_BASE, 1, IN_PU);
    GPIOA_ODR |= (1u << 0) | (1u << 1);

    /* PA2/PA3: outputs; start LOW (pump off, buzzer off) */
    gpio_cfg(GPIOA_BASE, 2, OUT_PP);
    gpio_cfg(GPIOA_BASE, 3, OUT_PP);
    GPIOA_BRR = (1u << 2) | (1u << 3);

    /* PC13 LED: active low; start off */
    gpio_cfg(GPIOC_BASE, 13, OUT_PP);
    GPIOC_ODR |= (1u << 13);

    uart_init();

    /* 1 ms SysTick */
    SYST_RVR = 72000u - 1u;
    SYST_CVR = 0u;
    SYST_CSR = 7u;                              /* ENABLE | TICKINT | CLKSOURCE */
}

uint32_t hal_ms(void)
{
    return g_ms;
}

void hal_delay_ms(uint32_t ms)
{
    uint32_t start = g_ms;
    while ((uint32_t)(g_ms - start) < ms) { }
}

uint8_t hal_read_wet(uint8_t pin)
{
    uint8_t bit = (uint8_t)((GPIOA_IDR >> pin) & 1u);
    return (bit == 0u) ? 1u : 0u;               /* M03: wet = LOW */
}

void hal_set_pump(uint8_t on)
{
    if (on) GPIOA_BSRR = (1u << 2);
    else    GPIOA_BRR  = (1u << 2);
}

void hal_set_buzzer(uint8_t on)
{
    if (on) GPIOA_BSRR = (1u << 3);
    else    GPIOA_BRR  = (1u << 3);
}

void hal_set_led(uint8_t on)
{
    if (on) GPIOC_ODR &= ~(1u << 13);
    else    GPIOC_ODR |= (1u << 13);
}
