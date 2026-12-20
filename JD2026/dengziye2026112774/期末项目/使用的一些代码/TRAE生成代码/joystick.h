/*
 * joystick.h - 摇杆输入（ESP32-S2 版）
 *
 * 硬件：双轴模拟摇杆 + 按键
 * 接 3.3V（绝不能接 5V），ADC1 引脚：
 *   X → GPIO1 (ADC1_CH0)
 *   Y → GPIO2 (ADC1_CH1)
 *   按下 → GPIO3 (数字输入，上拉)
 *
 * ESP32-S2 ADC 特性：
 *   - 默认 12-bit；此处重设为 13-bit（0–8191）
 *   - 必须设 11dB 衰减，量程才覆盖 0–3.3V
 *   - ADC1 在开 WiFi 后仍可用（ADC2 会被 WiFi 占用）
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
    void update();

    int readXRaw();
    int readYRaw();
    bool readButton();

    enum SelectedAxis { SEL_X, SEL_Y, SEL_Z, SEL_THETA };
    SelectedAxis getSelectedAxis() const { return _selectedAxis; }

private:
    Axis& _x;
    Axis& _y;
    Axis& _z;
    Axis& _theta;

    SelectedAxis _selectedAxis;

    int _xCenter;
    int _yCenter;
    const int _deadzone = 800;      // 13-bit 下约 10%

    unsigned long _lastBtnPress;
    const unsigned long _btnDebounceMs = 300;

    unsigned long _lastJogTime;
    const unsigned long _jogIntervalMs = 20;

    const long _jogStepSlow = 2;
    const long _jogStepFast = 10;

    void _calibrateCenter();
};

#endif // JOYSTICK_H
