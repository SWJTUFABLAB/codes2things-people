/*
 * axis.c - 单轴运动控制实现（简化 XY 版）
 */

#include "axis.h"
#include "console.h"

#include <stdlib.h>

volatile uint8_t g_estopFlag = 0U;

static uint8_t singleStepWithCheck(Axis_t *ax, int direction, uint32_t delayUs)
{
    uint8_t forward;

    if (g_estopFlag) {
        return 0U;
    }

    forward = (direction > 0) ? ax->dirPolarity : (uint8_t)(!ax->dirPolarity);
    Stepper_SetDirection(ax->stepper, forward);
    Stepper_StepOnce(ax->stepper, delayUs);

    ax->currentStep += direction;
    return 1U;
}

void Axis_Init(Axis_t *ax, AxisID id, Stepper_t *st,
               GPIO_TypeDef *limitPort, uint16_t limitPin, uint8_t dirPolarity)
{
    ax->id          = id;
    ax->stepper     = st;
    ax->limitPort   = limitPort;
    ax->limitPin    = limitPin;
    ax->dirPolarity = dirPolarity;
    ax->currentStep = 0;
    ax->homed       = 0U;
    ax->homeDirSign = -1;
    ax->stepsPerMM  = STEPS_PER_MM_LINEAR;
}

uint8_t Axis_IsLimitPressed(const Axis_t *ax)
{
    if (ax->limitPin == 0U) {
        return 0U;
    }
    return (HAL_GPIO_ReadPin(ax->limitPort, ax->limitPin) == GPIO_PIN_RESET) ? 1U : 0U;
}

uint8_t Axis_MoveSteps(Axis_t *ax, long n, uint32_t delayUs)
{
    int direction;
    long stepsToMove;
    long i;

    if (n == 0) {
        return 1U;
    }

    direction   = (n > 0) ? 1 : -1;
    stepsToMove = (n > 0) ? n : -n;

    for (i = 0; i < stepsToMove; i++) {
        // 朝回零方向移动时一旦触碰限位立即停止
        if ((direction == ax->homeDirSign) && Axis_IsLimitPressed(ax)) {
            Console_Printf("[AXIS] 触碰限位，停止 axis=%d\r\n", (int)ax->id);
            return 0U;
        }
        if (!singleStepWithCheck(ax, direction, delayUs)) {
            return 0U;
        }
    }
    return 1U;
}

uint8_t Axis_MoveMM(Axis_t *ax, float mm, uint32_t delayUs)
{
    long steps;

    if (ax->stepsPerMM <= 0.0f) {
        return 0U;
    }
    steps = (long)(mm * ax->stepsPerMM);
    return Axis_MoveSteps(ax, steps, delayUs);
}

uint8_t Axis_MoveToStep(Axis_t *ax, long targetStep, uint32_t delayUs)
{
    long diff = targetStep - ax->currentStep;
    return Axis_MoveSteps(ax, diff, delayUs);
}

uint8_t Axis_MoveToMM(Axis_t *ax, float targetMM, uint32_t delayUs)
{
    if (ax->stepsPerMM <= 0.0f) {
        return 0U;
    }
    return Axis_MoveToStep(ax, (long)(targetMM * ax->stepsPerMM), delayUs);
}

uint8_t Axis_Home(Axis_t *ax, uint32_t delayUs, long maxSteps)
{
    int direction = ax->homeDirSign;
    long stepsMoved = 0;
    long backSteps;
    long i;

    while (!Axis_IsLimitPressed(ax)) {
        if (stepsMoved >= maxSteps) {
            return 0U;   // 超时
        }
        if (!singleStepWithCheck(ax, direction, delayUs)) {
            return 0U;
        }
        stepsMoved++;
    }

    // 反向退让消除挤压
    backSteps = (ax->id == AXIS_Y) ? Y_HOME_OFFSET_STEPS : X_HOME_OFFSET_STEPS;
    for (i = 0; i < backSteps; i++) {
        if (!Axis_IsLimitPressed(ax)) {
            break;
        }
        if (!singleStepWithCheck(ax, -ax->homeDirSign, delayUs)) {
            return 0U;
        }
    }

    ax->currentStep = 0;
    ax->homed = 1U;
    return 1U;
}

void Axis_SetHomePosition(Axis_t *ax, long homePos)
{
    ax->currentStep = homePos;
    ax->homed = 1U;
}

void Axis_SetHomeDirection(Axis_t *ax, int sign)
{
    ax->homeDirSign = (sign >= 0) ? 1 : -1;
}

long Axis_GetCurrentStep(const Axis_t *ax)
{
    return ax->currentStep;
}

float Axis_GetCurrentMM(const Axis_t *ax)
{
    if (ax->stepsPerMM <= 0.0f) {
        return 0.0f;
    }
    return (float)ax->currentStep / ax->stepsPerMM;
}

uint8_t Axis_IsHomed(const Axis_t *ax)
{
    return ax->homed;
}

void Axis_SetStepsPerMM(Axis_t *ax, float stepsPerMM)
{
    ax->stepsPerMM = stepsPerMM;
}
