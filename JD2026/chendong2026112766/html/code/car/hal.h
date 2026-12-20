/*
 * hal.h - the only functions you have to implement for your board.
 * Keep every function short; all the navigation logic lives in nav.c.
 */
#ifndef HAL_H
#define HAL_H

#include <stdint.h>

void    hal_init(void);                 /* clock, gpio, tim, i2c, uart   */
void    hal_poll(void);                 /* call every 5 ms: imu/keypad   */
void    hal_pwm(int16_t l, int16_t r);  /* -1000..1000, signed          */
void    hal_enc(int32_t *l, int32_t *r);/* cumulative counts            */
float   hal_yaw(void);                  /* rad, continuous since boot   */
float   hal_yaw_rate(void);             /* rad/s                        */
void    hal_gyro_calib(void);           /* car must be still, ~2 s      */
uint8_t hal_ir(void);                   /* bit0..bit4 = L..R, 1 = black */
void    hal_beep(uint16_t ms);          /* non-blocking: start, off later */
uint8_t hal_key(void);                  /* 0=none, 1..9=digit, 10='0',
                                           11=A run, 12=B clr, 13=C back, 14=D menu */
void    hal_oled(uint8_t line, const char *s);
uint32_t hal_ms(void);
void    hal_delay_ms(uint32_t ms);
void    uart_putc(char c);              /* printf 已重定向到 USART1 */

#endif
