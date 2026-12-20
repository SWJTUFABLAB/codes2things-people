/*
 * stepper.cpp - DRV8825 步进驱动实现（简化 XY 版）
 */

#include "stepper.h"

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
    // 上升沿
    digitalWrite(_stepPin, HIGH);
    delayMicroseconds(STEP_PULSE_HIGH_US);
    digitalWrite(_stepPin, LOW);

    if (delayUs <= STEP_PULSE_HIGH_US) return;

    unsigned long remaining = delayUs - STEP_PULSE_HIGH_US;

    // 长间隔用 delay() 让出 CPU，避免任务看门狗超时
    if (remaining > 1000) {
        delay(remaining / 1000);
        unsigned long sub = remaining % 1000;
        if (sub) delayMicroseconds(sub);
    } else {
        delayMicroseconds(remaining);
    }
}

void Stepper::setAllEnabled(bool enabled) {
    pinMode(_enPin, OUTPUT);
    // DRV8825：低电平使能
    digitalWrite(_enPin, enabled ? LOW : HIGH);
}
