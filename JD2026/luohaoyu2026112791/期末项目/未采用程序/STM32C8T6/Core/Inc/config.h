/*
 * config.h - 晶圆划片机【简化 XY 版】全局配置（STM32F103C8T6）
 *
 * 移植自 WaferScriber_S2_simple（ESP32-S2 / LOLIN S2 Mini）。
 * 功能保持一致：X/Y 两轴步进、回零、点动、绝对/相对移动、方框轨迹演示、
 *               水泵继电器、B3040M 空转 PWM、串口命令与急停。
 *
 * 开发板：STM32F103C8T6 最小系统板（Blue Pill，64 KB Flash / 20 KB RAM）
 * 工具链：Keil MDK-ARM V5 + STM32Cube HAL（工程在 MDK-ARM 目录）
 *
 * 【接线待确认】
 * 下面的引脚是建议默认值，按“我已有接线，稍后提供”保留集中配置。
 * 拿到实际接线后只需改本文件的引脚宏，其余代码无需改动。
 */

#ifndef CONFIG_H
#define CONFIG_H

#include "stm32f1xx_hal.h"

// ============================================================================
// 平台与版本
// ============================================================================
#define PLATFORM_STM32F103C8    1
#define FW_VERSION              "C8T6-1.0"
#define UART_SERIAL_BAUD        115200U

// 系统时钟：优先 HSE 8 MHz → PLL ×9 = 72 MHz（USB 需要 48 MHz）
// HSE 起振失败时自动退回 HSI/2 ×16 = 64 MHz（此时 USB CDC 不可用）
#define SYS_CLOCK_HSE_HZ        8000000U
#define SYS_CLOCK_TARGET_HZ     72000000U
#define SYS_CLOCK_FALLBACK_HZ   64000000U

// ============================================================================
// 引脚（按现有 XY 简化版接线语义映射到 C8T6）
// ============================================================================
// X 轴：STEP / DIR
#define X_STEP_PORT             GPIOA
#define X_STEP_PIN              GPIO_PIN_0
#define X_DIR_PORT              GPIOA
#define X_DIR_PIN               GPIO_PIN_1

// Y 轴：STEP / DIR
#define Y_STEP_PORT             GPIOA
#define Y_STEP_PIN              GPIO_PIN_4
#define Y_DIR_PORT              GPIOA
#define Y_DIR_PIN               GPIO_PIN_5

// 两块 DRV8825 的 EN 并接（低电平使能）
#define EN_PORT                 GPIOA
#define EN_PIN                  GPIO_PIN_6

// 回零开关（上拉输入，压到读 LOW）
#define X_HOME_PORT             GPIOB
#define X_HOME_PIN              GPIO_PIN_0
#define Y_HOME_PORT             GPIOB
#define Y_HOME_PIN              GPIO_PIN_1

// ============================================================================
// 外设（全部可选）
// ============================================================================
// 12 V 水泵继电器（低电平吸合）
#define PUMP_PORT               GPIOB
#define PUMP_PIN                GPIO_PIN_12
#define PUMP_ACTIVE_LOW         1

// B3040M 空转 PWM（TIM1_CH1 = PA8）与方向
#define BLDC_PWM_PORT           GPIOA
#define BLDC_PWM_PIN            GPIO_PIN_8
#define BLDC_DIR_PORT           GPIOB
#define BLDC_DIR_PIN            GPIO_PIN_13
#define BLDC_BRAKE_ENABLED      0
#if (BLDC_BRAKE_ENABLED)
#define BLDC_BRAKE_PORT         GPIOB
#define BLDC_BRAKE_PIN          GPIO_PIN_14
#endif

// B3040M 调速默认值（8 位占空比 0-255，PWM 频率 1 kHz）
#define BLDC_PWM_FREQ_HZ        1000U
#define BLDC_DUTY_START         20U
#define BLDC_DIR_FORWARD        1

// 板载 LED（Blue Pill 的 PC13 为低电平点亮）
#define LED_PORT                GPIOC
#define LED_PIN                 GPIO_PIN_13
#define LED_ACTIVE_LOW          1

// ============================================================================
// 运动换算
// ============================================================================
// 机械几何（见《轨道坐标.md》）：一根导轨有效长度 19.6 cm，
// 定义为坐标轴的单位 1，即 X、Y 均为 0 ~ 1（原点在右上交点）。
#define MACHINE_UNIT_MM         196.0f
// 1 = G0/G1/SQUARE 用 0~1 单位坐标（1 单位 = 196 mm）；0 = 全部用 mm
#define USE_UNIT_COORD          1

// 42 步进 1.8° → 200 步/圈
#define STEPS_PER_REV_FULL      200
// 细分：整步=1；1/16 时把这里改 16，并把驱动板 M2 接 3.3V
#define STEPPER_MICROSTEP       1

// GT2 20T 主动轮 → 40 mm/圈
#define GT2_PULLEY_TEETH        20
#define GT2_PITCH_MM            2.0f
#define TRAVEL_PER_REV_MM       (GT2_PULLEY_TEETH * GT2_PITCH_MM)

// 步/mm：整步 5；1/16 为 80
#define STEPS_PER_REV_ACTUAL    (STEPS_PER_REV_FULL * STEPPER_MICROSTEP)
#define STEPS_PER_MM_LINEAR     ((float)STEPS_PER_REV_ACTUAL / TRAVEL_PER_REV_MM)

// ============================================================================
// 行程与回零
// ============================================================================
// 有效行程 = 一根导轨长度（196 mm = 1 单位）
#define X_MAX_TRAVEL_MM         MACHINE_UNIT_MM
#define Y_MAX_TRAVEL_MM         MACHINE_UNIT_MM

// 回零方向（逻辑 +1/-1）：X 左端、Y 前端。方向反了就取反
#define HOME_DIR_X              (-1)
#define HOME_DIR_Y              (-1)

// 单轴方向极性：1=逻辑正方向输出 DIR 高电平；某轴方向反了就改 0
#define X_DIR_POLARITY          1
#define Y_DIR_POLARITY          1

// 回零反向退让（mm）与超时
#define HOME_BACKOFF_MM         3.0f
#define X_HOME_OFFSET_STEPS     ((long)(HOME_BACKOFF_MM * STEPS_PER_MM_LINEAR))
#define Y_HOME_OFFSET_STEPS     ((long)(HOME_BACKOFF_MM * STEPS_PER_MM_LINEAR))
#define X_HOME_MAX_STEPS        ((long)(X_MAX_TRAVEL_MM * STEPS_PER_MM_LINEAR * 1.2f))
#define Y_HOME_MAX_STEPS        ((long)(Y_MAX_TRAVEL_MM * STEPS_PER_MM_LINEAR * 1.2f))

// ============================================================================
// 速度（delayMicroseconds 等价：值越大越慢）
// ============================================================================
#define HOMING_DELAY_US_X       3000U
#define HOMING_DELAY_US_Y       3000U
#define SQUARE_DELAY_US         3000U     // 方框演示走线速度
#define JOG_DELAY_US_FAST       2000U
#define JOG_DELAY_US_SLOW       5000U
#define JOG_STEPS_DEFAULT       100L      // JOG 不带步数时的默认步数
#define STEP_PULSE_HIGH_US      100U
#define STEP_PULSE_LOW_US       100U

// ============================================================================
// 方框演示
// ============================================================================
#define SQUARE_SIDE_UNITS       0.1f      // 边长 0.1 单位 = 19.6 mm
#define SQUARE_SIDE_MM          (SQUARE_SIDE_UNITS * MACHINE_UNIT_MM)
#define SQUARE_PAUSE_MS         3000U     // 每画完一个方框停 3 秒

// ============================================================================
// 公共枚举
// ============================================================================
typedef enum { AXIS_X = 0, AXIS_Y = 1, AXIS_COUNT } AxisID;

#endif // CONFIG_H
