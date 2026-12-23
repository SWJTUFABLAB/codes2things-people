/*
 * stepper.c - DRV8825 步进驱动实现（简化 XY 版）
 */

#include "stepper.h"
#include "delay.h"

void Stepper_Init(Stepper_t *st, GPIO_TypeDef *stepPort, uint16_t stepPin,
                  GPIO_TypeDef *dirPort, uint16_t dirPin)
{
    st->stepPort = stepPort;
    st->stepPin  = stepPin;
    st->dirPort  = dirPort;
    st->dirPin   = dirPin;
    st->forward  = 1U;

    HAL_GPIO_WritePin(st->stepPort, st->stepPin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(st->dirPort, st->dirPin, GPIO_PIN_SET);
}

void Stepper_SetDirection(Stepper_t *st, uint8_t forward)
{
    st->forward = forward;
    HAL_GPIO_WritePin(st->dirPort, st->dirPin,
                      forward ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Stepper_StepOnce(Stepper_t *st, uint32_t periodUs)
{
    uint32_t remaining;

    HAL_GPIO_WritePin(st->stepPort, st->stepPin, GPIO_PIN_SET);
    DelayUs(STEP_PULSE_HIGH_US);
    HAL_GPIO_WritePin(st->stepPort, st->stepPin, GPIO_PIN_RESET);

    if (periodUs <= STEP_PULSE_HIGH_US) {
        return;
    }
    remaining = periodUs - STEP_PULSE_HIGH_US;

    // 长间隔用毫秒延时，便于中断及时响应
    if (remaining > 1000U) {
        HAL_Delay(remaining / 1000U);
        remaining %= 1000U;
    }
    if (remaining > 0U) {
        DelayUs(remaining);
    }
}

void Stepper_EnableAll(uint8_t enabled)
{
    // DRV8825：低电平使能
    HAL_GPIO_WritePin(EN_PORT, EN_PIN, enabled ? GPIO_PIN_RESET : GPIO_PIN_SET);
}
