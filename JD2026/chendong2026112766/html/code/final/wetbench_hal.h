/*
 * wetbench_hal.h — minimal low-level HAL for STM32F103C8T6 (Blue Pill)
 * Project: wet-bench level interlock, TB6612FNG pump drive.
 */
#ifndef WETBENCH_HAL_H
#define WETBENCH_HAL_H

#include <stdint.h>

void     hal_init(void);
uint32_t hal_ms(void);
void     hal_delay_ms(uint32_t ms);

/* pin = 0 (PA0, high-level M03) or 1 (PA1, low-level M03) */
uint8_t  hal_read_wet(uint8_t pin);

void     hal_set_pump(uint8_t on);      /* PA2 -> TB6612 AIN1; 1 = pump on   */
void     hal_set_buzzer(uint8_t on);    /* PA3 -> active buzzer              */
void     hal_set_led(uint8_t on);       /* PC13, active low                  */

#endif
