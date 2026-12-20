/*
 * peripherals.cpp - 外设控制实现（简化 XY 版）
 * 水泵：GPIO39 继电器；B3040M：GPIO9 LEDC PWM + GPIO11 DIR。
 * 兼容 ESP32 core 2.x / 3.x 两套 LEDC API。
 */

#include "peripherals.h"

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #define BLDC_LEDC_NEW_API 1
#else
  #define BLDC_LEDC_NEW_API 0
#endif

#ifndef BLDC_LEDC_CH
  #define BLDC_LEDC_CH 0
#endif

Peripherals::Peripherals()
    : _pumpOn(false), _spindleOn(false), _bldDuty(0), _bldInit(false) {}

void Peripherals::init() {
    if (PIN_PUMP >= 0) {
        pinMode(PIN_PUMP, OUTPUT);
        digitalWrite(PIN_PUMP, _relayActiveLow ? HIGH : LOW);   // 默认关
    }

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

    if (PIN_BLDC_BRAK >= 0) {
        pinMode(PIN_BLDC_BRAK, OUTPUT);
        digitalWrite(PIN_BLDC_BRAK, LOW);
    }
}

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

void Peripherals::allOff() {
    pumpOff();
    spindleDisable();
}
