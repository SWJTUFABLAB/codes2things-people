/*
 * peripherals.h - 外设控制
 * 
 * 负责：水泵继电器、主轴使能、风扇等
 * 所有外设用继电器或 MOS 管低侧开关控制
 */

#ifndef PERIPHERALS_H
#define PERIPHERALS_H

#include <Arduino.h>
#include "config.h"

class Peripherals {
public:
    Peripherals();
    
    // 初始化：设置所有引脚
    void init();
    
    // ========== 水泵 ==========
    // 继电器低电平有效或高电平有效需根据实际模块调整
    // 有些继电器模块有跳帽可选 HIGH/LOW trigger
    void pumpOn();
    void pumpOff();
    bool isPumpOn() const { return _pumpOn; }
    
    // ========== 主轴 ==========
    // 如果主轴用继电器使能：
    void spindleEnable();
    void spindleDisable();
    // 如果主轴用 PWM 调速：
    // void spindleSetSpeed(int pwm);  // TBD
    
    // ========== 风扇 ==========
    #ifdef PIN_FAN
    void fanOn();
    void fanOff();
    bool isFanOn() const { return _fanOn; }
    #endif
    
    // ========== 所有断电 ==========
    void allOff();

private:
    bool _pumpOn;
    bool _spindleOn;
    #ifdef PIN_FAN
    bool _fanOn;
    #endif
    
    // 根据实际继电器模块的触发极性调整
    // 常见：低电平触发（connect jumper to LOW）
    const bool _relayActiveLow = true;
};

#endif // PERIPHERALS_H
