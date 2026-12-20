/*
 * peripherals.h - 外设控制（简化 XY 版）
 * 水泵继电器（GPIO39）+ B3040M 空转 PWM（GPIO9/11，可选）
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

    // ---- B3040M 空转（PWM 调速）----
    void spindleEnable();
    void spindleDisable();
    void spindleSetDuty(uint8_t duty);
    uint8_t spindleDuty() const { return _bldDuty; }
    void spindleSetDir(bool forward);
    bool isSpindleOn() const { return _spindleOn; }

    void allOff();

private:
    bool _pumpOn;
    bool _spindleOn;
    uint8_t _bldDuty;
    bool _bldInit;

    const bool _relayActiveLow = true;

    void _bldWrite(uint8_t duty);
};

#endif // PERIPHERALS_H
