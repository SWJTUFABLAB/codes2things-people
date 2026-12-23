/*
 * WaferScriber.ino - 晶圆划片机主程序
 * 
 * 硬件：STM32F103C8T6 (Blue Pill)
 * 框架：Arduino STM32duino (Generic STM32F1 series)
 * 
 * 功能：
 *   - X / Y / Z / θ 四轴步进控制
 *   - 回零程序
 *   - 自动网格切割（十字槽）
 *   - 水泵 / 主轴控制
 *   - 串口 G-code 调试接口
 *   - 急停保护
 * 
 * 接线详见 config.h
 * 
 * 上传方式：STM32CubeProgrammer (SWD) 或 ST-Link Utility
 */

#include <Arduino.h>

// ========== 模块引入 ==========
#include "config.h"
#include "stepper.h"
#include "axis.h"
#include "peripherals.h"
#include "cutting.h"
#include "serial_cmd.h"

// ========== 全局对象 ==========

// 步进电机（每个一个 STEPPER + DIR 引脚）
Stepper stepperX(PIN_X_STEP, PIN_X_DIR);
Stepper stepperY(PIN_Y_STEP, PIN_Y_DIR);
Stepper stepperZ(PIN_Z_STEP, PIN_Z_DIR);
Stepper stepperTheta(PIN_THETA_STEP, PIN_THETA_DIR);

// 轴控制
// 方向极性：如果实际方向和期望相反，在这里改 true/false
Axis axisX(AXIS_X, stepperX, PIN_X_HOME, true);
Axis axisY(AXIS_Y, stepperY, PIN_Y_HOME, true);
Axis axisZ(AXIS_Z, stepperZ, PIN_Z_HOME, true);
Axis axisTheta(AXIS_THETA, stepperTheta, PIN_THETA_HOME, true);

// 外设
Peripherals periph;

// 切割程序
Cutting cutter(axisX, axisY, axisZ, axisTheta);

// 串口命令
SerialCmd serialCmd(axisX, axisY, axisZ, axisTheta, cutter, periph);

// ========== 初始化 ==========

void setup() {
    // PC13 板载 LED 作心跳
    pinMode(PC13, OUTPUT);
    digitalWrite(PC13, HIGH);  // 先灭
    
    Serial.begin(115200);
    delay(200);
    
    Serial.println();
    Serial.println(F("=============================================="));
    Serial.println(F("  Wafer Scriber  v1.0"));
    Serial.println(F("  STM32F103C8T6 · 4轴湿切 · 手动上下料"));
    Serial.println(F("=============================================="));
    
    // 1. 初始化步进驱动器使能引脚
    Stepper::setAllEnabled(true);
    Serial.println(F("[OK] 步进驱动器已使能"));
    
    // 2. 初始化各轴（步进 + 限位）
    axisX.init();
    axisY.init();
    axisZ.init();
    axisTheta.init();
    Serial.println(F("[OK] 各轴已初始化"));
    
    // 3. 初始化外设
    periph.init();
    Serial.println(F("[OK] 外设已初始化（水泵/主轴 OFF）"));
    
    // 4. 初始化切割程序
    cutter.init();
    
    // 5. 初始化串口命令
    serialCmd.init();
    
    // 6. 自检：打印限位状态
    Serial.println();
    Serial.println(F("--- 开机自检 ---"));
    Serial.print(F("X限位=")); Serial.println(axisX.isLimitPressed());
    Serial.print(F("Y限位=")); Serial.println(axisY.isLimitPressed());
    Serial.print(F("Z限位=")); Serial.println(axisZ.isLimitPressed());
    Serial.print(F("θ限位=")); Serial.println(axisTheta.isLimitPressed());
    Serial.println(F("----------------"));
    Serial.println();
    Serial.println(F("建议先输入 H 执行回零"));
    Serial.println();
    
    // 注意：setup() 中不自动回零
    // 原因：首次上电可能没装工件，先让用户确认
    // 而且回零前必须确保 Z 方向正确，避免撞刀
}

// ========== 主循环 ==========

void loop() {
    // 1. 处理串口命令
    serialCmd.poll();
    
    // 2. 心跳 LED（500ms 闪烁）
    static unsigned long lastBlink = 0;
    if (millis() - lastBlink > 500) {
        digitalWrite(PC13, !digitalRead(PC13));
        lastBlink = millis();
    }
    
    // 3. 检测急停标志
    if (Axis::g_estopFlag) {
        // 急停已触发，loop 中持续确保所有输出关闭
        periph.allOff();
        Stepper::setAllEnabled(false);
        digitalWrite(PC13, LOW);  // 常亮 = 故障指示
        return;
    }
}
