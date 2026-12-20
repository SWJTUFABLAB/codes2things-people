/*
 * peripherals.cpp - 外设控制实现（LOLIN S2 Mini 手册版）
 *
 * 水泵：GPIO39 继电器（低电平触发，可按模块改 _relayActiveLow）。
 * B3040M：GPIO9 用 LEDC 输出 PWM 调速，GPIO11 设方向。
 *   - ESP32 core 3.x：ledcAttach(pin,freq,res) / ledcWrite(pin,duty)
 *   - ESP32 core 2.x：ledcSetup(ch,...) / ledcAttachPin(pin,ch) / ledcWrite(ch,duty)
 */

#include "peripherals.h"

// LEDC API 版本判断
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #define BLDC_LEDC_NEW_API 1
#else
  #define BLDC_LEDC_NEW_API 0
#endif

// core 2.x 需要一个通道号
#ifndef BLDC_LEDC_CH
  #define BLDC_LEDC_CH 0
#endif

Peripherals::Peripherals()
    : _pumpOn(false), _spindleOn(false), _fanOn(false),
      _bldDuty(0), _bldInit(false) {}

void Peripherals::init() {
    // 水泵继电器
    if (PIN_PUMP >= 0) {
        pinMode(PIN_PUMP, OUTPUT);
        digitalWrite(PIN_PUMP, _relayActiveLow ? HIGH : LOW);   // 默认关
    }

    // B3040M：方向脚 + PWM 初始化
    #if (PIN_BLDC_PWM >= 0)
    pinMode(PIN_BLDC_DIR, OUTPUT);
    digitalWrite(PIN_BLDC_DIR, BLDC_DIR_FORWARD ? HIGH : LOW);
      #if BLDC_LEDC_NEW_API
        ledcAttach(PIN_BLDC_PWM, BLDC_PWM_FREQ_HZ, BLDC_PWM_RES_BITS);
      #else
        ledcSetup(BLDC_LEDC_CH, BLDC_PWM_FREQ_HZ, BLDC_PWM_RES_BITS);
        ledcAttachPin(PIN_BLDC_PWM, BLDC_LEDC_CH);
      #endif
    _bldWrite(0);
    _bldInit = true;
    #endif

    // 可选刹车脚（默认 -1 不驱动）
    if (PIN_BLDC_BRAK >= 0) {
        pinMode(PIN_BLDC_BRAK, OUTPUT);
        digitalWrite(PIN_BLDC_BRAK, LOW);
    }

    // 风扇（本版未分配）
    if (PIN_FAN >= 0) {
        pinMode(PIN_FAN, OUTPUT);
        digitalWrite(PIN_FAN, _relayActiveLow ? HIGH : LOW);
    }
}

// ---------------- B3040M ----------------

void Peripherals::_bldWrite(uint8_t duty) {
    #if (PIN_BLDC_PWM >= 0)
      #if BLDC_LEDC_NEW_API
        ledcWrite(PIN_BLDC_PWM, duty);
      #else
        ledcWrite(BLDC_LEDC_CH, duty);
      #endif
    #endif
    (void)duty;
}

void Peripherals::spindleSetDuty(uint8_t duty) {
    _bldDuty = duty;
    _bldWrite(duty);
    _spindleOn = (duty > 0);
}

void Peripherals::spindleEnable() {
    if (!_bldInit) {
        Serial.println(F("[PERIPH] B3040M PWM 未初始化"));
        return;
    }
    if (_bldDuty == 0) spindleSetDuty(BLDC_DUTY_START);
    _spindleOn = true;
    Serial.print(F("[PERIPH] B3040M 起转 duty="));
    Serial.println(_bldDuty);
}

void Peripherals::spindleDisable() {
    spindleSetDuty(0);
    Serial.println(F("[PERIPH] B3040M 停转"));
}

void Peripherals::spindleSetDir(bool forward) {
    #if (PIN_BLDC_PWM >= 0)
    digitalWrite(PIN_BLDC_DIR, forward ? HIGH : LOW);
    #endif
    (void)forward;
}

// ---------------- 水泵 ----------------

void Peripherals::pumpOn() {
    if (PIN_PUMP >= 0) digitalWrite(PIN_PUMP, _relayActiveLow ? LOW : HIGH);
    _pumpOn = true;
    Serial.println(F("[PERIPH] 水泵 ON"));
}

void Peripherals::pumpOff() {
    if (PIN_PUMP >= 0) digitalWrite(PIN_PUMP, _relayActiveLow ? HIGH : LOW);
    _pumpOn = false;
    Serial.println(F("[PERIPH] 水泵 OFF"));
}

// ---------------- 风扇（空操作） ----------------

void Peripherals::fanOn() {
    if (PIN_FAN < 0) { _fanOn = false; return; }
    digitalWrite(PIN_FAN, _relayActiveLow ? LOW : HIGH);
    _fanOn = true;
}

void Peripherals::fanOff() {
    if (PIN_FAN < 0) { _fanOn = false; return; }
    digitalWrite(PIN_FAN, _relayActiveLow ? HIGH : LOW);
    _fanOn = false;
}

void Peripherals::allOff() {
    pumpOff();
    spindleDisable();
    fanOff();
}
