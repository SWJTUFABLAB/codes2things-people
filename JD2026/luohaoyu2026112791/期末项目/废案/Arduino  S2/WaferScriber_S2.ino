/*
 * WaferScriber_S2.ino - 晶圆划片机主程序（LOLIN S2 Mini / ESP32-S2 版）
 *
 * 硬件：LOLIN S2 Mini（WEMOS S2 Mini 为同一块板，引脚一致）
 * 框架：Espressif Arduino ESP32 Core 2.x
 * 开发板：Tools → Board → "LOLIN S2 Mini"（无此项时选 "ESP32S2 Dev Module"）
 * 上传：板载原生 USB-C（免 ST-Link / USB-TTL）
 * 关键：Tools → USB CDC On Boot → Enabled
 *
 * 功能：
 *   - X / Y / Z / θ 四轴步进控制（DRV8825 ×4，引脚按 LOLIN S2 Mini 手册）
 *   - 安全回零（Z → θ → X → Y）+ 移动时限位急停
 *   - 自动网格切割路径（仅用于软质代工件；须装护罩/金属夹紧件）
 *   - 水泵继电器（GPIO39）
 *   - B3040M 无刷电机 LEDC 调速（PWM=GPIO9 / DIR=GPIO11）
 *   - USB CDC 串口 G-code 调试
 *   - 急停保护 + ESP32 看门狗管理
 *
 * 注意：本版 B3040M 是 12 V 小泵无刷电机，不是切割主轴，只做空转/调速演示，
 *       禁止用它装 1.5 mm 切割片切料。
 *
 * 引脚详见 config.h
 */

#include <Arduino.h>
#include "esp_task_wdt.h"

#include "config.h"
#include "stepper.h"
#include "axis.h"
#include "peripherals.h"
#include "cutting.h"
#include "serial_cmd.h"
#if ENABLE_JOYSTICK
  #include "joystick.h"
#endif

// ============================================================================
// 全局对象
// ============================================================================
Stepper stepperX(PIN_X_STEP, PIN_X_DIR);
Stepper stepperY(PIN_Y_STEP, PIN_Y_DIR);
Stepper stepperZ(PIN_Z_STEP, PIN_Z_DIR);
Stepper stepperTheta(PIN_THETA_STEP, PIN_THETA_DIR);

// 若某轴实际方向与期望相反，把对应构造函数的最后一个参数改为 false
Axis axisX(AXIS_X, stepperX, PIN_X_HOME, true);
Axis axisY(AXIS_Y, stepperY, PIN_Y_HOME, true);
Axis axisZ(AXIS_Z, stepperZ, PIN_Z_HOME, true);
Axis axisTheta(AXIS_THETA, stepperTheta, PIN_THETA_HOME, true);

Peripherals periph;
Cutting cutter(axisX, axisY, axisZ, axisTheta);
SerialCmd serialCmd(axisX, axisY, axisZ, axisTheta, cutter, periph);

#if ENABLE_JOYSTICK
Joystick joystick(axisX, axisY, axisZ, axisTheta);
#endif

// ============================================================================
// setup
// ============================================================================
void setup() {
    // 0. 状态 LED
    pinMode(PIN_STATUS_LED, OUTPUT);
    digitalWrite(PIN_STATUS_LED, LOW);

    // 1. 关闭 loopTask 的看门狗
    //    切割一次可能连续阻塞数十秒 ~ 数分钟，默认 5 s WDT 会复位。
    //    急停 / 限位 / 超时保护由软件逻辑保证。
    disableLoopWDT();

    // 2. 初始化串口（USB CDC，由 SerialCmd 打印 banner）
    serialCmd.init();

    // 3. 使能步进驱动器
    Stepper::setAllEnabled(true);
    Serial.println(F("[OK] 步进驱动器已使能"));

    // 4. 初始化各轴
    axisX.init();
    axisY.init();
    axisZ.init();
    axisTheta.init();

    // 设定各轴回零方向（同时用于移动时的限位急停判断）
    axisX.setHomeDirection(HOME_DIR_X);
    axisY.setHomeDirection(HOME_DIR_Y);
    axisZ.setHomeDirection(HOME_DIR_Z);
    axisTheta.setHomeDirection(HOME_DIR_THETA);

    Serial.println(F("[OK] 各轴已初始化（回零方向已按 HOME_DIR_* 设定）"));

    // 5. 外设默认关闭
    periph.init();
    Serial.println(F("[OK] 外设初始化（泵/主轴/风扇 全部 OFF）"));

    // 6. 切割模块
    cutter.init();

    // 7. 摇杆（可选）
#if ENABLE_JOYSTICK
    joystick.init();
#endif

    // 8. 开机自检：打印限位状态
    Serial.println();
    Serial.println(F("--- 开机自检 ---"));
    Serial.print(F("X限位=")); Serial.println(axisX.isLimitPressed());
    Serial.print(F("Y限位=")); Serial.println(axisY.isLimitPressed());
    Serial.print(F("Z限位=")); Serial.println(axisZ.isLimitPressed());
    Serial.print(F("θ限位=")); Serial.println(axisTheta.isLimitPressed());
    Serial.println(F("----------------"));
    Serial.println(F("ESP32-S2 就绪。建议先输入 H 回零"));
    Serial.println();
}

// ============================================================================
// loop
// ============================================================================
void loop() {
    // 1. 串口命令
    serialCmd.poll();

    // 2. 摇杆点动（可选）
#if ENABLE_JOYSTICK
    joystick.update();
#endif

    // 3. 状态 LED 心跳（500 ms）
    static unsigned long lastBlink = 0;
    static bool ledOn = false;
    if (millis() - lastBlink > 500) {
        lastBlink = millis();
        ledOn = !ledOn;
        digitalWrite(PIN_STATUS_LED, ledOn ? HIGH : LOW);
    }

    // 4. 急停：持续锁死外设与步进，LED 常亮
    if (Axis::g_estopFlag) {
        periph.allOff();
        Stepper::setAllEnabled(false);
        digitalWrite(PIN_STATUS_LED, HIGH);
        delay(10);
        return;
    }

    // 5. 释放 CPU，避免空转占满
    delay(1);
}
