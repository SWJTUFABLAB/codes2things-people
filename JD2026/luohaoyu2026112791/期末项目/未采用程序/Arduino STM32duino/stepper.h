/*
 * stepper.h - DRV8825 步进电机驱动
 * 
 * 负责：STEP/DIR 脉冲输出、使能控制、单步脉冲时序
 * 所有脉冲输出通过 delayMicroseconds 阻塞实现
 */

#ifndef STEPPER_H
#define STEPPER_H

#include <Arduino.h>
#include "config.h"

class Stepper {
public:
    // 构造：传入 STEP、DIR 引脚
    Stepper(int stepPin, int dirPin);
    
    // 初始化：设置引脚为输出
    void init();
    
    // 设置方向：true=正向，false=反向
    void setDirection(bool forward);
    
    // 输出一个 STEP 脉冲
    void stepOnce(unsigned long delayUs = 800);
    
    // 使能/禁用驱动器（四路共用 EN 引脚）
    static void setAllEnabled(bool enabled);
    
    // 查询当前方向
    bool getDirection() const { return _forward; }

private:
    int _stepPin;
    int _dirPin;
    bool _forward;
    
    static int _enPin;
};

#endif // STEPPER_H
