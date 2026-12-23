/*
 * axis.h - 单轴运动控制
 * 
 * 每个 Axis 对象代表 X/Y/Z/θ 中的一个轴
 * 功能：相对/绝对移动、限位检测、回零、位置追踪
 */

#ifndef AXIS_H
#define AXIS_H

#include <Arduino.h>
#include "config.h"
#include "stepper.h"

class Axis {
public:
    // 构造：传入轴 ID、步进电机、限位引脚、方向极性
    // dirPolarity: true = 正方向 DIR=HIGH, false = 反方向 DIR=HIGH
    Axis(AxisID id, Stepper& stepper, int limitPin, bool dirPolarity = true);
    
    // 初始化：设置限位引脚
    void init();
    
    // 获取当前限位状态
    bool isLimitPressed() const;
    
    // ========== 移动控制 ==========
    
    // 相对移动 n 步
    // 返回：true = 完成, false = 被限位/急停中断
    bool moveSteps(long n, unsigned long delayUs);
    
    // 相对移动 n 毫米（直线轴）
    bool moveMM(float mm, unsigned long delayUs);
    
    // 绝对移动到位置（步）
    bool moveToStep(long targetStep, unsigned long delayUs);
    
    // 绝对移动到位置（mm，直线轴）
    bool moveToMM(float targetMM, unsigned long delayUs);
    
    // θ 轴：相对转动指定角度
    bool moveAngle(float degrees, unsigned long delayUs);
    
    // θ 轴：转到绝对角度
    bool moveToAngle(float angle, unsigned long delayUs);
    
    // ========== 回零 ==========
    
    // 执行回零
    // homeDir: true = 向正方向找限位, false = 向负方向找限位
    // 返回：true = 成功, false = 失败（超时/急停）
    bool home(bool homeDir, unsigned long delayUs, long maxSteps);
    
    // 回零完成后设置当前位置为 homePos
    void setHomePosition(long homePos = 0);
    
    // ========== 位置查询 ==========
    
    long getCurrentStep() const { return _currentStep; }
    float getCurrentMM() const;
    float getCurrentAngle() const;
    
    // ========== 中断机制 ==========
    
    // 设置外部急停标志（volatile 保证多线程可见）
    static volatile bool g_estopFlag;
    
    // 设置移动限位回调（返回 true 表示停止）
    // 用于运动中检测其他条件（如防护罩打开、水泵压力等）
    void setStopCallback(bool (*callback)());
    
    // ========== 比例参数 ==========
    // 可运行时修改，方便校准
    
    void setStepsPerMM(float stepsPerMM);
    float getStepsPerMM() const { return _stepsPerMM; }
    
    void setStepsPerDegree(float stepsPerDeg);
    float getStepsPerDegree() const { return _stepsPerDeg; }

private:
    AxisID _id;
    Stepper& _stepper;
    int _limitPin;
    bool _dirPolarity;          // 方向极性校正
    long _currentStep;          // 当前位置（步数，回零后归零）
    bool _homed;                // 是否已回零
    
    float _stepsPerMM;          // 直线轴：步/mm
    float _stepsPerDeg;         // 旋转轴：步/度
    
    bool (*_stopCallback)();    // 外部停止回调
    
    // 内部：单步移动并检查限位/急停
    // direction: +1 = 正, -1 = 负
    bool _singleStepWithCheck(int direction, unsigned long delayUs);
};

#endif // AXIS_H
