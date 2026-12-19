/*
 * hal_stm32f103.c - 裸机 HAL（不用标准库，只有寄存器操作）
 *
 * 对应 PINMAP.md：
 *   PA0/PA1  TIM2 编码器（左）      PB6/PB7  TIM4 编码器（右）
 *   PA6/PA7  TIM3_CH1/CH2 PWM       PB12~PB15 TB6612 方向
 *   PB11 STBY   PA4/PA5/PB0/PB1/PB5 红外 1~5
 *   PB8/PB9  软件 I2C（MPU6050 + OLED）   PB3 蜂鸣器   PC13 LED
 *   键盘 行 PA2/PA3/PA8/PA11，列 PA12/PB10/PA15/PB2
 *
 * 时钟 72MHz，SysTick 1ms，hal_poll() 必须每 5ms 调一次。
 * 未实测，按 README 的顺序逐项验证。
 */
#include <stdint.h>
#include <stdio.h>
#include "hal.h"

#define R32(a)      (*(volatile uint32_t *)(a))

/* ---------------- register map ---------------- */
#define RCC_CR      R32(0x40021000u)
#define RCC_CFGR    R32(0x40021004u)
#define RCC_APB2ENR R32(0x40021018u)
#define RCC_APB1ENR R32(0x4002101Cu)
#define FLASH_ACR   R32(0x40022000u)

#define AFIO_MAPR   R32(0x40010004u)

#define GPIOA_BASE  0x40010800u
#define GPIOB_BASE  0x40010C00u
#define GPIOC_BASE  0x40011000u
#define GPIOA_ODR   R32(0x4001080Cu)
#define GPIOB_ODR   R32(0x40010C0Cu)
#define GPIOA_BSRR  R32(0x40010810u)
#define GPIOB_BSRR  R32(0x40010C10u)
#define GPIOA_BRR   R32(0x40010814u)
#define GPIOB_BRR   R32(0x40010C14u)
#define GPIOA_IDR   R32(0x40010808u)
#define GPIOB_IDR   R32(0x40010C08u)
#define GPIOC_ODR   R32(0x4001100Cu)

#define TIM2_BASE   0x40000000u
#define TIM3_BASE   0x40000400u
#define TIM4_BASE   0x40000800u
#define USART1_BASE 0x40013800u

#define SYST_CSR    R32(0xE000E010u)
#define SYST_RVR    R32(0xE000E014u)
#define SYST_CVR    R32(0xE000E018u)

/* GPIO cfg nibble: 3=out PP 50M, 7=out OD 50M, 8=in pull, 4=in float, B=AF PP */
#define OUT_PP  0x3u
#define OUT_OD  0x7u
#define IN_PU   0x8u
#define IN_FLT  0x4u
#define AF_PP   0xBu

/* ---------------- globals ---------------- */
volatile uint32_t g_ms = 0;
void SysTick_Handler(void) { g_ms++; }

static float    g_yaw = 0.0f;       /* rad, continuous          */
static float    g_rate = 0.0f;      /* rad/s                    */
static int32_t  g_enc_l = 0, g_enc_r = 0;
static uint16_t g_enc_l_last = 0, g_enc_r_last = 0;
static uint8_t  g_key = 0;
static uint32_t g_beep_until = 0;

/* ---------------- low level ---------------- */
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
    if ((RCC_CFGR & 0xCu) == 0x8u) return;      /* 已经在 PLL 上，别重配 */
    RCC_CR |= (1u << 16);                       /* HSEON  */
    while (!(RCC_CR & (1u << 17))) { }          /* HSERDY */
    FLASH_ACR = 0x12u;                          /* 2 WS + prefetch */
    RCC_CFGR = (1u << 16) | (7u << 18) | (4u << 8);  /* HSE, x9, APB1/2 */
    RCC_CR |= (1u << 24);                       /* PLLON  */
    while (!(RCC_CR & (1u << 25))) { }          /* PLLRDY */
    RCC_CFGR |= 2u;                             /* SW = PLL */
    while ((RCC_CFGR & 0xCu) != 8u) { }
}

/* ---------------- UART1 115200 (PA9 TX / PA10 RX) ---------------- */
static void uart_init(void)
{
    RCC_APB2ENR |= (1u << 14);                  /* USART1 clk */
    gpio_cfg(GPIOA_BASE, 9, AF_PP);
    gpio_cfg(GPIOA_BASE, 10, IN_FLT);
    R32(USART1_BASE + 0x08u) = 0x271u;          /* 72MHz/115200 */
    R32(USART1_BASE + 0x0Cu) = 0x200Cu;         /* UE|TE|RE     */
}

void uart_putc(char c)
{
    while (!(R32(USART1_BASE + 0x00u) & 0x80u)) { }   /* TXE */
    R32(USART1_BASE + 0x04u) = (uint32_t)(uint8_t)c;
}

int fputc(int ch, FILE *f)                      /* printf 重定向 */
{
    (void)f;
    uart_putc((char)ch);
    return ch;
}

/* ---------------- soft I2C on PB8/PB9 ---------------- */
#define SCL_H()  (GPIOB_BSRR = (1u << 8))
#define SCL_L()  (GPIOB_BRR  = (1u << 8))
#define SDA_H()  (GPIOB_BSRR = (1u << 9))
#define SDA_L()  (GPIOB_BRR  = (1u << 9))
#define SDA_RD() ((GPIOB_IDR >> 9) & 1u)

static void i2c_dly(void)
{
    volatile uint8_t i;
    for (i = 0; i < 12u; i++) { }               /* ~100 kHz @72 MHz */
}

static void i2c_start(void)
{
    SDA_H(); SCL_H(); i2c_dly();
    SDA_L(); i2c_dly();
    SCL_L(); i2c_dly();
}

static void i2c_stop(void)
{
    SDA_L(); SCL_L(); i2c_dly();
    SCL_H(); i2c_dly();
    SDA_H(); i2c_dly();
}

static uint8_t i2c_wr(uint8_t b)               /* returns 0 = ack */
{
    uint8_t i, nack;
    for (i = 0; i < 8u; i++) {
        if (b & 0x80u) SDA_H(); else SDA_L();
        b <<= 1;
        i2c_dly(); SCL_H(); i2c_dly(); SCL_L(); i2c_dly();
    }
    SDA_H(); i2c_dly(); SCL_H(); i2c_dly();
    nack = SDA_RD();
    SCL_L(); i2c_dly();
    return nack;
}

static uint8_t i2c_rd(uint8_t ack)
{
    uint8_t i, b = 0;
    SDA_H();
    for (i = 0; i < 8u; i++) {
        b <<= 1;
        SCL_H(); i2c_dly();
        b |= (uint8_t)SDA_RD();
        SCL_L(); i2c_dly();
    }
    if (ack) SDA_L(); else SDA_H();
    i2c_dly(); SCL_H(); i2c_dly(); SCL_L(); i2c_dly();
    SDA_H();
    return b;
}

static void mpu_wr(uint8_t reg, uint8_t val)
{
    i2c_start();
    i2c_wr(0xD0u); i2c_wr(reg); i2c_wr(val);
    i2c_stop();
}

static uint8_t mpu_rd(uint8_t reg, uint8_t *buf, uint8_t n)
{
    uint8_t i;
    i2c_start();
    if (i2c_wr(0xD0u) || i2c_wr(reg)) { i2c_stop(); return 1; }
    i2c_start();
    if (i2c_wr(0xD1u)) { i2c_stop(); return 1; }
    for (i = 0; i < n; i++) buf[i] = i2c_rd((uint8_t)(i + 1u < n));
    i2c_stop();
    return 0;
}

/* ---------------- MPU6050 ---------------- */
static int16_t g_gz_bias = 0;

static void mpu_init(void)
{
    mpu_wr(0x6Bu, 0x00u);       /* PWR_MGMT_1: wake            */
    mpu_wr(0x19u, 0x07u);       /* SMPLRT_DIV: 1 kHz / 8       */
    mpu_wr(0x1Au, 0x03u);       /* CONFIG: 44 Hz DLPF          */
    mpu_wr(0x1Bu, 0x08u);       /* GYRO_CONFIG: +-500 dps      */
    mpu_wr(0x1Cu, 0x00u);       /* ACCEL_CONFIG: +-2 g         */
}

/* ---------------- PWM / encoder ---------------- */
static void tim_pwm_init(void)
{
    R32(TIM3_BASE + 0x28u) = 71u;               /* PSC  -> 1 MHz  */
    R32(TIM3_BASE + 0x2Cu) = 999u;              /* ARR  -> 1 kHz  */
    R32(TIM3_BASE + 0x18u) = (6u << 4) | (1u << 3) | (6u << 12) | (1u << 11);
    R32(TIM3_BASE + 0x20u) = (1u) | (1u << 4);  /* CC1E, CC2E     */
    R32(TIM3_BASE + 0x00u) = 1u;                /* CEN            */
}

static void tim_enc_init(void)
{
    uint32_t t;
    /* TIM2 left */
    t = TIM2_BASE;
    R32(t + 0x18u) = (1u) | (1u << 8);          /* CC1S=01, CC2S=01 */
    R32(t + 0x20u) = (1u) | (1u << 4);
    R32(t + 0x08u) = 3u;                        /* SMS = encoder 3  */
    R32(t + 0x2Cu) = 0xFFFFu;
    R32(t + 0x00u) = 1u;
    /* TIM4 right */
    t = TIM4_BASE;
    R32(t + 0x18u) = (1u) | (1u << 8);
    R32(t + 0x20u) = (1u) | (1u << 4);
    R32(t + 0x08u) = 3u;
    R32(t + 0x2Cu) = 0xFFFFu;
    R32(t + 0x00u) = 1u;
}

void hal_pwm(int16_t l, int16_t r)
{
    uint16_t ul, ur;
    ul = (uint16_t)(l < 0 ? -l : l);
    ur = (uint16_t)(r < 0 ? -r : r);
    if (ul > 1000u) ul = 1000u;
    if (ur > 1000u) ur = 1000u;

    if (l >= 0) { GPIOB_BSRR = (1u << 12); GPIOB_BRR = (1u << 13); }
    else        { GPIOB_BRR  = (1u << 12); GPIOB_BSRR = (1u << 13); }
    if (r >= 0) { GPIOB_BSRR = (1u << 14); GPIOB_BRR = (1u << 15); }
    else        { GPIOB_BRR  = (1u << 14); GPIOB_BSRR = (1u << 15); }

    R32(TIM3_BASE + 0x34u) = ul;                /* CCR1 */
    R32(TIM3_BASE + 0x38u) = ur;                /* CCR2 */
}

void hal_enc(int32_t *l, int32_t *r)
{
    uint16_t nl, nr;
    nl = (uint16_t)R32(TIM2_BASE + 0x24u);      /* CNT */
    nr = (uint16_t)R32(TIM4_BASE + 0x24u);
    g_enc_l += (int16_t)(nl - g_enc_l_last);
    g_enc_r += (int16_t)(nr - g_enc_r_last);
    g_enc_l_last = nl;
    g_enc_r_last = nr;
    *l = g_enc_l;
    *r = g_enc_r;
}

/* ---------------- keypad 4x4 ---------------- */
static const uint8_t kp_row[4] = { 2, 3, 8, 11 };        /* PORTA */
/* 列：PA12 / PB10 / PA15 / PB2，见 col_pin() */
/* raw 1..16 -> semantic: 1..9 digit, 10='0', 11=A, 12=B, 13=C, 14=D */
static const uint8_t kp_map[17] = {
    0, 1, 2, 3, 11, 4, 5, 6, 12, 7, 8, 9, 13, 0, 10, 0, 14
};

static uint32_t col_pin(uint8_t i)
{
    if (i == 0u) return (GPIOA_IDR >> 12) & 1u;
    if (i == 1u) return (GPIOB_IDR >> 10) & 1u;
    if (i == 2u) return (GPIOA_IDR >> 15) & 1u;
    return (GPIOB_IDR >> 4) & 1u;
}

static uint8_t kp_scan(void)
{
    uint8_t row, col, raw = 0;
    for (row = 0; row < 4u; row++) {
        uint8_t p = kp_row[row];
        uint32_t mask = 1u << p;
        uint8_t r;
        GPIOA_BRR = mask;                       /* drive this row low */
        for (r = 0; r < 4u; r++) { }
        for (col = 0; col < 4u; col++) {
            if (!col_pin(col)) { raw = (uint8_t)(row * 4u + col + 1u); }
        }
        GPIOA_BSRR = mask;
    }
    return raw;
}

/* ---------------- public ---------------- */
void hal_init(void)
{
    clock_72mhz();

    RCC_APB2ENR |= (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4); /* AFIO,A,B,C */
    RCC_APB1ENR |= (1u << 0) | (1u << 1) | (1u << 2);             /* TIM2,3,4   */

    /* 释放 PA15/PB3/PB4 的 JTAG，保留 SWD */
    AFIO_MAPR = (AFIO_MAPR & ~(7u << 24)) | (2u << 24);

    /* PWM */
    gpio_cfg(GPIOA_BASE, 6, AF_PP);
    gpio_cfg(GPIOA_BASE, 7, AF_PP);
    /* 方向 + STBY */
    gpio_cfg(GPIOB_BASE, 12, OUT_PP);
    gpio_cfg(GPIOB_BASE, 13, OUT_PP);
    gpio_cfg(GPIOB_BASE, 14, OUT_PP);
    gpio_cfg(GPIOB_BASE, 15, OUT_PP);
    gpio_cfg(GPIOB_BASE, 11, OUT_PP);
    GPIOB_BSRR = (1u << 11);                    /* STBY high */

    /* 编码器：上拉输入 */
    gpio_cfg(GPIOA_BASE, 0, IN_PU);
    gpio_cfg(GPIOA_BASE, 1, IN_PU);
    gpio_cfg(GPIOB_BASE, 6, IN_PU);
    gpio_cfg(GPIOB_BASE, 7, IN_PU);
    GPIOA_ODR |= (1u << 0) | (1u << 1);
    GPIOB_ODR |= (1u << 6) | (1u << 7);

    /* 红外：上拉输入 */
    gpio_cfg(GPIOA_BASE, 4, IN_PU);
    gpio_cfg(GPIOA_BASE, 5, IN_PU);
    gpio_cfg(GPIOB_BASE, 0, IN_PU);
    gpio_cfg(GPIOB_BASE, 1, IN_PU);
    gpio_cfg(GPIOB_BASE, 5, IN_PU);

    /* 软件 I2C：开漏输出 */
    gpio_cfg(GPIOB_BASE, 8, OUT_OD);
    gpio_cfg(GPIOB_BASE, 9, OUT_OD);
    SCL_H(); SDA_H();

    /* 键盘：行输出、列上拉输入 */
    gpio_cfg(GPIOA_BASE, 2, OUT_PP);
    gpio_cfg(GPIOA_BASE, 3, OUT_PP);
    gpio_cfg(GPIOA_BASE, 8, OUT_PP);
    gpio_cfg(GPIOA_BASE, 11, OUT_PP);
    gpio_cfg(GPIOA_BASE, 12, IN_PU);
    gpio_cfg(GPIOB_BASE, 10, IN_PU);
    gpio_cfg(GPIOA_BASE, 15, IN_PU);
    gpio_cfg(GPIOB_BASE, 4, IN_PU);
    GPIOA_BSRR = (1u << 2) | (1u << 3) | (1u << 8) | (1u << 11);
    GPIOA_ODR  |= (1u << 12) | (1u << 15);
    GPIOB_ODR  |= (1u << 10) | (1u << 4);

    /* 蜂鸣器、LED */
    gpio_cfg(GPIOB_BASE, 3, OUT_PP);
    gpio_cfg(GPIOC_BASE, 13, OUT_PP);
    GPIOB_BRR = (1u << 3);
    GPIOC_ODR |= (1u << 13);                    /* LED off (active low) */

    tim_pwm_init();
    tim_enc_init();
    uart_init();
    mpu_init();
    hal_pwm(0, 0);

    SYST_RVR = 72000u - 1u;
    SYST_CVR = 0u;
    SYST_CSR = 7u;
}

void hal_poll(void)
{
    uint8_t buf[6];
    int16_t gz;
    uint8_t raw;
    float dt;
    uint32_t now;
    static uint32_t poll_ms = 0;
    static uint8_t kp_prev = 0, kp_stable = 0, kp_cnt = 0;

    now = g_ms;
    dt = (float)(uint32_t)(now - poll_ms) * 0.001f;
    poll_ms = now;
    if (dt > 0.05f) dt = 0.05f;

    /* 陀螺：0x43..0x48 是 GX/GY/GZ，取后两字节 */
    if (mpu_rd(0x43u, buf, 6u) == 0u) {
        gz = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);
        g_rate = (float)(gz - g_gz_bias) / 3752.5f;   /* 65.5 LSB/(deg/s) */
        g_yaw += g_rate * dt;
    }

    /* 键盘：连续 2 次扫描一致（10 ms）才认 */
    raw = kp_scan();
    if (raw == kp_stable) { if (kp_cnt < 5u) kp_cnt++; }
    else { kp_stable = raw; kp_cnt = 0; }
    if (kp_cnt == 2u) {
        if (kp_stable && !kp_prev) g_key = kp_map[kp_stable];
        kp_prev = kp_stable;
    }

    if (g_beep_until && g_ms > g_beep_until) {
        GPIOB_BRR = (1u << 3);
        g_beep_until = 0;
    }
}

float hal_yaw(void)      { return g_yaw; }
float hal_yaw_rate(void) { return g_rate; }

void hal_gyro_calib(void)
{
    uint8_t buf[6];
    int32_t sum = 0;
    int16_t gz;
    uint16_t i, ok = 0;
    hal_delay_ms(1200u);                 /* let the board settle after reset */
    for (i = 0; i < 800u; i++) {
        if (mpu_rd(0x43u, buf, 6u) == 0u) {
            gz = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);
            if (gz > -3000 && gz < 3000) { sum += gz; ok++; }
        }
        { volatile uint16_t d; for (d = 0; d < 2000u; d++) { } }
    }
    if (ok) g_gz_bias = (int16_t)(sum / (int32_t)ok);
    g_yaw = 0.0f;
    g_rate = 0.0f;
}

uint8_t hal_ir(void)
{
    uint8_t m = 0;
    if (!((GPIOA_IDR >> 4) & 1u)) m |= 0x01u;
    if (!((GPIOA_IDR >> 5) & 1u)) m |= 0x02u;
    if (!((GPIOB_IDR >> 0) & 1u)) m |= 0x04u;
    if (!((GPIOB_IDR >> 1) & 1u)) m |= 0x08u;
    if (!((GPIOB_IDR >> 5) & 1u)) m |= 0x10u;
    return m;
}

void hal_beep(uint16_t ms)
{
    if (ms == 0u) { GPIOB_BRR = (1u << 3); g_beep_until = 0; return; }
    GPIOB_BSRR = (1u << 3);
    g_beep_until = g_ms + ms;
    if (g_beep_until == 0u) g_beep_until = 1u;
}

uint8_t hal_key(void)
{
    uint8_t k = g_key;
    g_key = 0;
    return k;
}

uint32_t hal_ms(void) { return g_ms; }

void hal_delay_ms(uint32_t ms)
{
    uint32_t t0 = g_ms;
    while ((uint32_t)(g_ms - t0) < ms) { }
}

void hal_oled(uint8_t line, const char *s)
{
    (void)line; (void)s;
    /* TODO 接中景园例程（I2C 版）：
     *   OLED_ShowString(0, (uint8_t)(line * 16u), (uint8_t *)s, 16);
     */
}
