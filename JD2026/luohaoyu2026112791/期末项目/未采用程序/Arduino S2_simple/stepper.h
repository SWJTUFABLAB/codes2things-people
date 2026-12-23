/*
 * stepper.h - DRV8825 步进驱动（简化 XY 版）
 */

#ifndef STEPPER_H
#define STEPPER_H

#include <Arduino.h>
#include "config.h"

class Stepper {
public:
    Stepper(int stepPin, int dirPin);

    void init();

    // true=正转, false=反转
    void setDirection(bool forward);

    // 输出一个 STEP 脉冲，delayUs 为脉冲周期（微秒）
    void stepOnce(unsigned long delayUs = 800);

    // 两路共用使能（低电平有效）
    static void setAllEnabled(bool enabled);

    bool getDirection() const { return _forward; }

private:
    int _stepPin;
    int _dirPin;
    bool _forward;
    static int _enPin;
};

#endif // STEPPER_H
