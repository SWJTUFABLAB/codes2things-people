/*
 * stepper.h - DRV8825 步进驱动（简化 XY 版）
 */

#ifndef STEPPER_H
#define STEPPER_H

#include "config.h"

typedef struct
{
    GPIO_TypeDef *stepPort;
    uint16_t      stepPin;
    GPIO_TypeDef *dirPort;
    uint16_t      dirPin;
    uint8_t       forward;
} Stepper_t;

void Stepper_Init(Stepper_t *st, GPIO_TypeDef *stepPort, uint16_t stepPin,
                  GPIO_TypeDef *dirPort, uint16_t dirPin);

// 1=正转，0=反转
void Stepper_SetDirection(Stepper_t *st, uint8_t forward);

// 输出一个 STEP 脉冲；periodUs 为脉冲周期（微秒，越大越慢）
void Stepper_StepOnce(Stepper_t *st, uint32_t periodUs);

// 两路共用使能（DRV8825 低电平使能）
void Stepper_EnableAll(uint8_t enabled);

#endif // STEPPER_H
