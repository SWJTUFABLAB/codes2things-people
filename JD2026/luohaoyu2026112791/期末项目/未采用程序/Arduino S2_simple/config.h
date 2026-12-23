/*
 * config.h - 晶圆划片机【简化 XY 版】全局配置
 *
 * 硬件：LOLIN S2 Mini（WEMOS S2 Mini 同板，引脚一致）
 * 范围：只做 X、Y 两轴；Z 固定、手动上料、无 θ、无烘干。
 * 默认整步（MICROSTEPS=1），20T GT2 → 5 步/mm；以后可改 1/16 → 80 步/mm。
 * 能力边界：42 步进只带动 X/Y 平台，不是切割主轴；只演示两轴轨迹。
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// 平台
// ============================================================================
#define PLATFORM_ESP32S2    1
#define USB_SERIAL_BAUD     115200   // USB CDC 下仅初始化参数
#define WDT_TIMEOUT_S       10

// ============================================================================
// 引脚（XY 简化版，按《简化 XY 版制作与调试手册》）
// ============================================================================
// X：STEP=GPIO1  DIR=GPIO8
#define PIN_X_STEP      1
#define PIN_X_DIR       8

// Y：STEP=GPIO2  DIR=GPIO10
#define PIN_Y_STEP      2
#define PIN_Y_DIR       10

// 两块 DRV8825 的 EN 并接（低电平使能）
#define PIN_STEPPER_EN  21

// 回零开关（INPUT_PULLUP，压到读 LOW）
#define PIN_X_HOME      16
#define PIN_Y_HOME      17

// ============================================================================
// 外设（全部可选）
// ============================================================================
#define PIN_PUMP        39      // 12 V 水泵继电器 IN（仅水流演示时接）
#define PIN_BLDC_PWM    9       // B3040M 空转 PWM（可选，不装切割片）
#define PIN_BLDC_DIR    11      // B3040M 方向
#define PIN_BLDC_BRAK   -1      // 可选：需刹车时改 12
#define PIN_FAN         -1      // 未用

// B3040M 调速默认值（8 位占空比 0–255）
#define BLDC_PWM_FREQ_HZ   1000
#define BLDC_PWM_RES_BITS  8
#define BLDC_DUTY_START    20
#define BLDC_DIR_FORWARD   true

// 板载 LED
#define PIN_STATUS_LED  15      // LOLIN S2 Mini 板载 LED

// ============================================================================
// 运动换算
// ============================================================================
// 42 步进 1.8° → 200 步/圈
#define STEPS_PER_REV_FULL      200
// 细分：整步=1；1/16 时把这里改 16，并把驱动板 M2 接 3.3V
#define STEPPER_MICROSTEP       1

// GT2 20T 主动轮 → 40 mm/圈
#define GT2_PULLEY_TEETH        20
#define GT2_PITCH_MM            2.0
#define TRAVEL_PER_REV_MM       (GT2_PULLEY_TEETH * GT2_PITCH_MM)

// 步/mm：整步 5；1/16 为 80
#define STEPS_PER_REV_ACTUAL    (STEPS_PER_REV_FULL * STEPPER_MICROSTEP)
#define STEPS_PER_MM_LINEAR     ((float)STEPS_PER_REV_ACTUAL / TRAVEL_PER_REV_MM)

// ============================================================================
// 坐标系（按《轨道坐标.md》）
// 单位一 = 导轨实际长度 19.6 cm；原点 = 直线轨与 y 向导轨的右上交点；
// x 向左为正（左上交点为 (1,0)），y 向下为正。
// 串口 G0/G1、状态显示均使用此归一化坐标，内部自动换算成 mm。
// ============================================================================
#define TRACK_UNIT_MM           196.0f   // 坐标单位 1 对应的毫米数
#define AXIS_POS_MIN_UNIT       0.0f     // 软限位：坐标下限（原点）
#define AXIS_POS_MAX_UNIT       1.0f     // 软限位：坐标上限（导轨另一端）
#define START_X_UNIT            0.1f     // 滑车起始位置（图中 (0.1, 0)）
#define START_Y_UNIT            0.0f
#define HOME_GOTO_START         1        // 回零后自动走到起始位置；0 = 停在原点

// ============================================================================
// 行程与回零（mm，仅用于回零超时与内部换算）
// ============================================================================
#define X_MAX_TRAVEL_MM         196
#define Y_MAX_TRAVEL_MM         196

// 回零方向（逻辑 +1/-1）：X 左端、Y 前端。方向反了就取反
#define HOME_DIR_X      -1
#define HOME_DIR_Y      -1

// 回零反向退让（mm）与超时
#define HOME_BACKOFF_MM         3.0
#define X_HOME_OFFSET_STEPS     ((long)(HOME_BACKOFF_MM * STEPS_PER_MM_LINEAR))
#define Y_HOME_OFFSET_STEPS     ((long)(HOME_BACKOFF_MM * STEPS_PER_MM_LINEAR))
#define X_HOME_MAX_STEPS        ((long)(X_MAX_TRAVEL_MM * STEPS_PER_MM_LINEAR * 1.2))
#define Y_HOME_MAX_STEPS        ((long)(Y_MAX_TRAVEL_MM * STEPS_PER_MM_LINEAR * 1.2))

// ============================================================================
// 速度（delayMicroseconds，值越大越慢）
// ============================================================================
#define HOMING_DELAY_US_X       3000
#define HOMING_DELAY_US_Y       3000
#define SQUARE_DELAY_US         3000     // 方框演示走线速度
#define JOG_DELAY_US_FAST       2000
#define JOG_DELAY_US_SLOW       5000
#define STEP_PULSE_HIGH_US      100
#define STEP_PULSE_LOW_US       100

// ============================================================================
// 方框演示
// ============================================================================
#define SQUARE_SIDE_UNIT        0.1f     // 边长（坐标单位）
#define SQUARE_SIDE_MM          (SQUARE_SIDE_UNIT * TRACK_UNIT_MM)   // = 19.6 mm
#define SQUARE_PAUSE_MS         3000     // 每画完一个方框停 3 秒

// ============================================================================
// 公共枚举
// ============================================================================
enum AxisID { AXIS_X = 0, AXIS_Y = 1, AXIS_COUNT };

#endif // CONFIG_H
