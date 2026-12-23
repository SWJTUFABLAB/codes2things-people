/*
 * joystick.h - 摇杆输入
 * 
 * 双轴模拟摇杆（ADC）+ 按键
 * 用于：手动点动、菜单选择、对刀微调
 * 
 * 摇杆接 3.3V（绝对不能接 5V！）
 * X → PA0, Y → PA1, BTN → PA2
 */

#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <Arduino.h>
#include "config.h"
#include "axis.h"

class Joystick {
public:
    Joystick(Axis& x, Axis& y, Axis& z, Axis& theta);
    
    void init();
    
    // 在 loop() 中调用，处理点动
    void update();
    
    // 读取原始值（调试用）
    int readXRaw();
    int readYRaw();
    bool readButton();
    
    // 摇杆方向枚举
    enum Direction {
        DIR_NONE = 0,
        DIR_X_POS,    // 右
        DIR_X_NEG,    // 左
        DIR_Y_POS,    // 前/后（映射到具体轴）
        DIR_Y_NEG,    // 后/前
        DIR_BTN_PRESSED
    };
    
    // 选择当前控制哪个轴（按钮切换）
    enum SelectedAxis { SEL_X, SEL_Y, SEL_Z, SEL_THETA };
    
    SelectedAxis getSelectedAxis() const { return _selectedAxis; }
    
private:
    Axis& _x;
    Axis& _y;
    Axis& _z;
    Axis& _theta;
    
    SelectedAxis _selectedAxis;
    
    // 中心值和死区（运行时校准）
    int _xCenter;
    int _yCenter;
    const int _deadzone = 200;      // ADC 死区（约 10%）
    
    // 按键消抖
    unsigned long _lastBtnPress;
    const unsigned long _btnDebounceMs = 300;
    
    // 点动节流（避免太快丢步）
    unsigned long _lastJogTime;
    const unsigned long _jogIntervalMs = 20;
    
    // 单次点动步数
    const long _jogStepSlow = 2;
    const long _jogStepFast = 10;
    
    void _calibrateCenter();
};

#endif // JOYSTICK_H
