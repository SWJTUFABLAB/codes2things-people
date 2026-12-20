/*
 * stepper.h - DRV8825 步进驱动（ESP32-S2 版）
 *
 * 与 STM32 版差异：
 *   - stepOnce() 的长间隔用 delay() 让步（避免 ESP32 任务看门狗超时）
 *   - 短脉冲仍用 delayMicroseconds() 保证 µs 级精度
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

    // 四路共用使能（低电平有效）
    static void setAllEnabled(bool enabled);

    bool getDirection() const { return _forward; }

private:
    int _stepPin;
    int _dirPin;
    bool _forward;
    static int _enPin;
};

#endif // STEPPER_H
