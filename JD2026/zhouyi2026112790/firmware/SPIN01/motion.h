// ============================================================
//  motion.h —— 步进运动内核
//  一个 1MHz 硬件定时器，每个中断走一步
//  位置模式: 梯形加减速，自动按 sqrt(2*a*d) 提前减速
//  速度模式: 给定目标速度，内部按加速度逼近（用于呼吸/陀螺）
//  反向保护: 方向与当前速度不一致时先减速过零，再换向
// ============================================================
#pragma once
#include <Arduino.h>

namespace motion {

void begin();

// 走到绝对步数位置（内部会换算方向/加减速）
void moveTo(int32_t targetSteps, float vmax, float accel);

// 速度模式，单位 steps/s，负数反转；v=0 表示平滑减速停止
void setVelocity(float stepsPerSec, float accel);

void brake();                 // 按当前加速度平滑停下
void hardStop();              // 立即停脉冲 + 断使能
void enable(bool on);
bool enabled();
bool busy();

int32_t position();           // 当前步数
void zero();                  // 静止时把当前位置记为 0
float velocity();             // 带符号 steps/s
float angleDeg();             // 0..360

}  // namespace motion
