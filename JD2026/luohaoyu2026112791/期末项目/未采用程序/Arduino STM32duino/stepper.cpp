/*
 * stepper.cpp - DRV8825 步进电机驱动实现
 */

#include "stepper.h"

// 静态成员：四路共用 EN 引脚
int Stepper::_enPin = PIN_STEPPER_EN;

Stepper::Stepper(int stepPin, int dirPin)
    : _stepPin(stepPin), _dirPin(dirPin), _forward(true) {}

void Stepper::init() {
    pinMode(_stepPin, OUTPUT);
    pinMode(_dirPin, OUTPUT);
    digitalWrite(_stepPin, LOW);
    digitalWrite(_dirPin, _forward ? HIGH : LOW);
}

void Stepper::setDirection(bool forward) {
    _forward = forward;
    digitalWrite(_dirPin, forward ? HIGH : LOW);
}

void Stepper::stepOnce(unsigned long delayUs) {
    digitalWrite(_stepPin, HIGH);
    delayMicroseconds(STEP_PULSE_HIGH_US);
    digitalWrite(_stepPin, LOW);
    // 剩余延时（减去高电平时间）
    if (delayUs > STEP_PULSE_HIGH_US) {
        delayMicroseconds(delayUs - STEP_PULSE_HIGH_US);
    }
}

void Stepper::setAllEnabled(bool enabled) {
    pinMode(_enPin, OUTPUT);
    // DRV8825 低电平使能
    digitalWrite(_enPin, enabled ? LOW : HIGH);
}
