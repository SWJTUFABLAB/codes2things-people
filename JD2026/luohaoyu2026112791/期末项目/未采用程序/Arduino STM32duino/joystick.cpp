/*
 * joystick.cpp - 摇杆实现
 */

#include "joystick.h"

Joystick::Joystick(Axis& x, Axis& y, Axis& z, Axis& theta)
    : _x(x), _y(y), _z(z), _theta(theta),
      _selectedAxis(SEL_X),
      _xCenter(2048), _yCenter(2048),
      _lastBtnPress(0), _lastJogTime(0) {}

void Joystick::init() {
    pinMode(PIN_JOY_X, INPUT_ANALOG);
    pinMode(PIN_JOY_Y, INPUT_ANALOG);
    pinMode(PIN_JOY_BTN, INPUT_PULLUP);
    
    // 上电自检：让用户保持摇杆居中
    Serial.println(F("[JOY] 保持摇杆居中..."));
    _calibrateCenter();
    Serial.print(F("[JOY] 中心值 X="));
    Serial.print(_xCenter);
    Serial.print(F(" Y="));
    Serial.println(_yCenter);
    Serial.println(F("[JOY] 摇杆就绪。按钮切换轴：X → Y → Z → θ"));
}

void Joystick::_calibrateCenter() {
    // 多次采样取平均
    long sumX = 0, sumY = 0;
    for (int i = 0; i < 50; i++) {
        sumX += analogRead(PIN_JOY_X);
        sumY += analogRead(PIN_JOY_Y);
        delay(2);
    }
    _xCenter = sumX / 50;
    _yCenter = sumY / 50;
}

int Joystick::readXRaw() { return analogRead(PIN_JOY_X); }
int Joystick::readYRaw() { return analogRead(PIN_JOY_Y); }

bool Joystick::readButton() {
    return digitalRead(PIN_JOY_BTN) == LOW;  // 按下时 LOW
}

void Joystick::update() {
    // 1. 处理按钮：切换控制轴
    if (readButton()) {
        if (millis() - _lastBtnPress > _btnDebounceMs) {
            _lastBtnPress = millis();
            _selectedAxis = (SelectedAxis)((_selectedAxis + 1) % 4);
            Serial.print(F("[JOY] 选择轴: "));
            switch (_selectedAxis) {
                case SEL_X: Serial.println("X"); break;
                case SEL_Y: Serial.println("Y"); break;
                case SEL_Z: Serial.println("Z"); break;
                case SEL_THETA: Serial.println("θ"); break;
            }
        }
        return;  // 按下时不点动
    }
    
    // 2. 节流
    if (millis() - _lastJogTime < _jogIntervalMs) return;
    
    // 3. 读取偏移
    int xDelta = analogRead(PIN_JOY_X) - _xCenter;
    int yDelta = analogRead(PIN_JOY_Y) - _yCenter;
    
    // 4. 判断方向（超死区才触发）
    int dir = 0;
    long stepSize = _jogStepSlow;
    
    // 用 X 轴控制方向（左右推 = 正/负）
    if (abs(xDelta) > _deadzone) {
        dir = (xDelta > 0) ? 1 : -1;
        // 越用力越快
        if (abs(xDelta) > _deadzone * 3) stepSize = _jogStepFast;
    }
    // 也可用 Y 轴做第二个方向，这里简化只用 X
    
    if (dir != 0) {
        _lastJogTime = millis();
        
        // 把方向映射到当前选中的轴
        Axis* target = nullptr;
        unsigned long delayUs = JOG_DELAY_US_SLOW;
        
        switch (_selectedAxis) {
            case SEL_X: target = &_x; delayUs = JOG_DELAY_US_SLOW; break;
            case SEL_Y: target = &_y; delayUs = JOG_DELAY_US_SLOW; break;
            case SEL_Z: target = &_z; delayUs = JOG_DELAY_US_SLOW; break;
            case SEL_THETA: target = &_theta; delayUs = HOMING_DELAY_US_THETA; break;
        }
        
        if (target) {
            // 点动移动（阻塞，但步长很小，不影响）
            target->moveSteps(dir * stepSize, delayUs);
        }
    }
}
