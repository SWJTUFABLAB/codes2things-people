/*
 * axis.cpp - 单轴运动控制实现（ESP32-S2 版）
 */

#include "axis.h"

volatile bool Axis::g_estopFlag = false;

Axis::Axis(AxisID id, Stepper& stepper, int limitPin, bool dirPolarity)
    : _id(id), _stepper(stepper), _limitPin(limitPin),
      _dirPolarity(dirPolarity), _currentStep(0), _homed(false),
      _homeDirSign(-1), _stopCallback(nullptr)
{
    if (id == AXIS_THETA) {
        _stepsPerDeg = (float)THETA_STEPS_PER_360 / 360.0f;
        _stepsPerMM = 0;
    } else {
        _stepsPerMM = STEPS_PER_MM_LINEAR;
        _stepsPerDeg = 0;
    }
}

void Axis::init() {
    if (_limitPin >= 0) {
        pinMode(_limitPin, INPUT_PULLUP);
    }
    _stepper.init();
    _currentStep = 0;
    _homed = false;
}

bool Axis::isLimitPressed() const {
    if (_limitPin < 0) return false;  // 未接的限位始终为未触发
    return digitalRead(_limitPin) == LOW;
}

bool Axis::_singleStepWithCheck(int direction, unsigned long delayUs) {
    if (g_estopFlag) return false;
    if (_stopCallback && _stopCallback()) return false;

    bool forward = (direction > 0) ? _dirPolarity : !_dirPolarity;
    _stepper.setDirection(forward);
    _stepper.stepOnce(delayUs);

    _currentStep += direction;
    return true;
}

bool Axis::moveSteps(long n, unsigned long delayUs) {
    if (n == 0) return true;

    int direction = (n > 0) ? 1 : -1;
    long stepsToMove = labs(n);

    for (long i = 0; i < stepsToMove; i++) {
        // 手册要求：正常移动时一旦碰到（回零方向上的）限位立即停止输出
        if (direction == _homeDirSign && isLimitPressed()) {
            Serial.print(F("[AXIS] 触碰限位，停止 axis="));
            Serial.println((int)_id);
            return false;
        }
        if (!_singleStepWithCheck(direction, delayUs)) return false;
    }
    return true;
}

bool Axis::moveMM(float mm, unsigned long delayUs) {
    if (_stepsPerMM <= 0) return false;
    long steps = (long)(mm * _stepsPerMM);
    return moveSteps(steps, delayUs);
}

bool Axis::moveToStep(long targetStep, unsigned long delayUs) {
    long diff = targetStep - _currentStep;
    return moveSteps(diff, delayUs);
}

bool Axis::moveToMM(float targetMM, unsigned long delayUs) {
    if (_stepsPerMM <= 0) return false;
    return moveToStep((long)(targetMM * _stepsPerMM), delayUs);
}

bool Axis::moveAngle(float degrees, unsigned long delayUs) {
    if (_stepsPerDeg <= 0) return false;
    long steps = (long)(degrees * _stepsPerDeg);
    return moveSteps(steps, delayUs);
}

bool Axis::moveToAngle(float angle, unsigned long delayUs) {
    if (_stepsPerDeg <= 0) return false;
    long targetStep = (long)(angle * _stepsPerDeg);
    return moveToStep(targetStep, delayUs);
}

bool Axis::home(unsigned long delayUs, long maxSteps) {
    int direction = _homeDirSign;

    long stepsMoved = 0;
    while (!isLimitPressed()) {
        if (stepsMoved >= maxSteps) return false;   // 超时
        if (!_singleStepWithCheck(direction, delayUs)) return false;
        stepsMoved++;
    }

    // 反向退让消除挤压
    int backDir = -_homeDirSign;
    long backSteps = (_id == AXIS_THETA) ? THETA_HOME_OFFSET_STEPS :
                     (_id == AXIS_Z)     ? Z_HOME_OFFSET_STEPS :
                     (_id == AXIS_Y)     ? Y_HOME_OFFSET_STEPS :
                                           X_HOME_OFFSET_STEPS;

    for (long i = 0; i < backSteps; i++) {
        if (!isLimitPressed()) break;
        if (!_singleStepWithCheck(backDir, delayUs)) return false;
    }

    _currentStep = 0;
    _homed = true;
    return true;
}

void Axis::setHomePosition(long homePos) {
    _currentStep = homePos;
    _homed = true;
}

float Axis::getCurrentMM() const {
    if (_stepsPerMM <= 0) return 0;
    return (float)_currentStep / _stepsPerMM;
}

float Axis::getCurrentAngle() const {
    if (_stepsPerDeg <= 0) return 0;
    return (float)_currentStep / _stepsPerDeg;
}

void Axis::setStopCallback(bool (*callback)()) { _stopCallback = callback; }
void Axis::setStepsPerMM(float stepsPerMM) { _stepsPerMM = stepsPerMM; }
void Axis::setStepsPerDegree(float stepsPerDeg) { _stepsPerDeg = stepsPerDeg; }
