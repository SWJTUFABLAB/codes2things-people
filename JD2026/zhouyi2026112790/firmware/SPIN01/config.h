// ============================================================
//  SPIN-01 多模式旋转玩物
//  编译环境: Arduino IDE 2.x + arduino-esp32 2.0.x / 3.x
//            已在 3.3.3-cn 上编译通过（LOLIN S2 Mini）
//  开发板:   "LOLIN S2 Mini" 或 "ESP32S2 Dev Module"
//            USB CDC On Boot = Enabled
// ============================================================
#pragma once

#define FW_NAME     "SPIN-01"
#define FW_VERSION  "1.0.0"

// ---------------- 机械参数 ----------------
#define STEPS_PER_REV   6400.0f    // 200 整步 x 1/32 微步
#define MICROSTEPS      32

// ---------------- 引脚 (ESP32-S2 Mini) ----------------
// 只接 DRV8825，不接屏幕/传感器/编码器
#define PIN_STEP   3     // STEP
#define PIN_DIR    2     // DIR
#define PIN_EN     9     // EN   低有效
#define PIN_SLP    4     // SLP  必须拉高
#define PIN_RST    5     // RST  必须拉高
#define PIN_M0     6     // M0
#define PIN_M1     7     // M1  全高 = 1/32
#define PIN_M2     8     // M2
#define PIN_BTN    0     // 板载 BOOT 键（低有效）

// 板载 RGB 因批次而异（有的在 18 脚且为 WS2812），默认不驱动。
// 若你的板子是普通 LED，改成 15 或 18 即可。
#define PIN_LED    -1

// ---------------- 运动限制 ----------------
#define MAX_RATE      16000.0f   // steps/s 上限（1/32 微步 = 2.5 rev/s）
#define MIN_RATE      40.0f      // 起步/收尾最低速率，避免除零
#define ACCEL_DEF     9000.0f    // steps/s^2
#define IDLE_OFF_MS   1500       // 静止多久后自动断使能（防 DRV8825 过热）

// ---------------- 网络 ----------------
#define AP_SSID     "SPIN-01"
#define AP_PASS     "spintoy1"
#define MDNS_NAME   "spin01"
