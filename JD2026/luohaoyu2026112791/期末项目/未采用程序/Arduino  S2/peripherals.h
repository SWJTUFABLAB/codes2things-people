/*
 * peripherals.h - 外设控制（LOLIN S2 Mini 手册版）
 * 水泵（GPIO39 继电器）+ B3040M 无刷电机（GPIO9 LEDC PWM / GPIO11 DIR）
 *
 * 说明：B3040M 是 12 V 小泵无刷电机，不是切割主轴；此处仅做空转调速演示。
 */

#ifndef PERIPHERALS_H
#define PERIPHERALS_H

#include <Arduino.h>
#include "config.h"

class Peripherals {
public:
    Peripherals();

    void init();

    // ---- 水泵（继电器）----
    void pumpOn();
    void pumpOff();
    bool isPumpOn() const { return _pumpOn; }

    // ---- B3040M 无刷电机（PWM 调速）----
    void spindleEnable();                 // 以 BLDC_DUTY_START 起转
    void spindleDisable();                // 停转（占空比 0）
    void spindleSetDuty(uint8_t duty);    // 0–255
    uint8_t spindleDuty() const { return _bldDuty; }
    void spindleSetDir(bool forward);
    bool isSpindleOn() const { return _spindleOn; }

    // ---- 风扇（本版未分配，空操作）----
    void fanOn();
    void fanOff();
    bool isFanOn() const { return _fanOn; }

    void allOff();

private:
    bool _pumpOn;
    bool _spindleOn;
    bool _fanOn;
    uint8_t _bldDuty;     // 当前 PWM 占空比 0–255
    bool _bldInit;        // PWM 是否已初始化

    const bool _relayActiveLow = true;

    void _bldWrite(uint8_t duty);
};

#endif // PERIPHERALS_H
