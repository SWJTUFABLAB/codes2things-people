/*
 * peripherals.h - 外设控制（简化 XY 版）
 * 水泵继电器、B3040M 空转 PWM（TIM1_CH1）、板载 LED
 */

#ifndef PERIPHERALS_H
#define PERIPHERALS_H

#include "config.h"

extern TIM_HandleTypeDef htim1;

void Periph_Init(void);

// ---- 水泵（继电器）----
void Periph_PumpOn(void);
void Periph_PumpOff(void);
uint8_t Periph_IsPumpOn(void);

// ---- B3040M 空转（PWM 调速）----
void Periph_SpindleEnable(void);
void Periph_SpindleDisable(void);
void Periph_SpindleSetDuty(uint8_t duty);
uint8_t Periph_SpindleDuty(void);
void Periph_SpindleSetDir(uint8_t forward);
uint8_t Periph_IsSpindleOn(void);

void Periph_AllOff(void);

// ---- 板载 LED ----
void Periph_SetLed(uint8_t on);

#endif // PERIPHERALS_H
