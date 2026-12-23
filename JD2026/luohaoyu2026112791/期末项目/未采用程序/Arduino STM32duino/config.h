/*
 * config.h - 晶圆划片机全局配置
 * 
 * 包含：引脚定义、运动参数、限位位置、切割工艺参数
 * 修改此文件即可适配不同硬件布局和工艺需求
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// 硬件版本选择
// ============================================================================
#define STM32_F103_C8T6     // Blue Pill 64K
// #define STM32_F103_C6T6  // Blue Pill 128K（备用）

// ============================================================================
// 引脚定义 - 步进电机驱动器 (DRV8825)
// ============================================================================
// X 轴：刀片左右走刀
#define PIN_X_STEP      PB12
#define PIN_X_DIR       PB13

// Y 轴：滑轨进/退切舱
#define PIN_Y_STEP      PB14
#define PIN_Y_DIR       PB15

// Z 轴：刀头升降
#define PIN_Z_STEP      PA8
#define PIN_Z_DIR       PB9

// θ 轴：工件回转盘
#define PIN_THETA_STEP  PB5
#define PIN_THETA_DIR   PB6

// 四路 DRV8825 使能（低电平有效，四路并在一起）
#define PIN_STEPPER_EN  PB7

// ============================================================================
// 引脚定义 - 限位开关（内部上拉，低电平触发）
// ============================================================================
#define PIN_X_HOME      PB8     // X 回零限位（左端）
#define PIN_Y_HOME      PB10    // Y 回零限位（前端/取放位）
#define PIN_Z_HOME      PB11    // Z 上限位（安全高度）
#define PIN_THETA_HOME  PB1     // θ 0° 限位

// 预留的额外限位（可选）
#define PIN_Z_LOW       -1      // Z 下限（暂未接）
#define PIN_Y_FAR       -1      // Y 远端（暂未接）

// ============================================================================
// 引脚定义 - 外设控制
// ============================================================================
#define PIN_PUMP        PA3     // 水泵继电器 IN
#define PIN_SPINDLE_EN  PA2     // 主轴使能（若用继电器控制）
// #define PIN_FAN       PAx     // 干燥风扇（暂未接）

// ============================================================================
// 引脚定义 - 调试串口
// ============================================================================
// PA9(TX) / PA10(RX) - USB-TTL

// ============================================================================
// 引脚定义 - TFT 显示屏 (SPI1)
// ============================================================================
#define PIN_TFT_SCK     PA5
#define PIN_TFT_MOSI    PA7
#define PIN_TFT_CS      PA4
#define PIN_TFT_DC      PB0
#define PIN_TFT_RST     PA6     // 可选，若屏幕RST接3.3V则忽略

// ============================================================================
// 引脚定义 - 摇杆（ADC）
// ============================================================================
#define PIN_JOY_X       PA0     // 摇杆 X 轴
#define PIN_JOY_Y       PA1     // 摇杆 Y 轴
#define PIN_JOY_BTN     PA2     // 摇杆按下

// ============================================================================
// 运动参数 - 步数换算
// ============================================================================
// 42 步进 1.8° 整步 → 200 步/圈
// 1/16 细分 → 3200 步/圈
#define STEPS_PER_REV_FULL      200
#define STEPS_PER_REV_1_16      3200
#define STEPPER_MICROSTEP       16      // DRV8825 细分设置

// X/Y/Z 轴：GT2 20T 主动轮
// 皮带节距 2mm，20齿 → 40mm/圈
#define GT2_PULLEY_TEETH        20
#define GT2_PITCH_MM            2.0
#define TRAVEL_PER_REV_MM       (GT2_PULLEY_TEETH * GT2_PITCH_MM)  // 40mm
#define STEPS_PER_MM_LINEAR     (STEPS_PER_REV_1_16 / TRAVEL_PER_REV_MM)  // 80 steps/mm

// θ 轴：20T 小轮 → 60T 大轮，1:3 减速
#define THETA_GEAR_RATIO        3       // 大轮齿数 / 小轮齿数
#define THETA_STEPS_PER_360     (STEPS_PER_REV_1_16 * THETA_GEAR_RATIO)  // 9600 steps/rev
#define THETA_STEPS_PER_90      (THETA_STEPS_PER_360 / 4)                // 2400 steps/90°

// 回零速度（单位：delayMicroseconds，值越大越慢）
#define HOMING_DELAY_US_X       2500
#define HOMING_DELAY_US_Y       2500
#define HOMING_DELAY_US_Z       3000
#define HOMING_DELAY_US_THETA   2500

// 切割进给速度
#define CUT_FEED_DELAY_US       3500    // 约 0.5 mm/s（需实测校准）
#define CUT_FEED_DELAY_US_FAST  2000    // 快速空走

// 手动点动速度
#define JOG_DELAY_US_SLOW       5000    // 低速
#define JOG_DELAY_US_FAST       2000    // 快速

// 单步脉冲延时（microseconds）
#define STEP_PULSE_HIGH_US      100     // STEP 保持高电平时间
#define STEP_PULSE_LOW_US       100     // STEP 保持低电平时间

// ============================================================================
// 限位位置与安全范围（回零后设置，单位：mm 或 步数）
// ============================================================================
// X 轴：回零在左端，向右为正
#define X_HOME_OFFSET_STEPS     200     // 回零后再反向走 200 步，离开限位挡块
#define X_MAX_TRAVEL_MM         180     // X 轴最大行程
#define X_CENTER_MM             90      // 刀片走刀中心位置
#define X_HALF_MM               45      // 走刀半长（覆盖代工件 + 余量）

// Y 轴：回零在前端（取放位），向后为正
#define Y_HOME_OFFSET_STEPS     200
#define Y_MAX_TRAVEL_MM         180
#define Y_CENTER_MM             140     // 工件切舱中心 Y 位置

// Z 轴：回零在上端（安全高度），向下为正
#define Z_HOME_OFFSET_STEPS     200
#define Z_MAX_TRAVEL_MM         50
#define Z_TOP_MM                45      // 安全高度
#define Z_TOUCH_OFFSET_MM       0.0     // 对刀零点（运行时校准）

// θ 轴
#define THETA_HOME_OFFSET_STEPS 100

// ============================================================================
// 切割工艺参数
// ============================================================================
#define CUT_GRID_DIRECTIONS     2       // 切几个方向：1 = 平行槽, 2 = 十字槽
#define CUT_GRID_LANES          3       // 每个方向切几条槽（3x3 网格）
#define CUT_GRID_PITCH_MM       15.0    // 槽间距 15mm
#define CUT_DEPTH_PER_PASS_MM   0.1     // 每次 Z 下降 0.1mm
#define CUT_TOTAL_DEPTH_MM      0.3     // 总切深 0.3mm（软质代工件）

// Y 轴槽位偏移（相对 Y_CENTER，单位 mm）
// 3 条槽：-15mm, 0mm, +15mm
// 可根据需要改成 5 条或更多
const float Y_LANE_OFFSETS[5] = { -15.0, 0.0, 15.0, 0.0, 0.0 };

// ============================================================================
// 限位超时保护（单位：步数）
// ============================================================================
// 回零时如果走了这么多步还没碰到限位，认为失败
#define X_HOME_MAX_STEPS        (X_MAX_TRAVEL_MM * STEPS_PER_MM_LINEAR * 1.2)
#define Y_HOME_MAX_STEPS        (Y_MAX_TRAVEL_MM * STEPS_PER_MM_LINEAR * 1.2)
#define Z_HOME_MAX_STEPS        (Z_MAX_TRAVEL_MM * STEPS_PER_MM_LINEAR * 1.2)
#define THETA_HOME_MAX_STEPS    (THETA_STEPS_PER_360 * 1.2)

// ============================================================================
// 全局状态标志
// ============================================================================
enum AxisID { AXIS_X = 0, AXIS_Y = 1, AXIS_Z = 2, AXIS_THETA = 3, AXIS_COUNT };

enum MachineState {
    STATE_IDLE,         // 空闲，等待命令
    STATE_HOMING,       // 回零中
    STATE_READY,        // 回零完成，待机
    STATE_CUTTING,      // 切割中
    STATE_ABORTING,     // 紧急停止中
    STATE_FAULT         // 故障状态
};

#endif // CONFIG_H
