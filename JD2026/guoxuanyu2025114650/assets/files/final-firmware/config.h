#pragma once
#include <Arduino.h>

namespace Config {
constexpr char VERSION[] = "1.2.0-a4988-4servo";
constexpr char DRIVER[] = "A4988-compatible";
constexpr char AP_SSID[] = "RobotArm-S2Mini";
constexpr char AP_PASSWORD[] = "ArmS2-2026";
// Four SG90 servos. Index order is also the /api/servo id and web-slider order:
// 0 = 大臂 (shoulder), 1 = 中臂 (mid arm), 2 = 小臂 (forearm), 3 = 爪子 (gripper).
// GPIO17 is free on the LOLIN S2 Mini and avoids the onboard LED on GPIO15.
constexpr uint8_t SERVO_COUNT = 4;
constexpr uint8_t SERVO_PINS[SERVO_COUNT] = {4, 5, 6, 17};
constexpr uint8_t DHT_PIN = 7;
constexpr uint8_t OLED_SDA[2] = {8, 10};
constexpr uint8_t OLED_SCL[2] = {9, 11};
constexpr uint8_t STEP_PIN = 12;
constexpr uint8_t DIR_PIN = 13;
constexpr uint8_t ENABLE_PIN = 14; // ENABLE active LOW; external 10k pull-up to 3V3
// New carrier: VDD, RESET and SLEEP -> 3V3, VMOT -> external 12V.
// MS1/MS2/MS3 -> GND. Confirm module chip marking before applying power.
constexpr uint32_t DIR_SETUP_TICKS = 60; // 3 ms at 50 us/tick

// Conservative electrical range. Establish mechanical limits before loading.
// Each joint can be limited independently after mechanical calibration.
constexpr int SERVO_MIN[SERVO_COUNT] = {20, 20, 20, 20};
constexpr int SERVO_MAX[SERVO_COUNT] = {160, 160, 160, 160};
constexpr int SERVO_START[SERVO_COUNT] = {90, 90, 90, 90};
constexpr uint32_t SERVO_MIN_US = 1000;
constexpr uint32_t SERVO_MAX_US = 2000;
constexpr uint8_t SERVO_RESOLUTION = 14;
constexpr uint32_t SERVO_INTERVAL_MS = 20; // 1 degree / 20 ms

// MS1/MS2/MS3 all GND = full step. Counts are commands, not measured position.
// Zero is the position at boot / manually marked zero; no home switch exists.
constexpr int BASE_MIN = -100;
constexpr int BASE_MAX = 100;
constexpr int BASE_MIN_SPEED = 20;
constexpr int BASE_MAX_SPEED = 300;
constexpr int BASE_DEFAULT_SPEED = 20;
constexpr int BASE_ACCELERATION = 160; // steps/s^2
constexpr uint32_t TIMER_US = 50; // STEP high/low >=50 us; A4988 requires >=1 us
constexpr uint32_t HEARTBEAT_TIMEOUT_MS = 3000;
constexpr uint32_t SENSOR_INTERVAL_MS = 2500;
constexpr uint32_t SENSOR_STALE_MS = 15000;
}
