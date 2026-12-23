/*
 * axis.h - 单轴运动控制（简化 XY 版）
 * 相对/绝对移动、限位检测、回零、位置追踪、急停中断
 */

#ifndef AXIS_H
#define AXIS_H

#include <Arduino.h>
#include "config.h"
#include "stepper.h"

class Axis {
public:
    Axis(AxisID id, Stepper& stepper, int limitPin, bool dirPolarity = true);

    void init();

    bool isLimitPressed() const;

    // ========== 移动 ==========
    bool moveSteps(long n, unsigned long delayUs);
    bool moveMM(float mm, unsigned long delayUs);
    bool moveToStep(long targetStep, unsigned long delayUs);
    bool moveToMM(float targetMM, unsigned long delayUs);

    // ========== 回零 ==========
    // 使用内部回零方向 _homeDirSign；成功后本轴位置置 0 且 _homed = true
    bool home(unsigned long delayUs, long maxSteps);
    void setHomePosition(long homePos = 0);

    // 回零方向（+1/-1），同时用于移动时的限位急停判断
    void setHomeDirection(int sign) { _homeDirSign = (sign >= 0) ? 1 : -1; }

    // ========== 位置 ==========
    long getCurrentStep() const { return _currentStep; }
    float getCurrentMM() const;
    bool isHomed() const { return _homed; }

    // ========== 中断 ==========
    static volatile bool g_estopFlag;
    void setStopCallback(bool (*callback)());

    // ========== 比例 ==========
    void setStepsPerMM(float stepsPerMM);
    float getStepsPerMM() const { return _stepsPerMM; }

private:
    AxisID _id;
    Stepper& _stepper;
    int _limitPin;
    bool _dirPolarity;
    long _currentStep;
    bool _homed;
    int  _homeDirSign;

    float _stepsPerMM;

    bool (*_stopCallback)();

    bool _singleStepWithCheck(int direction, unsigned long delayUs);
};

#endif // AXIS_H
