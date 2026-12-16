/*
 * SG90 舵机角度校准工具 —— 用来找出旋转门闩的"上锁角 / 开锁角"
 * ------------------------------------------------------------
 * 舵机接线（只接舵机即可，不用键盘/LED/蜂鸣器）：
 *   信号(橙/黄) -> GPIO33
 *   V+(红)      -> 外部 5V 电源正极
 *   GND(棕)     -> 外部 5V 电源负极，并与 ESP32 的 GND 共地
 *
 * 用法：烧录后打开串口监视器 115200，输入 0~180 的数字并回车，
 *       舵机转到该角度。例如输入 15 观察门闩是否卡住，输入 105 看是否让开。
 *       找到合适角度后，把这两个数填回主程序的：
 *         SERVO_LOCK_ANGLE   上锁角
 *         SERVO_UNLOCK_ANGLE 开锁角
 * ------------------------------------------------------------
 */

#include <Arduino.h>
#if __has_include(<esp32-hal.h>)
  #include <esp32-hal.h>
#endif
#ifndef ESP_ARDUINO_VERSION_MAJOR
  #define ESP_ARDUINO_VERSION_MAJOR 2
#endif

#define PIN_SERVO         33
#define SERVO_US_MIN      500
#define SERVO_US_MAX      2400
#define SERVO_PWM_FREQ    50
#define SERVO_PWM_RES     14
#define SERVO_PWM_CHANNEL 7

static uint32_t usToDuty(uint16_t us) {
  return (uint32_t)us * ((1UL << SERVO_PWM_RES) - 1UL) / 20000UL;
}

static void servoWriteUs(uint16_t us) {
  uint32_t duty = usToDuty(us);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_SERVO, duty);
#else
  ledcWrite(SERVO_PWM_CHANNEL, duty);
#endif
}

static void servoWriteAngle(int angle) {
  if (angle < 0) angle = 0;
  if (angle > 180) angle = 180;
  uint16_t us = SERVO_US_MIN +
                (uint16_t)((uint32_t)angle * (SERVO_US_MAX - SERVO_US_MIN) / 180UL);
  servoWriteUs(us);
}

void setup() {
  Serial.begin(115200);
  delay(50);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_SERVO, SERVO_PWM_FREQ, SERVO_PWM_RES);
#else
  ledcSetup(SERVO_PWM_CHANNEL, SERVO_PWM_FREQ, SERVO_PWM_RES);
  ledcAttachPin(PIN_SERVO, SERVO_PWM_CHANNEL);
#endif
  servoWriteAngle(90);            // 安全中立位
  Serial.println(F("=== 舵机角度校准 ==="));
  Serial.println(F("输入 0~180 的角度并回车，舵机转到该角度"));
  Serial.println(F("例：15 = 上锁位，105 = 开锁位（按你的机构实际观察）"));
  Serial.println(F("当前：90°（中立位）"));
}

void loop() {
  if (Serial.available() > 0) {
    int angle = Serial.parseInt();
    while (Serial.available() > 0) Serial.read();   // 清掉换行等残留
    if (angle < 0 || angle > 180) {
      Serial.println(F("[ERR] 请输入 0~180 之间的角度"));
      return;
    }
    servoWriteAngle(angle);
    Serial.printf("[OK] 已转到 %d°  —— 观察门闩位置，记录为上锁角或开锁角\n", angle);
  }
}
