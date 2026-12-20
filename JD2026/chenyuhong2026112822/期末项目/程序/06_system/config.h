#pragma once

// ============================================================
//  06_system · SpinCoat Mini 最终控制程序（ESP32-S2 Mini）
//  2026-12-19 晚 · 依据最新 5 键 + 1.8" ST7735 + 急停分压检测
// ============================================================

// ---------------- 功能开关 ----------------
#define FEATURE_TFT      1
#define FEATURE_BUZZER   1

// ---------------- 屏幕 ----------------
#define TFT_TAB          1     // 1=BLACKTAB, 2=REDTAB, 3=GREENTAB（03_tft_test 用 BLACKTAB）
#define TFT_ROTATION     3     // 3 = 横屏 160x128（与 03/04 测试一致）

#ifndef TFT_WIRING
#define TFT_WIRING       0     // 0=03/04 测试接线 SCK9/MOSI10/CS12/DC11（默认）
#endif                         // 1=最终接线表 CS9/DC10/SDA11/SCL12
#if TFT_WIRING == 0
#define PIN_TFT_SCK      9
#define PIN_TFT_MOSI     10
#define PIN_TFT_CS       12
#define PIN_TFT_DC       11
#elif TFT_WIRING == 1
#define PIN_TFT_SCK      12
#define PIN_TFT_MOSI     11
#define PIN_TFT_CS       9
#define PIN_TFT_DC       10
#else
#error "TFT_WIRING 只能是 0 或 1"
#endif
#define PIN_TFT_MISO     -1
#define PIN_TFT_RST      -1    // 屏 RES 接板子 EN

// ---------------- 输入 ----------------
#define PIN_KEY_UP       1
#define PIN_KEY_DOWN     2
#define PIN_KEY_LEFT     3
#define PIN_KEY_RIGHT    17
#define PIN_KEY_OK       18
#define PIN_POT          4

// ---------------- 主轴 B3040M ----------------
#define PIN_MOTOR_PWM    5
#define PIN_MOTOR_DIR    6
#define PIN_MOTOR_FG     7
#define MOTOR_PWM_FREQ   20000
#define MOTOR_PWM_BITS   10
#define MOTOR_PWM_MAX    1023
#define MOTOR_PWM_INVERTED 0
#define MOTOR_DIR_LEVEL  HIGH
#define MOTOR_RPM_AT_FULL 3600.0f
#define MOTOR_USE_FEEDFORWARD 1
#define MOTOR_PWM_MIN    30
#define MOTOR_RAMP_RPM_PER_SEC 1600.0f

// 40% 起步 300 ms，避开 B3040M 低速死区
#define MOTOR_KICK_ENABLE 1
#define MOTOR_KICK_DUTY   409
#define MOTOR_KICK_MS     300

#define MOTOR_PID_KP      0.20f
#define MOTOR_PID_KI      0.04f
#define MOTOR_PID_KD      0.0f
#define MOTOR_PID_I_LIMIT 3000.0f

// ---------------- 测速：FG ----------------
#define SPEED_SOURCE     1
#define SPEED_WINDOW_MS  100
#define FG_PPR           1     // 手转 10 圈标定后改这里
#define FG_TIMEOUT_US    500000UL
#define FEATURE_FG       1
#define FEATURE_ENCODER  0
#define PIN_ENC_A        17    // 仅旧方案占位；本版 17/18 已经给按键
#define PIN_ENC_B        18
#define ENCODER_PPR      1024

// ---------------- 蜂鸣器 ----------------
#define PIN_BUZZER       21
// 最终接线：JQC3F 继电器跳线 L（低电平触发），GPIO21 低 = 响。
// 如果现场改用 S8050/高电平触发继电器，把这里改成 1。
#ifndef BUZZER_ACTIVE_HIGH
#define BUZZER_ACTIVE_HIGH 0
#endif

// ---------------- 急停分压检测 ----------------
// 100k：电机 12V 节点（急停之后）→ GPIO14；33k：GPIO14 → GND
// 12V 时约 2.98V = HIGH；急停按下电机节点 0V = LOW。
// 如果还没有接分压，把 HAS_ESTOP 改成 0，否则 GPIO14 悬空可能误报。
#define HAS_ESTOP        1
#define PIN_ESTOP        14
#define ESTOP_ACTIVE_LOW 1
#define ESTOP_DEBOUNCE_MS 20

// ---------------- 参数 ----------------
#define DEFAULT_P1_RPM   500
#define DEFAULT_P2_RPM   1200
#define DEFAULT_T1_SEC   5
#define DEFAULT_T2_SEC   15
#define RPM_SETTING_MAX  1500
#define RPM_SETTING_STEP 50
#define TIME_SETTING_MAX 60
#define POT_MAX_RPM      1500
#define POT_DEADBAND_ADC 30
#define DEFAULT_AUTO_MODE 0    // 0=MANUAL（电位器）；1=AUTO（两段速）

#define INPUT_DEBOUNCE_MS 30
#define CTRL_PERIOD_MS   20
#define UI_PERIOD_MS     200
#define LOG_PERIOD_MS    100
#define SERIAL_BAUD      115200
