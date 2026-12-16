// ============================================================
//  config.h  —  小纸壳机器人（手跟随版）引脚与调参
//  引脚严格对照接线图（wiring/pinmap.md，已像素级核对）
//  ESP32-C3 SuperMini + 双 SG90 + 双红外 + OLED + TTP223 + 18650电源模块
//  + 2×SG90 + OLED 0.96 + TTP223 + 左/右红外避障 + 18650电源模块
// ============================================================
#pragma once

// ---------------- 引脚（不要乱改，必须和接线一致） ----------------
#define PIN_SERVO_PAN    5    // SG90 水平舵机 信号
#define PIN_SERVO_TILT   6    // SG90 俯仰舵机 信号
#define PIN_I2C_SCL      1    // OLED SCL
#define PIN_I2C_SDA      0    // OLED SDA
#define PIN_TOUCH        2    // TTP223 OUT（注意 GPIO2 是 strapping 脚）
#define PIN_IR_LEFT      4    // 左红外避障 OUT
#define PIN_IR_RIGHT     3    // 右红外避障 OUT

// ---------------- 电平 / 方向（装反了就改这里，不用改代码） ----------------
#define IR_ACTIVE_LEVEL     LOW    // 红外避障模块：检测到手时输出低电平；实测相反改成 HIGH
#define TOUCH_ACTIVE_LEVEL  HIGH   // TTP223：摸到输出高电平
#define PAN_ANGLE_INVERT    0      // 水平舵机角度反向
#define TILT_ANGLE_INVERT   0      // 俯仰舵机角度反向
#define PAN_TURN_LEFT_SIGN  (+1)   // 左边红外看到手时，水平舵机角度往哪边走（装反改 -1）

// ---------------- 舵机角度范围（先保守，避免堵转烧舵机） ----------------
#define PAN_MIN_DEG        15
#define PAN_MAX_DEG        165
#define PAN_CENTER_DEG     90
#define TILT_MIN_DEG       35
#define TILT_MAX_DEG       145
#define TILT_CENTER_DEG    95
#define TILT_LOOK_DEG      110      // 双手都在前方时"抬头看手"
#define SERVO_SPEED_DEG_S  3.7f    // 舵机平滑移动速度（度/秒，调试后放慢到约 3.7°/秒）
#define SERVO_UPDATE_MS    12       // 舵机更新周期

// ---------------- 跟随参数 ----------------
#define CTRL_TICK_MS       12       // 主控制周期
#define OLED_UPDATE_MS     90       // 表情刷新周期（I2C 较慢，别太快）
#define PAN_RATE_DEG_S     3.7f   // 跟随时云台转速（度/秒，调试后放慢到约 3.7°/秒）
#define IR_DEBOUNCE_MS     35       // 红外去抖
#define LOST_TIMEOUT_MS    650      // 丢手多久后开始找
#define SEARCH_TIMEOUT_MS  7000     // 找多久放弃回中间
#define SEARCH_SWEEP_DEG   42       // 找手时左右摆幅
#define SEARCH_SWEEP_HZ    0.28f    // 找手摆动频率
#define SLEEP_AFTER_MS     45000UL  // 多久没人理进入睡觉
#define PET_DURATION_MS    1600     // 摸头卖萌时长
#define TOUCH_TAP_MIN_MS   30
#define TOUCH_TAP_MAX_MS   450
#define TOUCH_LONG_MS      1500     // 长按进入模块自检

// ---------------- 串口 ----------------
#define SERIAL_BAUD        115200

// ---------------- 自检步骤时间 ----------------
#define ST_OLED_MS    1400
#define ST_IR_MS      5000
#define ST_SERVO_MS   5000
#define ST_TOUCH_MS   4000

