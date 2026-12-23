/*
 * peripherals.cpp - 外设控制实现
 */

#include "peripherals.h"

Peripherals::Peripherals()
    : _pumpOn(false), _spindleOn(false)
#ifdef PIN_FAN
    , _fanOn(false)
#endif
{}

void Peripherals::init() {
    pinMode(PIN_PUMP, OUTPUT);
    digitalWrite(PIN_PUMP, _relayActiveLow ? HIGH : LOW);  // 默认关闭
    
    pinMode(PIN_SPINDLE_EN, OUTPUT);
    digitalWrite(PIN_SPINDLE_EN, _relayActiveLow ? HIGH : LOW);  // 默认禁用
    
    #ifdef PIN_FAN
    pinMode(PIN_FAN, OUTPUT);
    digitalWrite(PIN_FAN, _relayActiveLow ? HIGH : LOW);
    #endif
}

// ========== 水泵 ==========

void Peripherals::pumpOn() {
    digitalWrite(PIN_PUMP, _relayActiveLow ? LOW : HIGH);
    _pumpOn = true;
    Serial.println(F("[PERIPH] 水泵 ON"));
}

void Peripherals::pumpOff() {
    digitalWrite(PIN_PUMP, _relayActiveLow ? HIGH : LOW);
    _pumpOn = false;
    Serial.println(F("[PERIPH] 水泵 OFF"));
}

// ========== 主轴 ==========

void Peripherals::spindleEnable() {
    digitalWrite(PIN_SPINDLE_EN, _relayActiveLow ? LOW : HIGH);
    _spindleOn = true;
    Serial.println(F("[PERIPH] 主轴 ENABLE"));
}

void Peripherals::spindleDisable() {
    digitalWrite(PIN_SPINDLE_EN, _relayActiveLow ? HIGH : LOW);
    _spindleOn = false;
    Serial.println(F("[PERIPH] 主轴 DISABLE"));
}

// ========== 风扇 ==========

#ifdef PIN_FAN
void Peripherals::fanOn() {
    digitalWrite(PIN_FAN, _relayActiveLow ? LOW : HIGH);
    _fanOn = true;
}

void Peripherals::fanOff() {
    digitalWrite(PIN_FAN, _relayActiveLow ? HIGH : LOW);
    _fanOn = false;
}
#endif

// ========== 全部关闭 ==========

void Peripherals::allOff() {
    pumpOff();
    spindleDisable();
    #ifdef PIN_FAN
    fanOff();
    #endif
}
