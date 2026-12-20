/*
 * joystick.cpp - 摇杆实现（ESP32-S2 版）
 */

#include "joystick.h"

// ADC 11dB 衰减（量程约 0–3.3V）；ADC_11db 在 ESP32 core 2.x/3.x 均可用
#define JOY_ADC_ATTEN   ADC_11db

Joystick::Joystick(Axis& x, Axis& y, Axis& z, Axis& theta)
    : _x(x), _y(y), _z(z), _theta(theta),
      _selectedAxis(SEL_X),
      _xCenter(4096), _yCenter(4096),
      _lastBtnPress(0), _lastJogTime(0) {}

void Joystick::init() {
    // 13-bit 分辨率（0–8191）
    analogReadResolution(13);

    // 11dB 衰减：量程覆盖 0–3.3V
    analogSetPinAttenuation(PIN_JOY_X, JOY_ADC_ATTEN);
    analogSetPinAttenuation(PIN_JOY_Y, JOY_ADC_ATTEN);

    pinMode(PIN_JOY_BTN, INPUT_PULLUP);

    Serial.println(F("[JOY] 保持摇杆居中 1 秒后自动校准..."));
    delay(1000);
    _calibrateCenter();

    Serial.print(F("[JOY] 中心值 X="));
    Serial.print(_xCenter);
    Serial.print(F(" Y="));
    Serial.println(_yCenter);
    Serial.println(F("[JOY] 按钮切换轴：X → Y → Z → θ"));
}

void Joystick::_calibrateCenter() {
    long sumX = 0, sumY = 0;
    const int n = 64;
    for (int i = 0; i < n; i++) {
        sumX += analogRead(PIN_JOY_X);
        sumY += analogRead(PIN_JOY_Y);
        delay(2);
    }
    _xCenter = sumX / n;
    _yCenter = sumY / n;
}

int Joystick::readXRaw() { return analogRead(PIN_JOY_X); }
int Joystick::readYRaw() { return analogRead(PIN_JOY_Y); }

bool Joystick::readButton() {
    return digitalRead(PIN_JOY_BTN) == LOW;
}

void Joystick::update() {
    // 1. 按钮：切换控制轴
    if (readButton()) {
        if (millis() - _lastBtnPress > _btnDebounceMs) {
            _lastBtnPress = millis();
            _selectedAxis = (SelectedAxis)((_selectedAxis + 1) % 4);
            Serial.print(F("[JOY] 选择轴: "));
            switch (_selectedAxis) {
                case SEL_X:     Serial.println("X"); break;
                case SEL_Y:     Serial.println("Y"); break;
                case SEL_Z:     Serial.println("Z"); break;
                case SEL_THETA: Serial.println("θ"); break;
            }
        }
        return;
    }

    // 2. 节流
    if (millis() - _lastJogTime < _jogIntervalMs) return;

    // 3. 读取偏移
    int xDelta = analogRead(PIN_JOY_X) - _xCenter;
    int yDelta = analogRead(PIN_JOY_Y) - _yCenter;

    // 4. 判定方向（用偏移较大的一路）
    int dir = 0;
    long stepSize = _jogStepSlow;

    if (abs(xDelta) > _deadzone) {
        dir = (xDelta > 0) ? 1 : -1;
        if (abs(xDelta) > _deadzone * 3) stepSize = _jogStepFast;
    } else if (abs(yDelta) > _deadzone) {
        dir = (yDelta > 0) ? 1 : -1;
        if (abs(yDelta) > _deadzone * 3) stepSize = _jogStepFast;
    }

    if (dir == 0) return;

    _lastJogTime = millis();

    switch (_selectedAxis) {
        case SEL_X:     _x.moveSteps(dir * stepSize, JOG_DELAY_US_SLOW); break;
        case SEL_Y:     _y.moveSteps(dir * stepSize, JOG_DELAY_US_SLOW); break;
        case SEL_Z:     _z.moveSteps(dir * stepSize, JOG_DELAY_US_SLOW); break;
        case SEL_THETA: _theta.moveSteps(dir * stepSize, HOMING_DELAY_US_THETA); break;
    }
}
