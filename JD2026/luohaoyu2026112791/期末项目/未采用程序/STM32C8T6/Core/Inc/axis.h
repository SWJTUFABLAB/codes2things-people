/*
 * axis.h - 单轴运动控制（简化 XY 版）
 * 相对/绝对移动、限位检测、回零、位置追踪、急停
 */

#ifndef AXIS_H
#define AXIS_H

#include "config.h"
#include "stepper.h"

typedef struct
{
    AxisID        id;
    Stepper_t    *stepper;
    GPIO_TypeDef *limitPort;
    uint16_t      limitPin;
    uint8_t       dirPolarity;
    long          currentStep;
    uint8_t       homed;
    int8_t        homeDirSign;
    float         stepsPerMM;
} Axis_t;

// 急停标志（Q 命令置位，之后所有运动被拒绝）
extern volatile uint8_t g_estopFlag;

void Axis_Init(Axis_t *ax, AxisID id, Stepper_t *st,
               GPIO_TypeDef *limitPort, uint16_t limitPin, uint8_t dirPolarity);

uint8_t Axis_IsLimitPressed(const Axis_t *ax);

// ========== 移动 ==========
uint8_t Axis_MoveSteps(Axis_t *ax, long n, uint32_t delayUs);
uint8_t Axis_MoveMM(Axis_t *ax, float mm, uint32_t delayUs);
uint8_t Axis_MoveToStep(Axis_t *ax, long targetStep, uint32_t delayUs);
uint8_t Axis_MoveToMM(Axis_t *ax, float targetMM, uint32_t delayUs);

// ========== 回零 ==========
uint8_t Axis_Home(Axis_t *ax, uint32_t delayUs, long maxSteps);
void Axis_SetHomePosition(Axis_t *ax, long homePos);
void Axis_SetHomeDirection(Axis_t *ax, int sign);

// ========== 位置 ==========
long  Axis_GetCurrentStep(const Axis_t *ax);
float Axis_GetCurrentMM(const Axis_t *ax);
uint8_t Axis_IsHomed(const Axis_t *ax);

void Axis_SetStepsPerMM(Axis_t *ax, float stepsPerMM);

#endif // AXIS_H
