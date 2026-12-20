/*
 * WaferScriber_S2_simple.ino - 晶圆划片机【简化 XY 版】主程序
 *
 * 硬件：LOLIN S2 Mini（WEMOS S2 Mini 同板，引脚一致）
 * 范围：只做 X、Y 两轴；Z 固定、手动上料、无 θ、无烘干。
 * 能力边界：42 步进只带动 X/Y 平台（不是切割主轴）；本版演示两轴轨迹，
 *           最推荐固定高度夹记号笔在纸上画方框。不要对外称“能切晶圆”。
 *
 * 框架：Espressif Arduino ESP32 Core 2.x / 3.x
 * 开发板：Tools → Board → "LOLIN S2 Mini"
 * 关键：USB CDC On Boot 保持 Enabled（默认）
 *
 * 引脚详见 config.h
 */

#include <Arduino.h>
#include "esp_task_wdt.h"

#include "config.h"
#include "stepper.h"
#include "axis.h"
#include "peripherals.h"
#include "square.h"
#include "serial_cmd.h"

// ============================================================================
// 全局对象
// ============================================================================
Stepper stepperX(PIN_X_STEP, PIN_X_DIR);
Stepper stepperY(PIN_Y_STEP, PIN_Y_DIR);

// 若某轴方向与期望相反，把最后一个参数改 false
Axis axisX(AXIS_X, stepperX, PIN_X_HOME, true);
Axis axisY(AXIS_Y, stepperY, PIN_Y_HOME, true);

Peripherals periph;
Square square(axisX, axisY);
SerialCmd serialCmd(axisX, axisY, square, periph);

// ============================================================================
// setup
// ============================================================================
void setup() {
    // 0. 状态 LED
    pinMode(PIN_STATUS_LED, OUTPUT);
    digitalWrite(PIN_STATUS_LED, LOW);

    // 1. 关闭 loopTask 看门狗（长时间阻塞画框）
    disableLoopWDT();

    // 2. 串口（USB CDC，打印 banner）
    serialCmd.init();

    // 3. 使能步进驱动器
    Stepper::setAllEnabled(true);
    Serial.println(F("[OK] 步进驱动器已使能"));

    // 4. 两轴初始化 + 回零方向
    axisX.init();
    axisY.init();
    axisX.setHomeDirection(HOME_DIR_X);
    axisY.setHomeDirection(HOME_DIR_Y);
    Serial.print(F("[OK] 运动换算: "));
    Serial.print(STEPS_PER_MM_LINEAR, 2);
    Serial.println(F(" 步/mm"));
    Serial.print(F("[OK] 坐标单位 1 = "));
    Serial.print(TRACK_UNIT_MM, 1);
    Serial.println(F(" mm，G0/G1 使用归一化坐标 0~1"));

    // 5. 外设默认关闭
    periph.init();

    // 6. 方框模块
    square.init();

    // 7. 开机自检
    Serial.println();
    Serial.println(F("--- 开机自检 ---"));
    Serial.print(F("X限位=")); Serial.println(axisX.isLimitPressed());
    Serial.print(F("Y限位=")); Serial.println(axisY.isLimitPressed());
    Serial.println(F("----------------"));
    Serial.println(F("就绪。建议先 JOG 空跑确认方向，再 SQUARE 画方框"));
    Serial.println();
}

// ============================================================================
// loop
// ============================================================================
void loop() {
    serialCmd.poll();

    // 状态 LED 心跳（500 ms）
    static unsigned long lastBlink = 0;
    static bool ledOn = false;
    if (millis() - lastBlink > 500) {
        lastBlink = millis();
        ledOn = !ledOn;
        digitalWrite(PIN_STATUS_LED, ledOn ? HIGH : LOW);
    }

    // 急停：锁死外设与步进，LED 常亮
    if (Axis::g_estopFlag) {
        periph.allOff();
        Stepper::setAllEnabled(false);
        digitalWrite(PIN_STATUS_LED, HIGH);
        delay(10);
        return;
    }

    delay(1);
}
