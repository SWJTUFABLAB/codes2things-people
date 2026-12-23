/*
 * config.h - 晶圆划片机全局配置（LOLIN S2 Mini / ESP32-S2 版）
 *
 * 硬件：LOLIN S2 Mini（WEMOS Electronics 出品；WEMOS S2 Mini 即同一块板，
 *       引脚完全一致，见手册第 7 行的 27 个可用 GPIO）
 * 框架：Espressif Arduino ESP32 Core 2.x
 * 开发板：Tools → Board → "LOLIN S2 Mini"（无此项时选 "ESP32S2 Dev Module"）
 * 上传：板载原生 USB（无需 ST-Link / USB-TTL）
 * 关键设置：Tools → USB CDC On Boot → Enabled（否则 Serial 无输出）
 *
 * 相比 STM32F103 版：
 *   - 免 USB-TTL：Serial 直接走 USB CDC（GPIO19/20）
 *   - ADC 13-bit：摇杆分辨率 0–8191
 *   - 主频 240 MHz 单核 LX7：脉冲可更高速
 *   - Flash 4 MB / PSRAM 2 MB：可放心启用 TFT 界面
 *   - 只有 WiFi，没有 BLE
 *
 * 引脚已避开 strapping 脚（GPIO0=BOOT / GPIO45 / GPIO46）与 USB 脚（GPIO19/20）。
 * 摇杆固定在 ADC1（GPIO1–10），保证开 WiFi 后仍可读。
 * 备用 GPIO（本版未用）：9、11、12、40；若某板把 GPIO18 或 GPIO15 用作板载灯
 * 而与本表冲突，可把对应功能挪到这些备用脚。
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// 平台标识
// ============================================================================
#define PLATFORM_ESP32S2    1

// ============================================================================
// 步进驱动器引脚（DRV8825 ×4）
// ============================================================================
// 以下按《S2 Mini 版制作与调试手册》固定分配，GPIO 编号对应板面丝印
// X 轴：刀片左右走刀
#define PIN_X_STEP      1
#define PIN_X_DIR       8

// Y 轴：滑轨进 / 退切舱
#define PIN_Y_STEP      2
#define PIN_Y_DIR       10

// Z 轴：刀头升降
#define PIN_Z_STEP      4
#define PIN_Z_DIR       13

// θ 轴：工件回转盘
#define PIN_THETA_STEP  6
#define PIN_THETA_DIR   14

// 四路 DRV8825 共用使能（低电平有效）
#define PIN_STEPPER_EN  21

// ============================================================================
// 限位开关（INPUT_PULLUP，触发读 LOW）
// ============================================================================
#define PIN_X_HOME      16      // X 回零限位（左端）
#define PIN_Y_HOME      17      // Y 回零限位（前端取放位）
#define PIN_Z_HOME      18      // Z 上限位（最高点）
#define PIN_THETA_HOME  33      // θ 0° 限位

// 预留扩展限位（可选，-1 表示未接）
#define PIN_Z_LOW       -1      // Z 下限
#define PIN_Y_FAR       -1      // Y 远端

// ============================================================================
// 外设控制
// ============================================================================
// 水泵：GPIO39 经继电器控制。
// B3040M：12 V 小泵无刷电机（不是切割主轴）。手册允许由 MCU 用 LEDC/PWM 调速演示：
//   PWM=GPIO9  DIR=GPIO11  BRAK=GPIO12（可选，默认不驱动，避免误刹车）
// 风扇：与水泵并接，不单独占脚。GPIO37 备用/MISO，GPIO40 备用/FG。
#define PIN_PUMP        39      // 12 V 水泵继电器 IN
#define PIN_BLDC_PWM    9       // B3040M 驱动板 PWM（LEDC 调速）
#define PIN_BLDC_DIR    11      // B3040M 方向
#define PIN_BLDC_BRAK   -1      // 可选：需刹车时改 12（先确认有效电平）
#define PIN_FAN         -1      // -1 = 未分配（12 V 风扇与水泵并接）

// B3040M 调速默认值（8 位占空比 0–255）
#define BLDC_PWM_FREQ_HZ   1000
#define BLDC_PWM_RES_BITS  8
#define BLDC_DUTY_START    20     // 首次起转的低占空比（约 8%）
#define BLDC_DIR_FORWARD   true   // 转向反了就改 false

// ============================================================================
// 摇杆（ADC1：GPIO3/5 属 ADC1，开 WiFi 仍可用）
// ============================================================================
#define PIN_JOY_X       3       // ADC1_CH2
#define PIN_JOY_Y       5       // ADC1_CH4
#define PIN_JOY_BTN     7       // 数字输入，按下 LOW

// ============================================================================
// TFT 显示屏（ESP32 GPIO Matrix 可任意映射 SPI）
// ============================================================================
#define PIN_TFT_SCK     36
#define PIN_TFT_MOSI    35
#define PIN_TFT_CS      34
#define PIN_TFT_DC      38
#define PIN_TFT_RST     -1      // -1 = RST 接 3.3V；屏必须单独复位时改接 40

// ============================================================================
// 板载状态 LED
// ============================================================================
#define PIN_STATUS_LED  15      // LOLIN S2 Mini 板载 LED（GPIO15）

// ============================================================================
// 串口（USB CDC）
// ============================================================================
#define USB_SERIAL_BAUD 115200  // USB CDC 下仅作初始化参数，实际速率不限制

// ============================================================================
// 看门狗
// ============================================================================
// ESP32 loopTask 默认 WDT 约 5 s；切割流程会长时间阻塞，
// 所以主程序 setup() 中调用 disableLoopWDT()。
#define WDT_TIMEOUT_S   10

// ============================================================================
// 可选功能开关
// ============================================================================
// 摇杆：接好并校准后再置 1，避免误触发点动
#define ENABLE_JOYSTICK     0

// ============================================================================
// 运动换算
// ============================================================================
// 42 步进 1.8° → 200 步/圈；1/16 细分 → 3200 步/圈
#define STEPS_PER_REV_FULL      200
#define STEPS_PER_REV_1_16      3200
#define STEPPER_MICROSTEP       16

// X/Y/Z：GT2 20T 主动轮 → 40 mm/圈 → 80 步/mm
#define GT2_PULLEY_TEETH        20
#define GT2_PITCH_MM            2.0
#define TRAVEL_PER_REV_MM       (GT2_PULLEY_TEETH * GT2_PITCH_MM)
#define STEPS_PER_MM_LINEAR     (STEPS_PER_REV_1_16 / TRAVEL_PER_REV_MM)

// θ：20T 小轮 : 60T 大轮 = 1:3 → 90° 需 2400 步
#define THETA_GEAR_RATIO        3
#define THETA_STEPS_PER_360     (STEPS_PER_REV_1_16 * THETA_GEAR_RATIO)
#define THETA_STEPS_PER_90      (THETA_STEPS_PER_360 / 4)

// 回零速度（delayMicroseconds，值越大越慢）
#define HOMING_DELAY_US_X       2500
#define HOMING_DELAY_US_Y       2500
#define HOMING_DELAY_US_Z       3000
#define HOMING_DELAY_US_THETA   2500

// 切割 / 空走速度
#define CUT_FEED_DELAY_US       3500    // 约 0.5 mm/s（需实测校准）
#define CUT_FEED_DELAY_US_FAST  2000    // 快速定位

// 手动点动速度
#define JOG_DELAY_US_SLOW       5000
#define JOG_DELAY_US_FAST       2000

// STEP 脉冲宽度
#define STEP_PULSE_HIGH_US      100
#define STEP_PULSE_LOW_US       100

// ============================================================================
// 回零方向（逻辑方向 +1 / -1）
// ----------------------------------------------------------------------------
// 约定：Z=0 在最高点，+Z 向下（朝向工件）；X=0 在左端，+X 向右；
//       Y=0 在前端取放位，+Y 向后进切舱；+θ 角度增大。
// 因此各轴"朝回零限位走"的方向为：
//   X 左端 → -1     Y 前端 → -1     Z 最高点(向上) → -1     θ 0° → -1
// ★ 若某一轴回零时朝反方向跑（远离限位），把对应 HOME_DIR_* 取反即可；
//   若整体方向都反，则改主程序里该轴的 dirPolarity。二者只动其一。
// ============================================================================
#define HOME_DIR_X      -1
#define HOME_DIR_Y      -1
#define HOME_DIR_Z      -1
#define HOME_DIR_THETA  -1

// ============================================================================
// 限位位置与安全范围（回零后坐标，单位 mm）
// ============================================================================
// X：回零在左端，向右为正
#define X_HOME_OFFSET_STEPS     200
#define X_MAX_TRAVEL_MM         180
#define X_CENTER_MM             90
#define X_HALF_MM               45

// Y：回零在前端（取放位），向后为正
#define Y_HOME_OFFSET_STEPS     200
#define Y_MAX_TRAVEL_MM         180
#define Y_CENTER_MM             140

// Z：回零在上端（最高点 Z=0），向下为正
// 坐标约定：Z 值越小越靠上（越安全），越大越靠近工件
#define Z_HOME_OFFSET_STEPS     200
#define Z_MAX_TRAVEL_MM         55
#define Z_TOP_MM                40      // 安全高度（刀尖离工件顶面约 8mm）
#define Z_TOUCH_MM              48      // 对刀点：刀尖刚触工件顶面（须实测后修改）

// θ 回零后反向退让步数
#define THETA_HOME_OFFSET_STEPS 100

// ============================================================================
// 切割工艺参数
// ============================================================================
#define CUT_GRID_DIRECTIONS     2       // 1=平行槽, 2=十字槽
#define CUT_GRID_LANES          3       // 每方向槽数（3 → 3×3 网格）
#define CUT_GRID_PITCH_MM       15.0    // 槽间距
#define CUT_DEPTH_PER_PASS_MM   0.1     // 每次 Z 下刀量
#define CUT_TOTAL_DEPTH_MM      0.3     // 总切深

// Y 槽位偏移（相对 Y_CENTER，单位 mm）
const float Y_LANE_OFFSETS[5] = { -15.0, 0.0, 15.0, 0.0, 0.0 };

// ============================================================================
// 回零超时（步数上限）
// ============================================================================
#define X_HOME_MAX_STEPS        ((long)(X_MAX_TRAVEL_MM * STEPS_PER_MM_LINEAR * 1.2))
#define Y_HOME_MAX_STEPS        ((long)(Y_MAX_TRAVEL_MM * STEPS_PER_MM_LINEAR * 1.2))
#define Z_HOME_MAX_STEPS        ((long)(Z_MAX_TRAVEL_MM * STEPS_PER_MM_LINEAR * 1.2))
#define THETA_HOME_MAX_STEPS    ((long)(THETA_STEPS_PER_360 * 1.2))

// ============================================================================
// 公共枚举
// ============================================================================
enum AxisID { AXIS_X = 0, AXIS_Y = 1, AXIS_Z = 2, AXIS_THETA = 3, AXIS_COUNT };

enum MachineState {
    STATE_IDLE,         // 空闲
    STATE_HOMING,       // 回零中
    STATE_READY,        // 回零完成
    STATE_CUTTING,      // 切割中
    STATE_ABORTING,     // 紧急停止
    STATE_FAULT         // 故障
};

#endif // CONFIG_H
