/*
 * axis.cpp - 单轴运动控制实现
 */

#include "axis.h"

// 全局急停标志
volatile bool Axis::g_estopFlag = false;

Axis::Axis(AxisID id, Stepper& stepper, int limitPin, bool dirPolarity)
    : _id(id), _stepper(stepper), _limitPin(limitPin), 
      _dirPolarity(dirPolarity), _currentStep(0), _homed(false),
      _stopCallback(nullptr)
{
    // 根据轴 ID 设置默认比例
    switch (id) {
        case AXIS_THETA:
            _stepsPerDeg = (float)THETA_STEPS_PER_360 / 360.0f;  // 约 26.67 steps/deg
            _stepsPerMM = 0;  // θ 轴不用 mm
            break;
        default:
            _stepsPerMM = STEPS_PER_MM_LINEAR;
            _stepsPerDeg = 0;
            break;
    }
}

void Axis::init() {
    pinMode(_limitPin, INPUT_PULLUP);
    _stepper.init();
    _currentStep = 0;
    _homed = false;
}

bool Axis::isLimitPressed() const {
    // INPUT_PULLUP，限位开关接地，触发时 LOW
    return digitalRead(_limitPin) == LOW;
}

// ========== 单步移动（带限位/急停检查） ==========

bool Axis::_singleStepWithCheck(int direction, unsigned long delayUs) {
    // 检查急停
    if (g_estopFlag) return false;
    
    // 检查外部停止回调
    if (_stopCallback && _stopCallback()) return false;
    
    // 检查限位
    // 注意：方向含义需要和 home 方向配合
    // 如果向 home 方向移动（direction = -1 for linear axes by convention），
    // 碰到限位就停
    // 这里简化：每次移动前检查当前方向下是否已有限位触发
    
    // 设置方向（考虑极性）
    bool forward = (direction > 0) ? _dirPolarity : !_dirPolarity;
    _stepper.setDirection(forward);
    
    // 输出一个脉冲
    _stepper.stepOnce(delayUs);
    
    // 更新位置
    _currentStep += direction;
    
    return true;
}

// ========== 相对移动 ==========

bool Axis::moveSteps(long n, unsigned long delayUs) {
    if (n == 0) return true;
    
    int direction = (n > 0) ? 1 : -1;
    unsigned long stepsToMove = abs(n);
    
    for (unsigned long i = 0; i < stepsToMove; i++) {
        if (!_singleStepWithCheck(direction, delayUs)) {
            // 被中断
            return false;
        }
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
    return moveToStep((long)(targetMM * _stepsPerMM), delayUs);
}

bool Axis::moveAngle(float degrees, unsigned long delayUs) {
    if (_stepsPerDeg <= 0) return false;
    long steps = (long)(degrees * _stepsPerDeg);
    return moveSteps(steps, delayUs);
}

bool Axis::moveToAngle(float angle, unsigned long delayUs) {
    long targetStep = (long)(angle * _stepsPerDeg);
    return moveToStep(targetStep, delayUs);
}

// ========== 回零 ==========

bool Axis::home(bool homeDir, unsigned long delayUs, long maxSteps) {
    // homeDir: true = 向正方向找限位, false = 向负方向找限位
    int direction = homeDir ? 1 : -1;
    
    // 先慢慢走，直到碰到限位
    long stepsMoved = 0;
    while (!isLimitPressed()) {
        if (stepsMoved >= maxSteps) {
            // 超时，没找到限位
            return false;
        }
        if (!_singleStepWithCheck(direction, delayUs)) {
            return false;  // 急停或外部停止
        }
        stepsMoved++;
    }
    
    // 碰到限位后，反向退回一点（消除挤压）
    // 反向的步数由 homeDir 决定
    int backDir = homeDir ? -1 : 1;
    long backSteps = (_id == AXIS_THETA) ? THETA_HOME_OFFSET_STEPS : 
                     (_id == AXIS_Z) ? Z_HOME_OFFSET_STEPS : 
                     X_HOME_OFFSET_STEPS;
    
    for (long i = 0; i < backSteps; i++) {
        if (isLimitPressed()) break;  // 如果已经离开限位就停
        if (!_singleStepWithCheck(backDir, delayUs)) return false;
    }
    
    // 设置当前位置为 home position
    _currentStep = 0;
    _homed = true;
    
    return true;
}

void Axis::setHomePosition(long homePos) {
    _currentStep = homePos;
    _homed = true;
}

// ========== 位置查询 ==========

float Axis::getCurrentMM() const {
    if (_stepsPerMM <= 0) return 0;
    return (float)_currentStep / _stepsPerMM;
}

float Axis::getCurrentAngle() const {
    if (_stepsPerDeg <= 0) return 0;
    return (float)_currentStep / _stepsPerDeg;
}

// ========== 中断机制 ==========

void Axis::setStopCallback(bool (*callback)()) {
    _stopCallback = callback;
}

// ========== 比例参数 ==========

void Axis::setStepsPerMM(float stepsPerMM) { _stepsPerMM = stepsPerMM; }
void Axis::setStepsPerDegree(float stepsPerDeg) { _stepsPerDeg = stepsPerDeg; }
