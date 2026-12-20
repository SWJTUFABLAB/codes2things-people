/* =============================================================================
 * 期末项目 · A+B+D：传感器解算 + OLED 显示与交互 + 蜂鸣器超差报警（半导体载台调平演示）
 * MPU6050 倾角测量 + 互补滤波 + 阈值判定 + SSD1306 OLED + 有源蜂鸣器
 *
 * 开发环境：Arduino IDE + Arduino-ESP32 core
 * 开发板  ：LOLIN S2 Mini（Arduino IDE 开发板选 “LOLIN S2 Mini”）
 *           ESP32S2 Dev Module 也能编译；若用原生 USB 串口，请把 USB CDC On Boot 设为 Enabled
 * 依赖库  ：Wire（Arduino-ESP32 自带，直接读写 MPU6050 寄存器，不需要 IMU 库）
 *           Adafruit GFX Library、Adafruit SSD1306（用于 I2C OLED）
 *
 * 场景说明：
 *   把 MPU6050 固定在半导体载台（或演示用平台）上，测量台面相对水平面的倾角。
 *   倾角超过阈值并持续 300ms 判 FAIL（需要调平），回落到阈值以下 0.3° 才判 PASS。
 *   旋转编码器可调阈值（0.1°/有效解码计数，1.0~10.0°，默认 5.0°，逻辑同步自 Attitude(2)）；
 *   不用按键也能调零：阈值已在 10.0° 或 1.0° 时，继续同向转 10 个有效计数，
 *   自动把当前姿态取为水平基准，并把阈值恢复为默认 5.0°；不设反向锁定，
 *   同时临时锁定旋转输入 1000ms（防止松手前的残余转动误改阈值，期间脉冲直接丢弃），
 *   锁定结束后继续旋转到限位并再次超量程 10 个计数即可再次触发。
 *   若编码器带按压开关并接到 GPIO21：短按取水平基准；长按 1 秒恢复默认阈值并清除基准。
 *   报警使能：上电后先待命，OLED 显示 SET 0、蜂鸣器静音、状态为 PASS；必须成功调零一次
 *   （超量程自动调零或可选按键短按调零）才启用报警。启用后超差才可能判 FAIL 并驱动蜂鸣器；
 *   若用可选按键长按清除了水平基准，会重新回到待命，需再次调零才启用。
 *
 * 硬件接线（MPU6050 模块 → ESP32-S2；OLED 与它并联在同一组 SDA/SCL 上）：
 *   VCC → 3V3        GND → GND
 *   SDA → GPIO8      SCL → GPIO9
 *   AD0 → GND（器件地址 0x68，接 3V3 则为 0x69）
 *   INT → 不接（本程序采用轮询方式读取，不用中断）
 *
 * 硬件接线（SSD1306 128x64 I2C OLED → ESP32-S2；与 MPU6050 共用总线）：
 *   VCC → 3V3        GND → GND
 *   SDA → GPIO8      SCL → GPIO9
 *   地址 → 默认 0x3C，程序也会自动尝试 0x3D
 *   注意：SDA 是“两根线并在一起”，不是把 OLED 的 SDA 接到 MPU 的 SDA；
 *         两个模块各自 SDA 接 GPIO8、SCL 接 GPIO9。模块若只有 4 针即可直接并联，
 *         若带 XSH/CS 等 SPI 切换脚，请确认模块处于 I2C 模式。
 *
 * 硬件接线（EC11 旋转编码器模块 → ESP32-S2，模块由 3V3 供电；按实际新增的四线接法）：
 *   VCC → 3V3        GND → GND
 *   A   → GPIO16     B   → GPIO17
 *   S   → GPIO21（可选：仅编码器带按压开关且需要按键调零/复位时接；按下为 LOW）
 *   只接 VCC/GND/A/B 四根线即可旋转调阈值并使用“超量程继续转 10 个计数”自动调零；
 *   S 不接时 GPIO21 由内部上拉保持 HIGH，不会误触发按键。
 *   说明：GPIO18 是 ESP32-S2 mini 开发板板载 RGB 灯的引脚，所以按键改用 GPIO21，
 *         避免按键动作干扰指示灯，也避免与 B 部分要用到的 LED 抢引脚。
 *
 * 硬件接线（蜂鸣器模块 → ESP32-S2；默认按“有源低电平触发模块”配置）：
 *   VCC → 3V3        GND → GND        I/O（或 IN / S）→ GPIO10
 *   本项目旧版 D 部分代码用 GPIO10、LOW 触发、HIGH 静音，本程序沿用；
 *   请优先用带三极管驱动的 3.3V 蜂鸣器模块，不要让 GPIO 直接驱动大电流蜂鸣器。
 *   如果模块是 HIGH 触发：把下面 BUZZER_ACTIVE_LEVEL 改为 HIGH（仍然 BUZZER_USE_TONE=0）。
 *   如果是无源蜂鸣器（给直流不响，要方波才响）：把 BUZZER_USE_TONE 改为 1。
 *   如果是有源蜂鸣器但直接用高电平驱动（无低电平触发模块）：也把 BUZZER_ACTIVE_LEVEL 改 HIGH。
 *
 * 蜂鸣器报警规则（由 alarmArmed 门控，并只读 gTiltInfo，与 OLED、串口共用同一个判定结果）：
 *   上电或清除基准后未调零（alarmArmed=false）：静音，gTiltInfo.status 强制 PASS，OLED 徽标 SET 0；
 *   已调零启用且 gTiltInfo.status == FAIL：间歇报警，响 200ms、停 300ms，一直循环到恢复 PASS；
 *   已调零启用且 gTiltInfo.status == PASS：立即静音；
 *   传感器连续失联 >500ms（屏幕显示 SENSOR TIMEOUT）：静音，避免用过期姿态一直误报；
 *   上电校准、未找到 MPU6050 的报错阶段：保持静音。
 *   蜂鸣器全程非阻塞，不用 delay()，不会卡住姿态采样、OLED、编码器按键或串口输出。
 *
 * 编码器操作（按新增接线 A=GPIO16、B=GPIO17）：
 *   正向/反向旋转：阈值按 0.1°/有效解码计数增减，范围 1.0~10.0°；
 *                  如果实际转动方向与希望相反，可对调 A/B 两相接线（或对调 PIN_ENC_A/B）。
 *   超量程自动调零：阈值已到上限 10.0° 后继续向增大的方向转 10 个计数（或到下限 1.0°
 *                  后继续向减小的方向转 10 个计数）→ 当前姿态取为水平基准，报警启用，
 *                  同时阈值恢复为默认 5.0°，并临时锁定编码器输入 1000ms：期间顶部 THR 标签
 *                  显示 LOCK、旋转脉冲被丢弃不累计；锁定结束后自动恢复，不需反向即可再次触发。
 *   可选按键：短按并松开 → 把当前 roll/pitch 记为零点，启用报警；
 *              长按满 1 秒 → 阈值恢复 5.0°、清除基准并停用报警（OLED 回到 SET 0，重新调零才启用）。
 *
 * 硬件建议：带板载阻容的 EC11 模块按模块电压接 3V3 即可；裸 EC11 机械触点抖动明显，
 *           建议在 A、B 与 GND 之间各并一只 100nF 电容做硬件消抖；务必用 3V3 供电，不要接 5V
 *           （ESP32 的 GPIO 不耐 5V）。
 *
 * 串口输出：115200 波特率，每行一条 CSV（纯串口版约 50Hz；启用 OLED 后平均约 40Hz）：
 *   t_ms,roll,pitch,tilt,status,thr
 *   t_ms  ：开机后经过的毫秒数
 *   roll  ：横滚角（度），相对水平基准
 *   pitch ：俯仰角（度），相对水平基准
 *   tilt  ：合成倾角（度）＝ acos(cos(roll)·cos(pitch))，即台面法线与重力的夹角
 *   status：PASS（已调平）/ FAIL（超差，需要调平）
 *   thr   ：当前报警阈值（度）
 *
 * OLED 显示内容（只读 gTiltInfo 与 alarmArmed，不重复读传感器、不重复判阈值）：
 *   【第 1 页 · 角度仪表】每 4 秒与模拟页自动轮换：
 *   顶栏左侧：反白圆角小标签 THR + 2 倍字号的大号白色阈值数字与角度圆环（如 THR 5.0°）；
 *             两页共用同一顶栏，切换到模拟页时也能清楚看到阈值；
 *             自动调零后临时锁定 1000ms 时，小标签暂时变为 LOCK，阈值大数字仍显示 5.0°；
 *   顶栏右侧徽标：未调零 SET 0（空心框）/ PASS（空心框）/ FAIL（反白块）。
 *   下方三行大字（保留 1 位小数，带符号）：
 *     ROLL  ：横滚角（相对水平基准）
 *     PITCH ：俯仰角（相对水平基准）
 *     TILT  ：合成倾角（台面法线与重力的夹角，相对基准）
 *   【第 2 页 · WAFER SIM 晶圆对准模拟】
 *   顶栏：同样显示反白 THR 标签（锁定时 LOCK）+ 大号阈值与状态徽标；小字 WAFER SIM 在内容区左上。
 *   左侧晶圆靶圈+固定十字靶心+随 roll/pitch 偏移的芯片框，芯片框与靶心重合表示对准；
 *   右侧未调零显示 SET ZERO；启用后 PASS 显示对勾 + ALIGNED，FAIL 显示感叹号警告图标 + WARNING；
 *   下方紧凑显示 R/P 两轴读数。此页只做演示用的视觉映射，不代表真实光刻对准精度。
 *   单色 OLED 无法发红光，告警用“反白 FAIL + 实心感叹号 + WARNING”实现。
 *   上电先显示校准提示；若未找到 MPU6050，屏幕显示接线错误提示。
 *   OLED 约 10Hz 刷新。整屏刷新通过 I2C 发送约 1KB，会短暂阻塞主循环约 20~30ms，
 *   所以采样和 CSV 的平均频率会比原纯传感器版略低；滤波、阈值判定、可选按键逻辑保留，并增加超量程自动调零。
 *
 * 给 D（蜂鸣器/其他 LED 扩展）的统一接口：
 *   本文件集中维护全局结构体 gTiltInfo，包含 roll、pitch、tilt、thr 和状态枚举。
 *   本文件已内置蜂鸣器报警（updateBuzzer），其他扩展请直接读取 gTiltInfo，不要重复读传感器或重复判阈值；
 *   判定结果只在本文件的 updateTiltInfo() 里更新，避免出现"蜂鸣器响了但屏幕显示 PASS"
 *   这类前后不一致的问题。
 *
 * 姿态解算原理（互补滤波）：
 *   陀螺仪：短时间精度高、响应快，但积分会累积漂移；
 *   加速度计：静止时由重力方向给出绝对倾角，不漂移，但振动/触碰时噪声大；
 *   两者加权融合：angle = α × (angle + 陀螺积分) + (1-α) × 加速度角
 *   α 取 0.95：调平属于静置测量场景，加速度计是绝对基准，所以把加速度权重提到
 *   0.05，角度收敛更快，对台面缓慢倾斜的跟随也更及时。
 *   当加速度模长明显偏离 1g 时（敲击台面、手碰、搬动带来的瞬时加速度），
 *   临时把加速度权重降到接近 0、只信陀螺，防止判定被这类短时扰动带偏。
 * ========================================================================== */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

/* ===================== 0. OLED 显示配置 ===================== */
#define OLED_WIDTH          128
#define OLED_HEIGHT         64
#define OLED_RESET          -1       // 4 针 I2C 模块没有 RESET 脚
#define OLED_ADDR_PRIMARY   0x3C     // 常见 0.96 寸 SSD1306 地址
#define OLED_ADDR_ALT       0x3D     // 部分模块的备用地址
#define DISPLAY_REFRESH_MS  100UL    // OLED 刷新周期 100ms（10Hz）
#define SENSOR_LOST_MS      500UL    // 连续读不到 MPU6050 超过 500ms 时，屏幕提示传感器失联
#define PAGE_ROTATE_MS      4000UL   // 主界面与晶圆对准模拟页每 4 秒自动轮换

// 屏幕对象与 MPU6050 共用同一个 Wire 实例；地址不同，互不冲突。
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET);

/* ===================== 0.1 蜂鸣器报警配置 ===================== */
#define BUZZER_PIN              10      // 沿用旧版 D 部分接线：蜂鸣器控制脚接 GPIO10

// 蜂鸣器类型：0 = 有源蜂鸣器/低电平触发模块（默认，沿用旧代码）；1 = 无源蜂鸣器，用 tone() 驱动
#ifndef BUZZER_USE_TONE
#define BUZZER_USE_TONE         0
#endif

// 仅 BUZZER_USE_TONE=0 时有意义：低电平触发模块写 LOW；高电平触发改 HIGH
#ifndef BUZZER_ACTIVE_LEVEL
#define BUZZER_ACTIVE_LEVEL     LOW
#endif

#define BUZZER_IDLE_LEVEL       (BUZZER_ACTIVE_LEVEL == LOW ? HIGH : LOW)
#define BUZZER_TONE_HZ          2700U   // 无源蜂鸣器的驱动频率（Hz）
#define BUZZER_BEEP_ON_MS       200UL   // FAIL 时每次响 200ms
#define BUZZER_BEEP_OFF_MS      300UL   // 两次响声之间停 300ms

/* ===================== 1. I2C 引脚与总线参数 ===================== */
#define PIN_I2C_SDA       8          // SDA 接 GPIO8（按本项目实际接线）
#define PIN_I2C_SCL       9          // SCL 接 GPIO9（按本项目实际接线）
#define I2C_FREQ_HZ       400000UL   // 400kHz 快速模式

/* ===================== 2. MPU6050 器件配置 ===================== */

// 寄存器地址（MPU6050 数据手册）
#define REG_SMPLRT_DIV    0x19       // 采样率分频
#define REG_CONFIG        0x1A       // 数字低通滤波 DLPF
#define REG_GYRO_CONFIG   0x1B       // 陀螺量程
#define REG_ACCEL_CONFIG  0x1C       // 加速度量程
#define REG_ACCEL_XOUT_H  0x3B       // 数据起始寄存器（加速度 X 高字节）
#define REG_PWR_MGMT_1    0x6B       // 电源管理 1
#define REG_WHO_AM_I      0x75       // 器件 ID，正常读到 0x68

#define MPU6050_ADDR_DEFAULT  0x68   // AD0 接地时的默认地址

// DLPF_CFG：0=陀螺 256Hz/加速度 260Hz ... 3=陀螺 42Hz/加速度 44Hz
// 选了 3：滤掉一部分振动噪声，延迟约 5ms，对 50Hz 输出足够
#define MPU_DLPF_CFG      3

// 采样率分频：开启 DLPF 后陀螺输出率是 1kHz，
// 实际采样率 = 1000 / (1 + SMPLRT_DIV) = 1000/5 = 200Hz，与主循环 5ms 对齐
#define MPU_SMPLRT_DIV    4

// 陀螺量程编号 FS_SEL：0=±250, 1=±500, 2=±1000, 3=±2000 °/s
#define MPU_GYRO_FS_SEL   1

// 加速度量程编号 AFS_SEL：0=±2g, 1=±4g, 2=±8g, 3=±16g
#define MPU_ACCEL_FS_SEL  0

// 量程对应的换算系数（LSB = 每个物理单位对应的原始计数值）
const float GYRO_LSB_PER_DPS[4] = {131.0f,  65.5f,  32.8f,  16.4f };   // °/s
const float ACCEL_LSB_PER_G[4]  = {16384.0f, 8192.0f, 4096.0f, 2048.0f}; // g
const float RAD_TO_DEG_F        = 57.2957795131f;  // 弧度 → 度
const float DEG_TO_RAD_F        = 0.0174532925f;   // 度 → 弧度

/* ===================== 3. 解算与判定参数 ===================== */

#define LOOP_PERIOD_US       5000UL   // 主循环名义周期 5ms（200Hz；OLED 整屏刷新时该周期会临时变长）
#define CSV_EVERY_N_LOOPS    4        // 每 4 次成功采样打印一行（无显示阻塞时 50Hz，启用 OLED 后平均约 40Hz）
#define MAX_DT_S             0.05f    // dt 超过 50ms 视为异常（如串口阻塞），用标称值替代

#define COMP_ALPHA           0.95f    // 互补滤波系数（信任陀螺的比例，加速度权重 = 0.05）
#define ACC_NORM_G           1.0f     // 静止时加速度模长理论值 1g
#define ACC_TRUST_BAND_G     0.25f    // 偏离 1g 超过该值 → 认为受到敲击/手碰等短时扰动
#define ACC_WEIGHT_MIN       0.001f   // 受扰动时保留的极小加速度权重（≈只信陀螺）

#define CALIB_SAMPLES        2000     // 校准采样组数
#define CALIB_INTERVAL_US    1000UL   // 校准采样间隔 1ms → 2000 组约 2 秒

/* ---- 调平判定参数 ---- */
#define TILT_THR_DEFAULT     5.0f     // 默认报警阈值（度）
#define TILT_THR_MIN         1.0f     // 阈值下限（度）
#define TILT_THR_MAX         10.0f    // 阈值上限（度）
#define FAIL_HOLD_MS         300UL    // 倾角持续超过阈值这么久才判 FAIL（滤掉瞬时抖动）
#define PASS_HYSTERESIS_DEG  0.3f     // 回落到 thr-0.3° 以下才回到 PASS（回差，防止临界抖动）

/* ===================== 4. EC11 编码器与按键参数 ===================== */

#define PIN_ENC_A            16       // 编码器 A 相（若旋转后阈值变化方向与预期相反，可与 B 相对调）
#define PIN_ENC_B            17       // 编码器 B 相
#define PIN_ENC_SW           21       // 按压开关（GPIO18 是 S2 mini 的板载 RGB 灯，故改用 GPIO21）

#define THR_STEP_PER_CLICK   0.1f     // 每个有效四状态解码计数修改的阈值（度），与 Attitude(2) 一致
#define ENC_SW_DEBOUNCE_MS   30       // 按键软件消抖时间
#define ENC_SW_LONG_MS       1000UL   // 长按判定时间：按住满 1 秒触发恢复默认
#define AUTO_ZERO_EXTRA_CLICKS 10     // 阈值已在限位时，继续同向转这么多有效计数 → 自动取水平基准
#define AUTO_ZERO_LOCK_MS    1000UL   // 自动调零后临时忽略编码器旋转 1 秒，防止松手前误触；期间脉冲丢弃不累计

/* ===================== 5. 全局变量与对外接口 ===================== */

uint8_t mpuAddr = MPU6050_ADDR_DEFAULT;  // 实际使用的器件地址（由总线扫描确定）

float gyroBiasX = 0.0f;  // 陀螺零偏（原始计数值的均值）
float gyroBiasY = 0.0f;
float gyroBiasZ = 0.0f;

volatile int32_t encoderClicks = 0;   // 编码器累计格数（中断里累加，主循环读取快照）
volatile uint8_t encLastState  = 0;   // 上一次 A/B 电平组合（bit1=A, bit0=B）

static int32_t encLastCount = 0;      // 主循环上次处理过的格数，用于换算"转了几档"
static int32_t overRangeClicks = 0;   // 已在限位时继续同向转动的累计有效计数
static bool    encoderInputLocked = false; // 自动调零后的临时输入锁定：true 时丢弃旋转、不允许调阈值
static uint32_t encoderLockStartMs = 0;    // 本次临时锁定开始的 millis() 时刻
static bool    alarmArmed = false;    // 报警使能：上电为 false；成功调零一次后 true；长按清除基准后重新 false

// 水平基准（超量程自动调零或短按取基准时写入；长按恢复默认时归零）
static float zeroRoll  = 0.0f;
static float zeroPitch = 0.0f;

// 调平状态枚举：B（OLED）和 D（蜂鸣器/LED）都直接用这个枚举判断
enum TiltStatus : uint8_t {
  TILT_STATUS_PASS = 0,   // 已调平
  TILT_STATUS_FAIL = 1    // 超差，需要调平
};

/* -----------------------------------------------------------------------------
 * 对外统一接口：姿态与判定结果
 *   roll / pitch : 相对水平基准的角度（度）
 *   tilt         : 合成倾角（度）
 *   thr          : 当前报警阈值（度）
 *   status       : PASS / FAIL
 * 本结构体只在 updateTiltInfo() 中更新，B、D 部分只读，不要各自再判一次阈值。
 * -------------------------------------------------------------------------- */
struct TiltInfo {
  float      roll;
  float      pitch;
  float      tilt;
  float      thr;
  TiltStatus status;
};

TiltInfo gTiltInfo = {0.0f, 0.0f, 0.0f, TILT_THR_DEFAULT, TILT_STATUS_PASS};

// OLED 运行状态（由扫描/初始化函数维护，显示函数只读姿态结果）
static uint8_t  oledAddr      = 0;      // 实际探测到的 OLED 地址；0 表示尚未确定
static bool     displayReady  = false;  // 屏幕是否已成功初始化
static uint32_t lastDisplayMs = 0;      // 上一次刷新 OLED 的时刻
static uint32_t lastGoodSampleMs = 0;   // 最近一次成功读到 MPU6050 的时刻（用于断线提示）
static uint8_t  displayPage   = 0;      // 0 = 角度页，1 = 晶圆对准模拟页
static uint32_t lastPageMs    = 0;      // 上一次切换显示页的时刻

/* ===================== 6. 底层寄存器读写 ===================== */

// 写一个字节到指定寄存器
static void mpuWriteReg(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(mpuAddr);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

// 读一个字节寄存器
static uint8_t mpuReadReg(uint8_t reg) {
  Wire.beginTransmission(mpuAddr);
  Wire.write(reg);
  Wire.endTransmission(false);            // 不发 STOP，保持总线以便紧接着读
  if (Wire.requestFrom((uint8_t)mpuAddr, (uint8_t)1) != 1) return 0;
  return (uint8_t)Wire.read();
}

// 一次性读出 14 字节：ax,ay,az,temp_hi,temp_lo,gx,gy,gz（各 2 字节，高字节在前）
// 用连续读而不是分 6 次读，是为了保证各通道来自同一采样时刻
static bool mpuReadRaw(int16_t *ax, int16_t *ay, int16_t *az,
                       int16_t *gx, int16_t *gy, int16_t *gz) {
  Wire.beginTransmission(mpuAddr);
  Wire.write(REG_ACCEL_XOUT_H);
  if (Wire.endTransmission(false) != 0) return false;

  if (Wire.requestFrom((uint8_t)mpuAddr, (uint8_t)14) != 14) return false;

  uint8_t b[14];
  for (uint8_t i = 0; i < 14; i++) b[i] = (uint8_t)Wire.read();

  *ax = (int16_t)(((uint16_t)b[0] << 8) | b[1]);
  *ay = (int16_t)(((uint16_t)b[2] << 8) | b[3]);
  *az = (int16_t)(((uint16_t)b[4] << 8) | b[5]);
  // b[6]、b[7] 是芯片温度，本部分用不到，跳过
  *gx = (int16_t)(((uint16_t)b[8]  << 8) | b[9]);
  *gy = (int16_t)(((uint16_t)b[10] << 8) | b[11]);
  *gz = (int16_t)(((uint16_t)b[12] << 8) | b[13]);
  return true;
}

/* ===================== 7. 总线扫描 ===================== */

// 探测某个地址是否有器件应答（返回 true 表示 ACK）
static bool i2cProbe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

// 逐个地址探测 I2C 设备；返回 MPU6050 的地址（0x68 或 0x69），没找到返回 0。
// 注意：总线上现在还有 OLED（0x3C/0x3D），不能像纯传感器版本那样把“第一个应答的
// 设备”当成 MPU6050，否则会把 OLED 当传感器初始化。这里只把 0x68/0x69 作为候选地址。
static uint8_t scanI2C(void) {
  Serial.println("[I2C] 开始扫描总线...");
  uint8_t mpuFound = 0;
  uint8_t deviceCount = 0;
  oledAddr = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    if (!i2cProbe(addr)) continue;

    Serial.printf("[I2C] 发现设备: 0x%02X\n", addr);
    deviceCount++;

    // 升序扫描，因此 0x68、0x69 同时存在时优先使用 0x68
    if ((addr == 0x68 || addr == 0x69) && mpuFound == 0) mpuFound = addr;

    // 记录 OLED 的候选地址，供 initDisplay() 初始化
    if (addr == OLED_ADDR_PRIMARY) oledAddr = addr;
    else if (addr == OLED_ADDR_ALT && oledAddr == 0) oledAddr = addr;
  }

  if (deviceCount == 0) {
    Serial.println("[I2C] 未发现任何设备，请检查 VCC/GND/SDA(GPIO8)/SCL(GPIO9) 接线");
  } else if (mpuFound == 0) {
    Serial.println("[I2C] 未发现 MPU6050（0x68/0x69），请检查 AD0 接线和传感器供电");
  } else if (mpuFound == MPU6050_ADDR_DEFAULT) {
    Serial.println("[I2C] MPU6050 地址 0x68 已确认（AD0 接地）");
  } else {
    Serial.println("[I2C] MPU6050 地址 0x69 已确认（AD0 接高电平）");
  }
  return mpuFound;
}

/* ===================== 8. MPU6050 初始化 ===================== */

static void initMPU6050(void) {
  mpuWriteReg(REG_PWR_MGMT_1, 0x80);   // 软复位，所有寄存器恢复默认值
  delay(100);                          // 复位需要约 100ms

  // 0x01 = 退出睡眠 + 时钟源选 X 轴陀螺 PLL（比内部 8MHz 振荡器更稳）
  mpuWriteReg(REG_PWR_MGMT_1, 0x01);
  delay(10);

  mpuWriteReg(REG_SMPLRT_DIV,  MPU_SMPLRT_DIV);              // 采样率 200Hz
  mpuWriteReg(REG_CONFIG,      MPU_DLPF_CFG);               // 数字低通滤波
  mpuWriteReg(REG_GYRO_CONFIG, (uint8_t)(MPU_GYRO_FS_SEL  << 3));  // 陀螺 ±500°/s
  mpuWriteReg(REG_ACCEL_CONFIG,(uint8_t)(MPU_ACCEL_FS_SEL << 3));  // 加速度 ±2g
  delay(50);                           // 等滤波器输出稳定

  Serial.printf("[MPU6050] 初始化完成：采样率 200Hz，DLPF=%d，陀螺 ±%s°/s，加速度 ±%s g\n",
                MPU_DLPF_CFG,
                (MPU_GYRO_FS_SEL  == 0) ? "250" : (MPU_GYRO_FS_SEL == 1) ? "500" :
                (MPU_GYRO_FS_SEL  == 2) ? "1000" : "2000",
                (MPU_ACCEL_FS_SEL == 0) ? "2" : (MPU_ACCEL_FS_SEL == 1) ? "4" :
                (MPU_ACCEL_FS_SEL == 2) ? "8" : "16");
}

/* ===================== 9. 上电静止校准（陀螺零偏） ===================== */

// 静止时陀螺仪输出并不严格为 0，存在零偏；不扣除的话积分会快速漂移。
// 这里连续采 CALIB_SAMPLES 组原始值求均值，作为后续积分的零点。
static void calibrateGyro(void) {
  Serial.println("[校准] 请保持传感器完全静止，校准约 2 秒...");
  delay(1500);   // 留出时间让人把手松开、桌面/线缆晃动停止

  int64_t sumX = 0, sumY = 0, sumZ = 0;
  int     goodCount = 0;
  int16_t ax, ay, az, gx, gy, gz;
  uint32_t t0 = micros();

  for (int i = 0; i < CALIB_SAMPLES; i++) {
    if (mpuReadRaw(&ax, &ay, &az, &gx, &gy, &gz)) {
      sumX += gx;
      sumY += gy;
      sumZ += gz;
      goodCount++;
    }
    // 固定 1ms 间隔采样（用绝对时间等待，避免累积误差）
    while ((int32_t)(micros() - t0) < (int32_t)((uint32_t)(i + 1) * CALIB_INTERVAL_US)) {
      // 空转等待
    }
  }

  if (goodCount < (CALIB_SAMPLES / 2)) {
    Serial.printf("[校准] 警告：有效样本仅 %d/%d，请检查接线后重启\n",
                  goodCount, CALIB_SAMPLES);
    gyroBiasX = gyroBiasY = gyroBiasZ = 0.0f;
    return;
  }

  gyroBiasX = (float)sumX / (float)goodCount;
  gyroBiasY = (float)sumY / (float)goodCount;
  gyroBiasZ = (float)sumZ / (float)goodCount;

  // 换算成 °/s 打印，便于判断零偏是否合理（正常应在 ±2°/s 以内）
  Serial.printf("[校准] 有效样本 %d/%d\n", goodCount, CALIB_SAMPLES);
  Serial.printf("[校准] 陀螺零偏（原始值）: X=%.1f  Y=%.1f  Z=%.1f\n",
                gyroBiasX, gyroBiasY, gyroBiasZ);
  Serial.printf("[校准] 陀螺零偏（物理量）: X=%.3f  Y=%.3f  Z=%.3f °/s\n",
                gyroBiasX / GYRO_LSB_PER_DPS[MPU_GYRO_FS_SEL],
                gyroBiasY / GYRO_LSB_PER_DPS[MPU_GYRO_FS_SEL],
                gyroBiasZ / GYRO_LSB_PER_DPS[MPU_GYRO_FS_SEL]);
}

/* ===================== 10. EC11 旋转编码器：四状态查表解码 =====================
 * 为什么不能"某个引脚来一个边沿就 ++ / --"？
 *   EC11 是机械触点编码器，每转一格（click）时 A、B 两相会依次经过 4 个状态：
 *   00 → 01 → 11 → 10 → 00（正转），反转则反序。
 *   如果只在 A 相（或 B 相）的一个边沿上计数，会有三个问题：
 *     1) 触点抖动：一次机械接触会抖出好几个边沿，一格被数成好几格，阈值乱跳；
 *     2) 方向无法区分：同一个边沿在不同相位下可能代表正转也可能代表反转；
 *     3) 丢步：两相边沿间距不均匀，快速转动时漏采样就会多算/少算。
 *   正确做法是把 A、B 当成 2 位状态机（四状态解码）：
 *     每次中断读出当前状态，与"上一次状态"拼成 4 位索引
 *     （高 2 位 = 上次，低 2 位 = 本次），查 16 项表得到 -1 / 0 / +1。
 *     只有"一步一跳"的合法相邻状态才计 ±1；一次跳两步（如 00→11，两相同
 *     时变化，典型于抖动）在表里记 0，直接丢弃。
 *   这样抖动产生的非法跳变自动被过滤，正反转、计数都准确，且不需要软件延时消抖。
 * ========================================================================== */

// 16 项状态转移表，索引 = (上次状态 << 2) | 本次状态
// 状态编码：0 = A0B0, 1 = A0B1, 2 = A1B0, 3 = A1B1（bit1 = A, bit0 = B）
DRAM_ATTR static const int8_t ENC_TABLE[16] = {
  //                本次:  00   01   10   11
  /* 上次 00 */          0,  -1,   1,   0,
  /* 上次 01 */          1,   0,   0,  -1,
  /* 上次 10 */         -1,   0,   0,   1,
  /* 上次 11 */          0,   1,  -1,   0
};

// 读 A/B 两相电平并拼成 2 位状态（bit1 = A, bit0 = B）
static inline uint8_t encReadState(void) {
  return (uint8_t)((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B));
}

// A、B 两相都挂 CHANGE 中断：任一引脚电平变化都会进来一次，再靠表判断是否有效
// 注意：中断服务函数里只做读引脚、查表、累加，绝不做 Serial 打印
//       （串口输出很慢，在中断里打印会丢中断甚至触发看门狗复位）
static void IRAM_ATTR encoderISR(void) {
  uint8_t curr = encReadState();
  uint8_t idx  = (uint8_t)((encLastState << 2) | curr);
  encoderClicks += ENC_TABLE[idx];
  encLastState = curr;
}

/* ===================== 11. 编码器调阈值 + 按键操作 ===================== */

// 每个有效计数调整 0.1°；到限位后停住，反向转动立即生效。
// 已经在限位时继续同向转 AUTO_ZERO_EXTRA_CLICKS 个计数，自动把当前姿态取为水平基准，
// 同时把阈值恢复为默认 5.0°（不再停留在限位），不需要编码器带按键。
// 调零后临时锁定旋转 AUTO_ZERO_LOCK_MS：期间不断把 encLastCount 同步为最新 clicks，
// 即直接丢弃锁定期间的脉冲，不改变阈值也不累计；锁定结束后新旋转正常生效，不会跳变。
// 不设方向锁定：解锁后阈值从 5.0° 开始，继续同向旋转会重新经过量程并再次累计触发。
// 只有“上一次已经在限位”才算超量程。
static void handleEncoderThreshold(float rollNow, float pitchNow, uint32_t nowMs) {
  int32_t clicks = encoderClicks;

  // 自动调零后的临时输入锁定：忽略旋转约 1 秒，防止松手前的惯性/误触又把阈值调离 5.0°
  if (encoderInputLocked) {
    encLastCount = clicks;             // 丢弃锁定期间的全部脉冲，解锁时不会积压成一次大跳变
    if ((uint32_t)(nowMs - encoderLockStartMs) < AUTO_ZERO_LOCK_MS) {
      return;                          // 仍在锁定时间内：阈值保持 5.0°，不累计超量程
    }
    encoderInputLocked = false;        // 锁定时间到，自动恢复；本帧先不处理，下一帧起响应新旋转
    return;
  }

  if (clicks == encLastCount) return;

  int32_t delta = clicks - encLastCount;
  encLastCount  = clicks;

  float oldThr = gTiltInfo.thr;
  float thr = oldThr + (float)delta * THR_STEP_PER_CLICK;
  // 对齐到 0.1° 网格，去掉二进制浮点累计残差（否则从 5.0 连续减到 1.0 可能多要一次计数）
  thr = roundf(thr * 10.0f) / 10.0f;
  if (thr < TILT_THR_MIN) thr = TILT_THR_MIN;
  if (thr > TILT_THR_MAX) thr = TILT_THR_MAX;
  gTiltInfo.thr = thr;

  if (thr != oldThr) {
    Serial.printf("[编码器] 报警阈值 = %.1f°\n", gTiltInfo.thr);
  }

  // 刚好从量程内转到限位的那一次不算“继续超量程”；到达限位后还在同向转才开始累计
  bool pushingUpper = (oldThr >= TILT_THR_MAX) && (delta > 0);
  bool pushingLower = (oldThr <= TILT_THR_MIN) && (delta < 0);

  if (pushingUpper || pushingLower) {
    overRangeClicks += (delta > 0) ? delta : -delta;

    if (overRangeClicks >= AUTO_ZERO_EXTRA_CLICKS) {
      // 此刻的 rollNow/pitchNow 尚未减旧基准；更新后本帧的 roll/pitch 即变为 0 附近
      zeroRoll  = rollNow;
      zeroPitch = pitchNow;
      overRangeClicks = 0;
      gTiltInfo.thr = TILT_THR_DEFAULT;   // 阈值不再保持限位，恢复默认 5.0°
      alarmArmed = true;                  // 第一次成功调零后才启用报警；之后一直保持启用
      encoderInputLocked = true;          // 开始临时锁定旋转，避免继续误调阈值
      encoderLockStartMs = nowMs;
      Serial.printf("[自动调零] 超量程同向继续 %d 个计数，基准：roll=%.2f° pitch=%.2f°，阈值恢复默认 %.1f°，报警已启用，编码器锁定 %lu ms\n",
                    AUTO_ZERO_EXTRA_CLICKS, zeroRoll, zeroPitch, gTiltInfo.thr,
                    (unsigned long)AUTO_ZERO_LOCK_MS);
    }
  } else {
    // 已离开限位（阈值被复位或反向转动）：清零超量程累计
    overRangeClicks = 0;
  }
}

// 按键：短按取水平基准；按住满 1 秒恢复默认阈值并清除基准。
// 只有确认按下/松开的那一刻才动作，长按也只触发一次，避免重复执行。
static void handleEncoderButton(uint32_t nowMs, float rollNow, float pitchNow) {
  static uint8_t  stableState  = HIGH;  // 消抖后确认的按键状态
  static uint8_t  lastRawState = HIGH;  // 上一次直接读到的电平
  static uint32_t lastChangeMs = 0;     // 最近一次电平变化的时刻
  static uint32_t pressStartMs = 0;     // 本次按下的起始时刻
  static bool     longFired    = false; // 本次按住是否已经触发过长按

  uint8_t raw = digitalRead(PIN_ENC_SW);

  // 电平一变就重新计时，只有连续稳定 ENC_SW_DEBOUNCE_MS 才认可
  if (raw != lastRawState) {
    lastRawState = raw;
    lastChangeMs = nowMs;
  }

  if (raw != stableState) {
    if ((uint32_t)(nowMs - lastChangeMs) < ENC_SW_DEBOUNCE_MS) return;  // 还在抖动
    stableState = raw;

    if (stableState == LOW) {
      // 确认按下：记录起点，等松开时再判断是短按还是长按
      pressStartMs = lastChangeMs;
      longFired    = false;
      return;
    }

    // 确认松开：中途没有触发长按，就是一次短按 → 取当前姿态为水平基准
    if (!longFired) {
      zeroRoll  = rollNow;
      zeroPitch = pitchNow;
      alarmArmed = true;        // 可选按键短按调零同样算成功调零一次，启用报警
      Serial.printf("[按键] 已取水平基准：roll=%.2f°  pitch=%.2f°，报警已启用\n", zeroRoll, zeroPitch);
    }
    longFired = false;
    return;
  }

  // 一直按住：满 1 秒触发一次长按 → 恢复默认阈值并清除基准
  if ((stableState == LOW) && !longFired &&
      ((uint32_t)(nowMs - pressStartMs) >= ENC_SW_LONG_MS)) {
    longFired = true;

    zeroRoll  = 0.0f;
    zeroPitch = 0.0f;
    gTiltInfo.thr = TILT_THR_DEFAULT;
    alarmArmed = false;          // 水平基准被清除，报警回到“需先调零”的待命状态

    noInterrupts();
    encoderClicks = 0;
    encLastState  = encReadState();  // 同步当前相位，避免复位后首跳变用旧状态
    interrupts();
    encLastCount = 0;
    overRangeClicks = 0;
    encoderInputLocked = false;   // 长按恢复默认同时取消可能仍在进行的临时锁定
    encoderLockStartMs = 0;

    Serial.printf("[按键] 长按：阈值恢复 %.1f°，水平基准已清除，报警已停用（请重新调零启用）\n", TILT_THR_DEFAULT);
  }
}

/* ===================== 12. 判定：合成倾角 + PASS/FAIL（唯一更新点） =====================
 * 这里集中计算 tilt 并更新 gTiltInfo，B（OLED）和 D（蜂鸣器/LED）只读结果。
 * 报警使能 alarmArmed：上电为 false，直到用户成功调零一次才允许进入 FAIL；
 * 未调零前无论姿态如何都输出 PASS（屏幕显示 SET 0、蜂鸣器静音），避免上电就误报。
 * 滞回逻辑：
 *   PASS → FAIL：tilt > thr 且持续 FAIL_HOLD_MS（300ms），过滤瞬时抖动；
 *   FAIL → PASS：tilt < thr - PASS_HYSTERESIS_DEG（回差 0.3°），立即恢复。
 * ========================================================================== */
static void updateTiltInfo(float rollDeg, float pitchDeg, uint32_t nowMs) {
  static uint32_t overSinceMs     = 0;      // 开始超过阈值的时刻
  static bool     overTimerActive = false;  // 超阈值计时是否在进行

  gTiltInfo.roll  = rollDeg;
  gTiltInfo.pitch = pitchDeg;

  // 合成倾角：台面法线与重力方向的夹角，绕两个轴同时倾斜时也准确
  // tilt = acos(cos(roll) * cos(pitch))；小角度下近似 sqrt(roll²+pitch²)，这里用精确式
  float cosTilt = cosf(rollDeg * DEG_TO_RAD_F) * cosf(pitchDeg * DEG_TO_RAD_F);
  if (cosTilt >  1.0f) cosTilt =  1.0f;     // acos 的定义域保护，避免 NaN
  if (cosTilt < -1.0f) cosTilt = -1.0f;
  gTiltInfo.tilt = acosf(cosTilt) * RAD_TO_DEG_F;

  // 尚未调零：报警程序处于待命/未启用状态，角度照常显示，但状态保持 PASS、不累计超差计时
  if (!alarmArmed) {
    gTiltInfo.status = TILT_STATUS_PASS;
    overTimerActive = false;
    return;
  }

  switch (gTiltInfo.status) {
    case TILT_STATUS_PASS:
      if (gTiltInfo.tilt > gTiltInfo.thr) {
        if (!overTimerActive) {
          overTimerActive = true;
          overSinceMs     = nowMs;
        } else if ((uint32_t)(nowMs - overSinceMs) >= FAIL_HOLD_MS) {
          gTiltInfo.status = TILT_STATUS_FAIL;
          overTimerActive  = false;   // 判 FAIL 后不再需要计时
        }
      } else {
        overTimerActive = false;      // 中途回落到阈值内，计时重新开始
      }
      break;

    case TILT_STATUS_FAIL:
      // 回差：必须低于 thr-0.3° 才认为调平完成，防止临界值反复跳 PASS/FAIL
      if (gTiltInfo.tilt < (gTiltInfo.thr - PASS_HYSTERESIS_DEG)) {
        gTiltInfo.status = TILT_STATUS_PASS;
      }
      break;
  }
}

/* ===================== 13. 蜂鸣器报警（D 部分：只读 gTiltInfo） ===================== */

static bool     buzzerIsOn         = false;  // 当前时刻蜂鸣器是否正在发声
static bool     buzzerAlarmActive  = false;  // 上一帧是否处于超差报警状态（用于检测进入报警的瞬间）
static uint32_t buzzerPhaseStartMs = 0;      // 本段“响”或“停”开始的时刻

// 底层输出：按蜂鸣器类型选择 GPIO 电平或 tone() 方波
static void buzzerWriteOutput(bool on) {
#if BUZZER_USE_TONE
  if (on) {
    tone(BUZZER_PIN, BUZZER_TONE_HZ);        // 无源蜂鸣器：输出 2.7kHz 方波
  } else {
    noTone(BUZZER_PIN);
    digitalWrite(BUZZER_PIN, LOW);
  }
#else
  // 有源蜂鸣器模块：默认低电平触发；静音电平和触发极性由配置宏决定
  digitalWrite(BUZZER_PIN, on ? BUZZER_ACTIVE_LEVEL : BUZZER_IDLE_LEVEL);
#endif
}

// 上电初始化：先让蜂鸣器保持静音，校准/报错阶段不会乱响
static void buzzerInit(void) {
#if BUZZER_USE_TONE
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);
  digitalWrite(BUZZER_PIN, LOW);
#else
  // 先把输出锁存写成静音电平，再切换为输出，避免上电瞬间误响
  digitalWrite(BUZZER_PIN, BUZZER_IDLE_LEVEL);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, BUZZER_IDLE_LEVEL);
#endif
  buzzerIsOn         = false;
  buzzerAlarmActive  = false;
  buzzerPhaseStartMs = 0;
}

// 在 loop() 每次采样/判定后调用，也可在读取传感器失败的周期调用。
// 非阻塞状态机：
//   已调零启用报警，且进入 FAIL、传感器数据新鲜 → 立即响 BUZZER_BEEP_ON_MS → 停 BUZZER_BEEP_OFF_MS → 再响……
//   恢复 PASS 或传感器失联 >500ms → 立即静音并复位状态。
// 是否报警看 alarmArmed 与 updateTiltInfo() 写出的 gTiltInfo.status；
// 上电未调零时 alarmArmed=false、status 强制 PASS，蜂鸣器不会响。
static void updateBuzzer(uint32_t nowMs) {
  const bool sensorFresh = (uint32_t)(nowMs - lastGoodSampleMs) <= SENSOR_LOST_MS;
  const bool alarmActive = alarmArmed && (gTiltInfo.status == TILT_STATUS_FAIL) && sensorFresh;

  // ---- 不需要报警：响到一半也立刻关断 ----
  if (!alarmActive) {
    if (buzzerIsOn) {
      buzzerWriteOutput(false);
      buzzerIsOn = false;
    }
    buzzerAlarmActive = false;
    return;
  }

  // ---- 刚进入报警：第一帧立即发声，不先空白等待 ----
  if (!buzzerAlarmActive) {
    buzzerAlarmActive  = true;
    buzzerIsOn         = true;
    buzzerPhaseStartMs = nowMs;
    buzzerWriteOutput(true);
    return;
  }

  // ---- 已经处于报警：按时间在“响”和“停”之间切换 ----
  const uint32_t phaseElapsed = (uint32_t)(nowMs - buzzerPhaseStartMs);
  if (buzzerIsOn) {
    if (phaseElapsed >= BUZZER_BEEP_ON_MS) {
      buzzerWriteOutput(false);
      buzzerIsOn         = false;
      buzzerPhaseStartMs = nowMs;
    }
  } else {
    if (phaseElapsed >= BUZZER_BEEP_OFF_MS) {
      buzzerWriteOutput(true);
      buzzerIsOn         = true;
      buzzerPhaseStartMs = nowMs;
    }
  }
}

/* ===================== 14. OLED 初始化与显示 ===================== */

// 初始化 SSD1306。先确认地址有 ACK 再调用 display.begin()，
// 因为 Adafruit_SSD1306::begin() 在没有屏幕时也会返回 true，不能只靠返回值判断在线。
static bool initDisplay(void) {
  uint8_t candidates[2] = {OLED_ADDR_PRIMARY, OLED_ADDR_ALT};
  if (oledAddr == OLED_ADDR_ALT) {          // 扫描到 0x3D 时优先尝试备用地址
    candidates[0] = OLED_ADDR_ALT;
    candidates[1] = OLED_ADDR_PRIMARY;
  }

  for (uint8_t i = 0; i < 2 && !displayReady; i++) {
    uint8_t addr = candidates[i];
    if (!i2cProbe(addr)) continue;

    // 关键：periphBegin=false。Wire 已用 GPIO8/9 初始化并设为 400kHz，
    // 不让库再次调用 Wire.begin() 覆盖自定义引脚。
    if (display.begin(SSD1306_SWITCHCAPVCC, addr, false, false)) {
      oledAddr    = addr;
      displayReady = true;
    }
  }

  if (!displayReady) {
    Serial.println("[OLED] 未发现 SSD1306（0x3C/0x3D）；倾角解算和串口 CSV 继续运行，屏幕不可用");
    return false;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);              // 数值右对齐，禁止意外换行
  display.display();
  Serial.printf("[OLED] SSD1306 128x64 就绪，I2C 地址 0x%02X，刷新率约 %lu Hz\n",
                oledAddr, 1000UL / DISPLAY_REFRESH_MS);
  return true;
}

// 默认 5x7 字体按像素宽度水平居中；top 是文字可见区域最上面的 y 坐标
static void drawCenteredText(const char *text, int16_t top, uint8_t size) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(size);
  display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((OLED_WIDTH - (int16_t)w) / 2 - x1, top - y1);
  display.print(text);
}

// 启动、校准、报错共用的提示页面。最多 4 行说明，传 nullptr 表示不显示该行。
static void showMessageScreen(const char *title, const char *line1,
                              const char *line2 = nullptr, const char *line3 = nullptr,
                              const char *line4 = nullptr) {
  if (!displayReady) return;

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  drawCenteredText(title, 2, 1);
  display.drawFastHLine(0, 12, OLED_WIDTH, SSD1306_WHITE);

  const char *lines[4] = {line1, line2, line3, line4};
  for (uint8_t i = 0; i < 4; i++) {
    if (lines[i] != nullptr) drawCenteredText(lines[i], 20 + i * 11, 1);
  }
  display.display();
}

// 把角度格式化为带符号、固定 1 位小数；把 -0.0 规整为 +0.0
static void formatAngle(float angle, char *text, size_t textSize) {
  if (isnan(angle) || isinf(angle)) {
    snprintf(text, textSize, "--.-");
    return;
  }
  if (fabsf(angle) < 0.05f) angle = 0.0f;
  snprintf(text, textSize, "%+.1f", angle);
}

// 两个页面共用的状态徽标（固定在顶栏右侧）：
//   未调零 → 空心框“SET 0”，提示先调零，此时报警未启用；
//   已调零 + PASS → 空心框“PASS”；已调零 + FAIL → 反白块“FAIL”。
// 单色 SSD1306 不能显示真正的红色；用“反白 + 感叹号警告图标 + WARNING 文字”表达告警。
static void drawStatusBadge(int16_t x, int16_t y) {
  const int16_t w = 32, h = 11;
  display.setTextSize(1);

  // 尚未成功调零：只提示 SET 0，不显示 PASS（避免误以为已经合格）
  if (!alarmArmed) {
    display.drawRoundRect(x, y, w, h, 2, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(x + 1, y + 2);   // "SET 0" 宽 30px，左右各留 1px
    display.print("SET 0");
    return;
  }

  const bool isFail = (gTiltInfo.status == TILT_STATUS_FAIL);
  const char *badge = isFail ? "FAIL" : "PASS";
  if (isFail) {
    display.fillRoundRect(x, y, w, h, 2, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  } else {
    display.drawRoundRect(x, y, w, h, 2, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
  }
  display.setCursor(x + 4, y + 2);
  display.print(badge);
  display.setTextColor(SSD1306_WHITE);
}

// 两个页面共用的醒目阈值顶栏：
//   左上是反白圆角小标签“THR”（自动调零后的 1 秒临时锁定期内显示“LOCK”），
//   紧接着 2 倍字号的大号白色阈值数字 + 圆环“°”，
//   比旧版与标签同字号的小字更醒目；不采用整块白底黑字，避免经典字模的 0 在亮背景上发糊。
//   阈值从 5.0° 调到 10.0° 时数字由 3 字符变为 4 字符，整组在 x=0..83 内自动居中。
//   y=16 画整行分隔线；右侧 x=94..125 是状态徽标。两个页面都调用本函数。
static void drawThresholdHeader(void) {
  float thr = gTiltInfo.thr;
  if (isnan(thr) || isinf(thr)) thr = 0.0f;
  char valueText[10];
  snprintf(valueText, sizeof(valueText), "%.1f", thr);

  // 默认 5x7 字体：size1 每字符 6px，size2 每字符 12px
  const int16_t labelW = 24;                 // 反白 "THR" 标签宽 24px
  const int16_t gap = 3;
  const int16_t ringPart = 6;                // 到圆环中心的间距 + 圆环右半边
  const int16_t numW = (int16_t)strlen(valueText) * 12;
  const int16_t totalW = labelW + gap + numW + ringPart;   // 3 位小数 69px；4 位小数 81px
  int16_t startX = (84 - totalW) / 2;
  if (startX < 1) startX = 1;
  int16_t numX = startX + labelW + gap;

  display.setTextWrap(false);

  // 反白小标签：平时为 THR；自动调零后临时锁定期间显示 LOCK（宽 24px，刚好放进 24px 标签）
  display.fillRoundRect(startX, 3, labelW, 9, 2, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setTextSize(1);
  if (encoderInputLocked) {
    display.setCursor(startX, 4);
    display.print("LOCK");
  } else {
    display.setCursor(startX + 3, 4);
    display.print("THR");
  }

  // 大号阈值：白色、2 倍字号，紧跟在 THR 标签后
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(numX, 1);                // 可见高 14px：y=1..14
  display.print(valueText);
  display.drawCircle(numX + numW + 3, 4, 2, SSD1306_WHITE);

  // 分隔线与右侧状态徽标
  display.drawFastHLine(0, 16, OLED_WIDTH, SSD1306_WHITE);
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  drawStatusBadge(94, 2);
}

// 主界面：只读取 gTiltInfo，不在显示层重新解算或判定。
// 128x64 布局：
//   y= 0..14  顶栏：左侧反白 THR 小标签（锁定时短暂显示 LOCK）+ 2 倍字号大号阈值，右侧 SET 0 / PASS / FAIL
//   y=16      分隔线
//   y=18/33/48 三行：小字标签 + 2 倍字号数值（高 14px）+ 右上角小圆环作角度符号“°”
static void renderTiltScreen(void) {
  if (!displayReady) return;

  const int16_t VALUE_RIGHT_X = 117;   // 数值光标允许占用的最右边界（不含）
  const int16_t DEGREE_CENTER_X = 123; // “°”小圆环圆心

  display.clearDisplay();
  display.setTextWrap(false);
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  // ---- 顶栏：醒目的反白阈值块 + 状态徽标 ----
  drawThresholdHeader();

  // ---- 三行角度：ROLL / PITCH / TILT ----
  const char *labels[3] = {"ROLL", "PITCH", "TILT"};
  const float values[3] = {gTiltInfo.roll, gTiltInfo.pitch, gTiltInfo.tilt};

  for (uint8_t i = 0; i < 3; i++) {
    int16_t rowY = 18 + (int16_t)i * 15;   // 18, 33, 48；可见高 14px，底行到 y=61，仍在屏内

    // 左列小标签，相对 14px 大字垂直居中
    display.setTextSize(1);
    display.setCursor(2, rowY + 4);
    display.print(labels[i]);

    // 右列带符号大字，右对齐；1 位小数，范围覆盖 ±180.0°
    char valueText[12];
    formatAngle(values[i], valueText, sizeof(valueText));
    display.setTextSize(2);
    int16_t bx1, by1;
    uint16_t bw, bh;
    display.getTextBounds(valueText, 0, 0, &bx1, &by1, &bw, &bh);
    int16_t valueX = VALUE_RIGHT_X - (int16_t)bw - bx1;
    display.setCursor(valueX, rowY);
    display.print(valueText);

    // 字号限制无法直接显示“°”，用空心小圆环画角度符号，符合仪表读数习惯
    display.drawCircle(DEGREE_CENTER_X, rowY + 3, 2, SSD1306_WHITE);
  }

  display.display();
}

// 晶圆对准模拟页右侧的小号角度读数：R/P + 带符号 1 位小数 + 自绘“°”圆环
static void drawCompactAngle(char axis, float value, int16_t top) {
  char number[12];
  char label[16];
  formatAngle(value, number, sizeof(number));
  snprintf(label, sizeof(label), "%c%s", axis, number);

  display.setTextSize(1);
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(label, 0, 0, &x1, &y1, &w, &h);

  // 右侧文字区 x=62..127，宽 66px；让“数值 + 角度圆环”整体在其中居中
  const int16_t regionX = 62, regionW = 66;
  const int16_t groupW = (int16_t)w + 6;   // 文本宽 + 空隙 + 半径 2 的圆环
  int16_t startX = regionX + (regionW - groupW) / 2;
  display.setCursor(startX, top);
  display.print(label);
  display.drawCircle(startX + (int16_t)w + 3, top + 3, 2, SSD1306_WHITE);
}

// 晶圆对准模拟页（WAFER SIM）：
//   左边：外圈=晶圆/载台靶面，十字=固定靶心，圆角方框=模拟芯片（Die）。
//         芯片框的圆心按 roll/pitch 成比例偏移（±8px 内），并用短线从靶心指向芯片，
//         所以平了时芯片框与十字靶心重合，歪了时明显偏心、倾斜越大偏得越多。
//   顶栏：与角度页相同的反白大号阈值块 + 状态徽标，轮播到本页也始终能清楚看到阈值。
//   右边：状态图标 + ALIGNED / WARNING，以及紧凑的 R/P 角度读数。
//   未调零：顶栏 SET 0、右侧 SET ZERO，不显示对勾/警告，蜂鸣器不报警；
//   PASS：空心 PASS 徽标 + 圆圈对勾；FAIL：反白 FAIL 徽标 + 实心圆感叹号 + WARNING。
//   说明：偏移量是为了演示“晶圆/芯片对准”而做的视觉映射，不是真实光刻机对准精度。
static void renderWaferScreen(void) {
  if (!displayReady) return;

  display.clearDisplay();
  display.setTextWrap(false);
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  // ---- 顶栏：与角度页一致的醒目阈值块 + 状态徽标 ----
  drawThresholdHeader();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  // ---- 模拟页标记（原顶栏位置让给大号阈值）----
  display.setCursor(2, 18);
  display.print("WAFER SIM");

  // ---- 左侧：晶圆靶面 + 移动的芯片框 ----
  const int16_t CX = 32, CY = 45, WAFER_R = 17;
  const int16_t MAX_OFFSET = 8;       // 芯片中心相对靶心的最大像素偏移
  const int16_t CHIP_SIZE = 17;       // 芯片框边长（中心在 chipX+8, chipY+8）

  float roll = gTiltInfo.roll;
  float pitch = gTiltInfo.pitch;
  if (isnan(roll) || isinf(roll)) roll = 0.0f;
  if (isnan(pitch) || isinf(pitch)) pitch = 0.0f;

  // 视觉映射：1° 约对应 1 像素的芯片位移；pitch 为正时芯片上移，roll 为正时右移
  int16_t dx = (int16_t)roundf(roll);
  int16_t dy = (int16_t)roundf(-pitch);
  if (dx < -MAX_OFFSET) dx = -MAX_OFFSET;
  if (dx >  MAX_OFFSET) dx =  MAX_OFFSET;
  if (dy < -MAX_OFFSET) dy = -MAX_OFFSET;
  if (dy >  MAX_OFFSET) dy =  MAX_OFFSET;

  display.drawCircle(CX, CY, WAFER_R, SSD1306_WHITE);       // 晶圆外圈
  display.drawFastHLine(CX - 14, CY, 29, SSD1306_WHITE);    // 固定靶心横线
  display.drawFastVLine(CX, CY - 14, 29, SSD1306_WHITE);    // 固定靶心竖线

  int16_t chipCX = CX + dx;
  int16_t chipCY = CY + dy;
  if (dx != 0 || dy != 0) {
    display.drawLine(CX, CY, chipCX, chipCY, SSD1306_WHITE); // 靶心 → 芯片中心的偏差矢量
  }
  display.drawRoundRect(chipCX - CHIP_SIZE / 2, chipCY - CHIP_SIZE / 2,
                        CHIP_SIZE, CHIP_SIZE, 2, SSD1306_WHITE);

  // ---- 右侧：状态图标与文字 ----
  const bool isFail = (gTiltInfo.status == TILT_STATUS_FAIL);
  const int16_t ICON_CX = 71, ICON_CY = 27;
  if (!alarmArmed) {
    // 未调零：只提示需要先调零，不显示对勾或警告图标；此时报警未启用
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(71, 24);          // 右侧区域 x=62..127 宽 66，居中显示 48px 的 "SET ZERO"
    display.print("SET ZERO");
  } else if (isFail) {
    // 实心圆 + 黑色感叹号：单色屏上的高对比警告标志
    display.fillCircle(ICON_CX, ICON_CY, 6, SSD1306_WHITE);
    display.drawFastVLine(ICON_CX, ICON_CY - 4, 4, SSD1306_BLACK);
    display.fillRect(ICON_CX - 1, ICON_CY + 2, 3, 2, SSD1306_BLACK);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(80, 24);
    display.print("WARNING");
  } else {
    // 空心圆 + 对勾
    display.drawCircle(ICON_CX, ICON_CY, 6, SSD1306_WHITE);
    display.drawLine(ICON_CX - 3, ICON_CY,     ICON_CX - 1, ICON_CY + 2, SSD1306_WHITE);
    display.drawLine(ICON_CX - 1, ICON_CY + 2, ICON_CX + 3, ICON_CY - 2, SSD1306_WHITE);
    display.drawLine(ICON_CX - 3, ICON_CY + 1, ICON_CX - 1, ICON_CY + 3, SSD1306_WHITE);
    display.drawLine(ICON_CX - 1, ICON_CY + 3, ICON_CX + 3, ICON_CY - 1, SSD1306_WHITE);
    display.setCursor(80, 24);
    display.print("ALIGNED");
  }

  // ---- 右侧下方：两轴读数，实时驱动左侧芯片框 ----
  drawCompactAngle('R', roll, 39);
  drawCompactAngle('P', pitch, 51);

  display.display();
}

// 由主循环调用：刷新到点才画，单次瞬时读失败 <500ms 时保留上次读数；
// 持续读不到传感器则切到报错页，避免屏幕一直停留在过期角度上。
static void updateDisplayIfDue(uint32_t nowMs) {
  if (!displayReady) return;
  if ((uint32_t)(nowMs - lastDisplayMs) < DISPLAY_REFRESH_MS) return;
  lastDisplayMs = nowMs;

  if ((uint32_t)(nowMs - lastGoodSampleMs) > SENSOR_LOST_MS) {
    showMessageScreen("SENSOR TIMEOUT", "MPU6050 not responding", "Check sensor wiring",
                      "SDA=GPIO8 SCL=GPIO9", "Reset after checking");
  } else {
    // 每 PAGE_ROTATE_MS 在两页之间切换：角度仪表页 ↔ 晶圆对准模拟页
    if ((uint32_t)(nowMs - lastPageMs) >= PAGE_ROTATE_MS) {
      lastPageMs = nowMs;
      displayPage ^= 1;
    }
    if (displayPage == 0) renderTiltScreen();
    else renderWaferScreen();
  }
}

/* ===================== 15. 初始化流程 ===================== */

void setup() {
  Serial.begin(115200);
  delay(300);                      // 等串口监视器打开（不要用 while(!Serial)，USB 口会卡死）

  Serial.println();
  Serial.println("=== 半导体载台调平演示（A+B+D：传感器 + OLED 显示 + 蜂鸣器报警）===");
  Serial.println("使用说明：");
  Serial.println("  1) 旋转编码器 → 调阈值（0.1°/有效计数，1.0~10.0°，默认 5.0°）；");
  Serial.println("  2) 上电报警待命：屏幕显示 SET 0，蜂鸣器不响；必须先成功调零一次，才启用 PASS/FAIL 报警；");
  Serial.println("  3) 无按键调零：阈值到 10.0° 或 1.0° 后继续同向转 10 个计数 → 当前姿态取为水平基准，阈值恢复默认 5.0°，启用报警；随后编码器临时锁定 1 秒（顶部显示 LOCK，旋转被忽略且不累计），解锁后可继续同向旋转再次触发；");
  Serial.println("  4) 若编码器带按压开关并已接 S→GPIO21：短按调零并启用报警；长按 1 秒恢复 5.0°、清除基准，并重新待命（需再次调零）；");
  Serial.println("  5) 已启用报警后：倾角持续超过阈值 300ms → FAIL 且蜂鸣器间歇报警；恢复 PASS 后立即静音。");

  // 0) 先初始化蜂鸣器并保持静音：校准、传感器报错阶段不会乱响
  buzzerInit();
#if BUZZER_USE_TONE
  Serial.printf("[蜂鸣器] GPIO%d，无源蜂鸣器 tone %uHz；调零启用后，FAIL 时响 %lu ms / 停 %lu ms 循环\n",
                BUZZER_PIN, BUZZER_TONE_HZ,
                (unsigned long)BUZZER_BEEP_ON_MS, (unsigned long)BUZZER_BEEP_OFF_MS);
#else
  Serial.printf("[蜂鸣器] GPIO%d，有源蜂鸣器 %s 触发；调零启用后，FAIL 时响 %lu ms / 停 %lu ms 循环\n",
                BUZZER_PIN, (BUZZER_ACTIVE_LEVEL == LOW) ? "LOW（低电平）" : "HIGH（高电平）",
                (unsigned long)BUZZER_BEEP_ON_MS, (unsigned long)BUZZER_BEEP_OFF_MS);
#endif

  // 1) 初始化 EC11：A/B 上拉输入 + 双相 CHANGE 中断；S(GPIO21) 是可选的按压开关
  pinMode(PIN_ENC_A,  INPUT_PULLUP);   // 模块内部通常已有上拉，这里再加内部上拉更稳
  pinMode(PIN_ENC_B,  INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);   // 按压开关：按下读到 LOW，松开读到 HIGH
  encLastState = encReadState();       // 先记录静止时状态，避免第一次中断被误判成跳变
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), encoderISR, CHANGE);
  Serial.printf("[编码器] A=GPIO%d B=GPIO%d S=GPIO%d 就绪（GPIO18 留作板载 RGB 灯），按键初始状态: %s\n",
                PIN_ENC_A, PIN_ENC_B, PIN_ENC_SW,
                (digitalRead(PIN_ENC_SW) == LOW) ? "按下" : "松开");
  if (digitalRead(PIN_ENC_SW) == LOW) {
    Serial.println("[提示] 上电时 S(GPIO21)=LOW：若没有按住按键，请检查 S 是否误接；只接 A/B 时该脚应为 HIGH。");
  }

  // 2) 启动 I2C：指定 SDA/SCL 引脚，并设置 400kHz
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(I2C_FREQ_HZ);
  delay(10);

  // 3) 扫描总线：同时识别 OLED（0x3C/0x3D）与 MPU6050（0x68/0x69）
  uint8_t found = scanI2C();

  // 4) 先初始化 OLED，后续校准提示和传感器报错都能显示在屏幕上
  initDisplay();

  if (found == 0) {
    // 找不到传感器：屏幕显示英文接线提示，串口持续输出中文错误，修复后按 RST
    showMessageScreen("CONNECTION ERROR", "MPU6050 not found", "Check wiring:",
                      "SDA=GPIO8 SCL=GPIO9", "Fix then press RST");
    while (true) {
      Serial.println("[错误] 未找到 MPU6050，程序停止。请检查接线后按 RST 重启。");
      delay(3000);
    }
  }
  mpuAddr = found;
  if (mpuAddr != MPU6050_ADDR_DEFAULT) {
    Serial.printf("[提示] 器件地址为 0x%02X（AD0 接高电平），程序已自动适配\n", mpuAddr);
  }

  // 5) 读 WHO_AM_I 确认芯片型号
  uint8_t who = mpuReadReg(REG_WHO_AM_I);
  Serial.printf("[MPU6050] WHO_AM_I = 0x%02X（MPU6050 正常为 0x68）\n", who);
  if (who != 0x68) {
    Serial.println("[提示] WHO_AM_I 非 0x68，可能是 MPU6500 等兼容芯片，程序将继续运行");
  }

  // 6) 配置寄存器
  initMPU6050();

  // 7) 静止校准陀螺零偏（屏幕在整个校准期间保持提示）
  showMessageScreen("TILT MONITOR", "MPU6050 online", "CALIBRATING...",
                    "Keep sensor still", "about 4 seconds");
  calibrateGyro();

  // 8) 显示初始读数并打印当前阈值与 CSV 表头，后续由 loop() 更新
  lastGoodSampleMs = millis();
  lastDisplayMs    = lastGoodSampleMs;
  lastPageMs       = lastGoodSampleMs;
  displayPage      = 0;              // 校准完成先显示角度仪表页
  renderTiltScreen();

  Serial.printf("[判定] 默认阈值 %.1f°，倾角需持续超过 %lu ms 才判 FAIL\n",
                gTiltInfo.thr, (unsigned long)FAIL_HOLD_MS);
  Serial.println("t_ms,roll,pitch,tilt,status,thr");
}

/* ===================== 16. 主循环：采样 → 解算 → 判定 → 蜂鸣器 / 显示 / 输出 ===================== */

void loop() {
  static uint32_t nextTick   = micros();  // 下一次循环的绝对时刻
  static uint32_t lastMicros = micros();  // 上次成功采样的时刻，用于实测 dt
  static uint32_t loopCount  = 0;

  static float rollFused   = 0.0f;   // 互补滤波后的横滚角（绝对，未减基准）
  static float pitchFused  = 0.0f;   // 互补滤波后的俯仰角（绝对，未减基准）
  static bool  firstSample = true;

  // ---------- 1) 读原始数据 ----------
  int16_t rawAx, rawAy, rawAz, rawGx, rawGy, rawGz;
  if (!mpuReadRaw(&rawAx, &rawAy, &rawAz, &rawGx, &rawGy, &rawGz)) {
    // 单次读失败（总线抖动）就跳过这一次，不积分，保持节奏
    uint32_t failMs = millis();
    updateBuzzer(failMs);           // 短暂抖动期间维持原报警；失联 >500ms 立即静音
    updateDisplayIfDue(failMs);     // 连续失败超过 500ms 时屏幕显示 SENSOR TIMEOUT
    nextTick += LOOP_PERIOD_US;
    while ((int32_t)(micros() - nextTick) < 0) { /* 等待到下一周期 */ }
    return;
  }
  (void)rawGz;   // 调平不需要偏航角，Z 轴陀螺不参与解算（校准仍会用到它，见 calibrateGyro）

  // ---------- 2) 实测 dt 并做异常保护 ----------
  uint32_t nowUs = micros();
  float dt = (float)(nowUs - lastMicros) * 1e-6f;   // 无符号相减自动处理溢出
  lastMicros = nowUs;

  // dt 太小（重复读）或太大（被串口/中断长时间阻塞）都不可信，用标称周期替代
  if (dt <= 0.0f || dt > MAX_DT_S) {
    dt = (float)LOOP_PERIOD_US * 1e-6f;
  }

  // ---------- 3) 原始值换算成物理量 ----------
  float ax = (float)rawAx / ACCEL_LSB_PER_G[MPU_ACCEL_FS_SEL];   // 单位 g
  float ay = (float)rawAy / ACCEL_LSB_PER_G[MPU_ACCEL_FS_SEL];
  float az = (float)rawAz / ACCEL_LSB_PER_G[MPU_ACCEL_FS_SEL];

  // 陀螺先扣掉校准得到的零偏，再换算成 °/s
  float gx = ((float)rawGx - gyroBiasX) / GYRO_LSB_PER_DPS[MPU_GYRO_FS_SEL];
  float gy = ((float)rawGy - gyroBiasY) / GYRO_LSB_PER_DPS[MPU_GYRO_FS_SEL];

  // ---------- 4) 由重力分量算加速度计角度（绝对角） ----------
  // roll  ：绕 X 轴转动的角度，重力落在 Y-Z 平面
  // pitch ：绕 Y 轴转动的角度，重力落在 X-Z 平面
  float rollAcc  = atan2f(ay, az) * RAD_TO_DEG_F;
  float pitchAcc = atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD_TO_DEG_F;

  // ---------- 5) 判断加速度计是否可信 ----------
  // 静止时 |a| ≈ 1g。偏离超过 0.25g 说明有额外线加速度（敲击台面、手碰、搬动），
  // 此时重力方向被扰动，把加速度权重降到极小，只信陀螺，避免判定被短时冲击带偏。
  float aNorm = sqrtf(ax * ax + ay * ay + az * az);
  float wAcc  = 1.0f - COMP_ALPHA;                 // 正常时加速度权重 0.05
  if (fabsf(aNorm - ACC_NORM_G) > ACC_TRUST_BAND_G) {
    wAcc = ACC_WEIGHT_MIN;                         // 受扰动：权重 0.001
  }
  float alphaEff = 1.0f - wAcc;

  // ---------- 6) 互补滤波 ----------
  if (firstSample) {
    // 第一帧直接用加速度角初始化，省掉从 0° 慢慢收敛的过程
    rollFused  = rollAcc;
    pitchFused = pitchAcc;
    firstSample = false;
  }

  // 陀螺积分（预测） + 加速度角修正，两项按权重加权
  rollFused  = alphaEff * (rollFused  + gx * dt) + wAcc * rollAcc;
  pitchFused = alphaEff * (pitchFused + gy * dt) + wAcc * pitchAcc;

  // ---------- 7) 可选按键（S→GPIO21）：短按取水平基准 / 长按恢复默认 ----------
  uint32_t nowMs = millis();
  lastGoodSampleMs = nowMs;          // 本帧成功读到传感器，记录“数据新鲜”的时刻
  handleEncoderButton(nowMs, rollFused, pitchFused);

  // ---------- 8) 编码器旋转：0.1°/计数调阈值；到限位后继续同向 10 个计数自动调零 ----------
  handleEncoderThreshold(rollFused, pitchFused, nowMs);

  // ---------- 9) 相对基准的倾角与 PASS/FAIL 判定（集中在这一处） ----------
  updateTiltInfo(rollFused - zeroRoll, pitchFused - zeroPitch, nowMs);

  // ---------- 10) 蜂鸣器报警（非阻塞）：只读同一个 gTiltInfo.status ----------
  // FAIL 开始的那一帧立即响，之后由 updateBuzzer() 内部按 millis() 切换“响 200ms / 停 300ms”；
  // PASS 或传感器失联超过 500ms 时立刻静音。这里没有 delay()，不阻塞采样和显示。
  updateBuzzer(nowMs);

  // ---------- 11) OLED 显示（约 10Hz）：只读 gTiltInfo ----------
  // display.display() 整屏发送约 1KB，会阻塞约 20~30ms；每 100ms 才刷一次。
  // 刷新后的下一帧 dt 用实测值（约 25~30ms < MAX_DT_S）参与陀螺积分，采样平均频率略降。
  // 阈值判定的 300ms 延时和按键计时都用 millis()，不受主循环变慢影响。
  updateDisplayIfDue(nowMs);

  // ---------- 12) CSV 输出（每 4 次成功采样一行；启用 OLED 后平均约 40Hz） ----------
  loopCount++;
  if ((loopCount % CSV_EVERY_N_LOOPS) == 0) {
    Serial.printf("%lu,%.2f,%.2f,%.2f,%s,%.1f\n",
                  (unsigned long)nowMs,
                  gTiltInfo.roll,
                  gTiltInfo.pitch,
                  gTiltInfo.tilt,
                  (gTiltInfo.status == TILT_STATUS_FAIL) ? "FAIL" : "PASS",
                  gTiltInfo.thr);
  }

  // ---------- 13) 固定周期等待 ----------
  nextTick += LOOP_PERIOD_US;
  if ((int32_t)(micros() - nextTick) > (int32_t)LOOP_PERIOD_US) {
    // 落后超过一个周期（严重超时），放弃追赶，重新对齐时间基准
    nextTick = micros();
  }
  while ((int32_t)(micros() - nextTick) < 0) {
    // 忙等到下一个 5ms 周期
  }
}
