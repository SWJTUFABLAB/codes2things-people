/*
 * ============================================================================
 *  ESP32-S3 宠物自动补水器固件 —— 方案 B（实拍全套硬件定制版）
 *  功能：水盆自动补水 + HC-SR04 超声波防干烧 + 浊度/TDS 水质双监测
 *        + 红绿 LED 状态指示 + 双 HW-803 继电器 + KCD1 船型开关扩展
 * ============================================================================
 *
 * 【实拍主控与 Arduino IDE 烧录配置（合宙 CORE-ESP32S3-A10）】
 *   - 主控板卡：合宙 CORE-ESP32S3-A10 (背面印 LUATOS.COM/T/ESP32S3)
 *   - 串口与开关：板载 CH343 USB 转串口；PSRAM 焊盘空焊；
 *     正面右侧 1 位黑色拨码开关是【USB / CH343 模式切换开关】（不是电源开关！）：
 *       上方丝印 USB（对应开关 ON 侧）、下方丝印 CH343（对应开关 1 侧），出厂实拍已在 CH343(1) 侧
 *   - Arduino IDE 配置建议：
 *       1. 开发板：ESP32S3 Dev Module
 *       2. PSRAM：Disabled（严禁开启，实拍板卡 PSRAM 为空焊！）
 *       3. 推荐模式：保持拨码开关在 CH343（1 侧，勿拨向 ON/USB）+ 安装 CH343SER 驱动
 *          + USB CDC On Boot：Disabled（选 CH343 对应 COM 口，波特率 115200）
 *       4. 免驱备选：若将拨码开关拨向 USB（ON 侧）走原生 USB，则须将 USB CDC On Boot 改为 Enabled
 *   - 第三方库依赖：0（全部使用 ESP32 内置核心库，无需安装任何额外库！）
 *
 * 【最终锁定真实丝印引脚表（与 docs/wiring_and_assembly.md 100% 一致）】
 *   - G1  (ADC1_CH0) -> PIN_TURBIDITY    : 红色浊度模块 OUT (首选 3V3 供电)
 *   - G2  (ADC1_CH1) -> PIN_TDS          : 蓝色 TDS BOARD V1.0 AO (3V3 供电, 0~2.3V)
 *   - G4  (ADC1_CH3) -> PIN_BASIN_SENSOR : 绿色水位检测模块 O（黑线！）
 *   - G6             -> PIN_RELAY_PUMP   : HW-803 #1 IN（12V 补水泵，必接，H 档高电平触发）
 *   - G7             -> PIN_RELAY_AUX    : HW-803 #2 IN（预留第 2 路换水/联动，H 档高电平触发）
 *   - G8             -> PIN_ULTRA_TRIG   : HC-SR04 超声波 Trig（10us 触发脉冲）
 *   - G9             -> PIN_ULTRA_ECHO   : HC-SR04 超声波 Echo（5V 供电时必经分压进 G9，纯 INPUT）
 *   - G12            -> PIN_PAUSE_SWITCH : KCD1 #2 船型开关（可选暂停维护开关，接 G12 与 GND）
 *   - G13            -> PIN_LED_GREEN    : 绿色 LED 正极（经限流电阻，阴极接 GND）
 *   - G14            -> PIN_LED_RED      : 红色 LED 正极（经限流电阻，阴极接 GND）
 *
 *   避坑说明：已严格避开 G0(Boot)、G3(Strapping)、PWB、RST 以及合宙板载 LED
 *   G10(A)/G11(B)；所有模拟传感器均锁定在 ADC1(G1/G2/G4)，开启 WiFi 无 ADC2 冲突。
 *
 * 【⚠️ 绿色水位检测模块重大接线纠偏（请对照模块背面丝印！）】
 *   实拍模块背面清晰丝印：
 *     - 「+」= 棕色线 -> 接 ESP32S3 的 3V3 (VCC)
 *     - 「-」= 黄色线 -> 接 ESP32S3 的 GND (负极！)
 *     - 「O」= 黑色线 -> 接 ESP32S3 的 G4  (信号输出 OUT！)
 *   严禁按习惯把黑线当 GND 接，否则信号短路或无响应！
 *
 * 【完整接线就绪配置 & 串口快速联调说明（对应 docs/wiring_diagram.html）】
 *   1. 当前已开启全部实装模块：ENABLE_BASIN_SENSOR=1、ENABLE_ULTRASONIC=1、
 *      ENABLE_LEDS=1、ENABLE_TURBIDITY=1（其余未装外设 ENABLE_TDS/RELAY2/PAUSE_SWITCH=0），
 *      且 ULTRASONIC_NO_ECHO_AS_FAULT=0（首次上电微调超声波角度时不会因无回波误锁死）。
 *      如退回最小单板自测，可把 ENABLE_ULTRASONIC/TURBIDITY 临时改回 0。
 *   2. 打开 115200 串口监视器（行尾选换行/NL 或回车+换行），依次发送：
 *      - help            查看全部调试指令
 *      - status          一次性查看状态机、继电器、水位电平、超声波距离、浊度与 TDS
 *      - pulse 2000      点动吸合 HW-803 #1 两秒后自动断开（自动态发起结束后自动回 IDLE）
 *      - pump on / off   手动开关 HW-803 #1（会停留在手动自测态，测完发 mode auto 恢复自动）
 *      - sim basin low   模拟水盆缺水 -> 2s 防抖后自动吸合抽水 -> 15s 不恢复则超时锁死
 *      - sim basin ok    模拟水位恢复 -> 1s 防抖 + 1.5s 补水余量后停泵并进入 30s 冷却
 *      - sim tank empty  模拟储水箱空 -> 立即停泵进入防干烧锁死态（红灯快闪）
 *      - sim water dirty 模拟水质超标 -> 红灯常亮提醒（sim water ok 恢复）
 *      - reset           清除故障锁死回待机（若由 sim basin low 触发超时，
 *                        请先发 sim basin ok 或 sim clear 再发 reset，避免 2s 后再次抽水）
 * ============================================================================
 */

#include <Arduino.h>
#include <string.h>
#include <stdlib.h>

// ============================================================================
//  一、顶部集中配置区（按实装硬件与实测数值修改此处宏即可）
// ============================================================================

// ---------- 1.1 外设模块启用开关 (1=启用, 0=禁用) ----------
#define ENABLE_BASIN_SENSOR 1  // 绿色水位检测模块 (G4，默认数字防浮空)
#define ENABLE_ULTRASONIC 1    // HC-SR04 超声波防干烧 (G8/G9，已接 Echo 分压后启用；ULTRASONIC_NO_ECHO_AS_FAULT=0 首次调试不误锁)
#define ENABLE_LEDS 1          // 红绿双 LED 状态指示 (G13 绿 / G14 红)
#define ENABLE_TURBIDITY 1     // 红色浊度模块 (G1，已接入 3.3V 与 ADC1_CH0 启用)
#define ENABLE_TDS 0           // 蓝色 TDS BOARD V1.0 (G2，焊好排针接上后改为 1)
#define ENABLE_RELAY2 0        // HW-803 #2 预留第 2 路继电器 (G7，接上后改为 1)
#define ENABLE_PAUSE_SWITCH 0  // KCD1 #2 船型开关作暂停维护开关 (接 G12 与 GND 后改为 1)
#define ENABLE_WIFI_WEB 0      // 可选局域网网页状态页 (内置 WiFi+WebServer，零第三方库)

// ---------- 1.2 CORE-ESP32S3-A10 真实丝印引脚锁定表（与接线文档 100% 一致） ----------
#define PIN_TURBIDITY 1      // G1  (ADC1_CH0) 红色浊度模块 OUT
#define PIN_TDS 2            // G2  (ADC1_CH1) 蓝色 TDS BOARD V1.0 AO
#define PIN_BASIN_SENSOR 4   // G4  (ADC1_CH3) 绿色水位模块 O（黑线！+棕3V3, -黄GND）
#define PIN_RELAY_PUMP 6     // G6  HW-803 #1 补水泵 IN（必接）
#define PIN_RELAY_AUX 7      // G7  HW-803 #2 预留第 2 路 IN
#define PIN_ULTRA_TRIG 8     // G8  HC-SR04 Trig
#define PIN_ULTRA_ECHO 9     // G9  HC-SR04 Echo（5V 供电时必经分压，纯 INPUT）
#define PIN_PAUSE_SWITCH 12  // G12 KCD1 #2 船型开关（接 G12 与 GND，LOW=暂停）
#define PIN_LED_GREEN 13     // G13 绿色 LED 正极（串限流电阻到 GND）
#define PIN_LED_RED 14       // G14 红色 LED 正极（串限流电阻到 GND）

// ---------- 1.3 双 HW-803 继电器与红绿 LED 极性 ----------
// 双 HW-803 跳线帽均插在 H 档（高电平触发）：HIGH=吸合，LOW=断开（插 L 档则改 0）
#define RELAY1_ACTIVE_HIGH 1
#define RELAY2_ACTIVE_HIGH 1

// 预留继电器 2 是否在水质异常时自动单次联动（需 ENABLE_RELAY2=1，受 MAX_RELAY2_DURATION_MS 限制）
#define RELAY2_AUTO_ON_BAD_WATER 0

// 红绿 LED 驱动极性：1=高电平点亮（正极接 GPIO、负极串电阻接 GND）；0=低电平点亮
#define LED_ACTIVE_HIGH 1

// ---------- 1.4 绿色水位检测模块（水盆）模式与极性 ----------
#define SENSOR_MODE_DIGITAL 0
#define SENSOR_MODE_ANALOG 1

#define BASIN_READ_MODE SENSOR_MODE_DIGITAL  // 默认数字模式（可一键改 SENSOR_MODE_ANALOG）
#define BASIN_DRY_DIGITAL_LEVEL HIGH         // 数字模式：缺水时的电平（实测反相：HIGH=缺水/空杯, LOW=有水/手按）
#define BASIN_SENSOR_NPN_OPEN_DRAIN 1        // 1=绿色模块为 NPN 开漏输出（有水拉 LOW、空杯悬空，须配 INPUT_PULLUP）；0=普通推挽输出

// 数字防浮空内部拉电阻开关：
//   1 = LOW 触发自动配 INPUT_PULLUP，HIGH 触发自动配 INPUT_PULLDOWN（未接模块绝不浮空误吸合）
//   0 = 纯浮空 INPUT（若在 G4 上外接了电阻分压电路，务必改为 0 防止并联拉偏分压！）
#define USE_INTERNAL_PULL 1

// 若切换 BASIN_READ_MODE 为模拟模式时使用的迟滞双阈值 (12位 ADC 0~4095)
#define BASIN_ANALOG_HIGHER_WET 1
#define BASIN_ADC_LOW_THRESHOLD 1200
#define BASIN_ADC_FULL_THRESHOLD 1600

// ---------- 1.5 HC-SR04 超声波（储水箱防干烧）参数 ----------
// 将 HC-SR04 朝下架在储水箱盖子上测“探头到水面距离”：
// 水越少 -> 距离越大；超过 TANK_EMPTY_DIST_CM 判空箱锁死，加水回落到 TANK_OK_DIST_CM 以下恢复
#define TANK_EMPTY_DIST_CM 18.0f             // 储水箱空箱警戒距离 (cm)，用串口 status 实测后微调
#define TANK_OK_DIST_CM 15.0f                // 储水箱恢复有水距离 (cm，须 < TANK_EMPTY_DIST_CM 留迟滞)
#define ULTRASONIC_MIN_VALID_CM 2.0f         // HC-SR04 最小有效量程 (cm)
#define ULTRASONIC_MAX_VALID_CM 200.0f       // 有效上限 (cm)
#define ULTRASONIC_TIMEOUT_US 15000UL        // pulseIn 超时 (15ms ≈ 255cm)，防无回波卡死主循环
#define ULTRASONIC_SAMPLE_INTERVAL_MS 250UL  // 超声波测距周期 (4Hz，避免水箱内声波残响串扰)
#define ULTRASONIC_MEDIAN_WINDOW 5           // 5 点滑动中值滤波，滤除水面反光尖峰
#define ULTRASONIC_NO_ECHO_WARN_COUNT 10     // 连续无回波告警阈值 (10 次 = 2.5s)
// 0 = 未接 HC-SR04 或临时遮挡无回波时仅串口提醒、不误锁死桌面自测
// 1 = 正式装机严格防干烧：连续无回波视同探头脱落/故障，立即停泵锁死！
#define ULTRASONIC_NO_ECHO_AS_FAULT 0

// ---------- 1.6 水质双监测参数（红色浊度模块 G1 + 蓝色 TDS BOARD V1.0 G2） ----------
// [红色浊度模块]
#define TURBIDITY_READ_MODE SENSOR_MODE_ANALOG  // 默认模拟 ADC，若仅用比较器数字输出改 SENSOR_MODE_DIGITAL
#define TURBIDITY_LOWER_MEANS_DIRTY 1           // 1=常见光电浊度(清水透光好ADC高，浑浊ADC低)；0=反相
#define TURBIDITY_DIRTY_ADC 1500                // 低于此值判浑浊报警（反相时为高于）
#define TURBIDITY_CLEAN_ADC 1800                // 高于此值判恢复清澈（含 300 迟滞防抖）
#define TURBIDITY_DIRTY_DIGITAL_LEVEL LOW       // 若切数字模式时的浑浊触发电平
#define TURBIDITY_DIVIDER_RATIO 1.0f            // 3.3V 直连填 1.0f；若 5V 供电经分压(如 10k+20k 乘 1.5f)仅作电压还原显示

// [蓝色 TDS BOARD V1.0] (LMV324A 接 3V3 供电，AO 输出 0~2.3V，免分压直连 G2)
#define TDS_TEMP_C 25.0f             // 水温补偿值 (℃)，常规室内饮用水默认 25℃
#define TDS_CALIBRATION_FACTOR 1.0f  // 校准系数（用标准 TDS 笔实测后按 实测/读数 微调）
#define TDS_WARN_HIGH_PPM 500.0f     // 高于 500 ppm 触发水质异常红灯报警
#define TDS_RECOVER_LOW_PPM 420.0f   // 低于 420 ppm 恢复水质正常（含 80 ppm 迟滞）

// ADC 去极值均值滤波采样次数（须 >= 3，默认 8 次：舍弃 1 个最高与 1 个最低后求平均）
#define ADC_SAMPLE_COUNT 8

// 水质异常时是否同时禁止自动补水：
//   0 = 仅红灯常亮提醒 + 串口告警（+可选联动继电器2），不盲目断绝宠物饮水
//   1 = 水质超标时同步暂停自动补水，需换水改善后恢复
#define BLOCK_PUMP_ON_BAD_WATER 0

// ---------- 1.7 安全保护与状态机时间参数（单位：ms，全采用无符号差值防溢出） ----------
#define BOOT_SAFE_DELAY_MS 1000UL       // 上电继电器保持断开 + 红绿灯同亮自检时长
#define SENSOR_SAMPLE_INTERVAL_MS 50UL  // 常规传感器采样周期 (20Hz)

#define BASIN_LOW_DEBOUNCE_MS 2000UL   // 水盆缺水持续确认防抖时长
#define BASIN_FULL_DEBOUNCE_MS 1000UL  // 水盆水位恢复持续确认防抖时长
#define POST_FILL_EXTRA_MS 1500UL      // 单水位探头补水余量（淹过探头后再补 1.5s 抬高液位，设 0 关闭）

#define MAX_PUMP_DURATION_MS 15000UL  // 【核心安全】补水泵单次最长抽水超时（超时锁死防漫水！）
#define COOLDOWN_DURATION_MS 30000UL  // 补水完成后冷却间隔（防继电器高频启停）

#define TANK_IDLE_DEBOUNCE_MS 1500UL     // 待机/冷却态水箱缺水防抖（< BASIN_LOW 确保优先拦泵）
#define TANK_PUMP_DEBOUNCE_MS 1000UL     // 抽水期间水箱防干烧快速断泵防抖
#define TANK_RECOVER_DEBOUNCE_MS 5000UL  // 储水箱重新加水后持续确认时长
#define AUTO_RECOVER_TANK_FAULT 1        // 1=水箱加水持续 5s 自动解锁；0=须串口 reset 或拨动暂停开关解锁

#define WATER_QUALITY_DEBOUNCE_MS 3000UL  // 浊度/TDS 水质异常与恢复防抖时长
#define MAX_RELAY2_DURATION_MS 10000UL    // 预留继电器 2 单次最长吸合安全上限
#define SWITCH_DEBOUNCE_MS 50UL           // KCD1 #2 船型开关消抖时长

// ---------- 1.8 串口与可选 WiFi 参数 ----------
#define SERIAL_BAUD_RATE 115200
#define TELEMETRY_INTERVAL_MS 2000UL  // 周期遥测打印间隔（默认关闭，串口发 log on 开启）

#define WIFI_SSID "YourWiFiName"
#define WIFI_PASSWORD "YourWiFiPassword"

// ============================================================================
//  二、派生电平宏与编译期整数参数检查
// ============================================================================

#if RELAY1_ACTIVE_HIGH
#define RELAY1_ON_LEVEL HIGH
#define RELAY1_OFF_LEVEL LOW
#else
#define RELAY1_ON_LEVEL LOW
#define RELAY1_OFF_LEVEL HIGH
#endif

#if RELAY2_ACTIVE_HIGH
#define RELAY2_ON_LEVEL HIGH
#define RELAY2_OFF_LEVEL LOW
#else
#define RELAY2_ON_LEVEL LOW
#define RELAY2_OFF_LEVEL HIGH
#endif

#if LED_ACTIVE_HIGH
#define LED_ON_LEVEL HIGH
#define LED_OFF_LEVEL LOW
#else
#define LED_ON_LEVEL LOW
#define LED_OFF_LEVEL HIGH
#endif

#if (BASIN_READ_MODE != SENSOR_MODE_DIGITAL) && (BASIN_READ_MODE != SENSOR_MODE_ANALOG)
#error "BASIN_READ_MODE 必须设为 SENSOR_MODE_DIGITAL 或 SENSOR_MODE_ANALOG"
#endif

#if (TURBIDITY_READ_MODE != SENSOR_MODE_DIGITAL) && (TURBIDITY_READ_MODE != SENSOR_MODE_ANALOG)
#error "TURBIDITY_READ_MODE 必须设为 SENSOR_MODE_DIGITAL 或 SENSOR_MODE_ANALOG"
#endif

#if ADC_SAMPLE_COUNT < 3
#error "ADC_SAMPLE_COUNT 必须 >= 3（用于去极值平均滤波）"
#endif

#if (ULTRASONIC_MEDIAN_WINDOW < 1) || (ULTRASONIC_MEDIAN_WINDOW > 9)
#error "ULTRASONIC_MEDIAN_WINDOW 建议在 1~9 之间"
#endif

#if BASIN_READ_MODE == SENSOR_MODE_ANALOG
#if BASIN_ANALOG_HIGHER_WET
#if (BASIN_ADC_LOW_THRESHOLD >= BASIN_ADC_FULL_THRESHOLD)
#error "BASIN_ANALOG_HIGHER_WET=1 时要求 BASIN_ADC_LOW_THRESHOLD < BASIN_ADC_FULL_THRESHOLD"
#endif
#else
#if (BASIN_ADC_LOW_THRESHOLD <= BASIN_ADC_FULL_THRESHOLD)
#error "BASIN_ANALOG_HIGHER_WET=0 时要求 BASIN_ADC_LOW_THRESHOLD > BASIN_ADC_FULL_THRESHOLD"
#endif
#endif
#endif

#if ENABLE_TURBIDITY && (TURBIDITY_READ_MODE == SENSOR_MODE_ANALOG)
#if TURBIDITY_LOWER_MEANS_DIRTY
#if (TURBIDITY_DIRTY_ADC >= TURBIDITY_CLEAN_ADC)
#error "TURBIDITY_LOWER_MEANS_DIRTY=1 时要求 TURBIDITY_DIRTY_ADC < TURBIDITY_CLEAN_ADC"
#endif
#else
#if (TURBIDITY_DIRTY_ADC <= TURBIDITY_CLEAN_ADC)
#error "TURBIDITY_LOWER_MEANS_DIRTY=0 时要求 TURBIDITY_DIRTY_ADC > TURBIDITY_CLEAN_ADC"
#endif
#endif
#endif

// ============================================================================
//  三、可选 WiFi 状态页头文件与实例（内置库，零第三方依赖）
// ============================================================================

#if ENABLE_WIFI_WEB
#include <WiFi.h>
#include <WebServer.h>
WebServer g_webServer(80);
bool g_wifiConnectedNotified = false;
#endif

// ============================================================================
//  四、数据结构、枚举与全局运行态（全部位于函数前，兼容 Arduino 预处理器）
// ============================================================================

enum SystemState : uint8_t {
  STATE_BOOT_SAFE = 0,     // 上电保护态（双继电器强制断开，红绿灯同亮 1s 自检）
  STATE_IDLE,              // 自动待机监控
  STATE_PUMPING,           // 正在自动补水
  STATE_COOLDOWN,          // 补水后冷却期
  STATE_FAULT_TANK_EMPTY,  // 储水箱空箱防干烧锁死（红灯快闪）
  STATE_FAULT_TIMEOUT,     // 单次抽水超时防溢出锁死（红灯快闪，严禁自动恢复）
  STATE_MANUAL_TEST,       // 串口手动自测模式（红绿交替慢闪）
  STATE_PAUSED             // KCD1 #2 船型开关硬件暂停态（红绿交替慢闪）
};

enum PumpReason : uint8_t {
  PUMP_REASON_NONE = 0,
  PUMP_REASON_AUTO,
  PUMP_REASON_MANUAL_SERIAL
};

enum SimLevelOverride : int8_t {
  SIM_REAL = -1,     // 使用真实传感器读数
  SIM_FORCE_OK = 0,  // 软件模拟：正常 / 有水
  SIM_FORCE_DRY = 1  // 软件模拟：缺水 / 空箱
};

enum SimWaterOverride : int8_t {
  SIM_WATER_REAL = -1,  // 使用真实浊度/TDS 传感器读数
  SIM_WATER_OK = 0,     // 软件模拟：水质清澈正常
  SIM_WATER_DIRTY = 1   // 软件模拟：水质浑浊/TDS 超标
};

struct DebounceState {
  bool rawState;        // 最新一次原始采样（true=触发/异常）
  bool stableState;     // 防抖确认后的稳定状态
  bool candidateState;  // 当前正在计时的候选状态
  uint32_t changeMs;    // 候选状态开始时间戳
};

// 状态机核心
SystemState g_state = STATE_BOOT_SAFE;
uint32_t g_stateEnterMs = 0;

// 继电器 1（12V 补水泵，HW-803 #1，G6）
bool g_pumpOn = false;
PumpReason g_pumpReason = PUMP_REASON_NONE;
uint32_t g_pumpStartMs = 0;
uint32_t g_totalPumpRuns = 0;
uint32_t g_totalPumpMs = 0;

// 补水余量与串口点动（含 pulse 自动回 IDLE 记忆）
bool g_postFillActive = false;
uint32_t g_postFillStartMs = 0;
bool g_manualPulseActive = false;
bool g_pulseReturnToAuto = false;  // 非手动模式发起 pulse 时置 true，结束后自动回 IDLE
uint32_t g_manualPulseStartMs = 0;
uint32_t g_manualPulseDurationMs = 0;

// 继电器 2（预留换水/联动，HW-803 #2，G7）
bool g_auxOn = false;
uint32_t g_auxStartMs = 0;
bool g_auxPulseActive = false;
uint32_t g_auxPulseStartMs = 0;
uint32_t g_auxPulseDurationMs = 0;
bool g_relay2AutoTriggered = false;  // 本轮水质异常是否已联动过一次

// 水盆（绿色水位模块 G4）与储水箱（HC-SR04 G8/G9）防抖状态
DebounceState g_basinDb = { false, false, false, 0 };
DebounceState g_tankDb = { false, false, false, 0 };
uint16_t g_basinAdcLast = 0;
bool g_basinAnalogDry = false;

// HC-SR04 超声波测距缓存与 5 点滑动中值滤波
float g_ultraWindow[ULTRASONIC_MEDIAN_WINDOW];
uint8_t g_ultraWindowCount = 0;
uint8_t g_ultraWindowIdx = 0;
float g_ultraDistCm = -1.0f;  // 滤波后距离，<0 表示尚无有效读数
bool g_ultraHasValid = false;
bool g_ultraTankDry = false;
uint8_t g_ultraNoEchoStreak = 0;
uint32_t g_lastUltraMs = 0;

// 水质双监测（红色浊度 G1 + 蓝色 TDS G2）
DebounceState g_waterQualityDb = { false, false, false, 0 };
bool g_lastWaterQualityNotified = false;
uint16_t g_turbidityAdcLast = 0;
uint32_t g_turbidityMvLast = 0;
bool g_turbidityRawDirty = false;
uint32_t g_tdsMvLast = 0;
float g_tdsPpmLast = 0.0f;
bool g_tdsRawDirty = false;
bool g_badWaterBlockLogged = false;

// 串口仿真覆盖（方便桌测全部场景）
SimLevelOverride g_simBasin = SIM_REAL;
SimLevelOverride g_simTank = SIM_REAL;
SimWaterOverride g_simWater = SIM_WATER_REAL;
uint32_t g_lastSensorMs = 0;

// 红绿 LED 状态与串口自检定时
bool g_ledGreenOn = false;
bool g_ledRedOn = false;
bool g_ledTestActive = false;
uint32_t g_ledTestStartMs = 0;

// KCD1 #2 船型开关防抖跟踪
#if ENABLE_PAUSE_SWITCH
bool g_pauseSwLastRaw = false;
bool g_pauseSwStable = false;
uint32_t g_pauseSwDebounceMs = 0;
#endif

// 串口命令接收缓冲区（固定数组，无堆碎片）
static const size_t SERIAL_BUF_SIZE = 64;
char g_serialBuf[SERIAL_BUF_SIZE];
size_t g_serialBufLen = 0;
bool g_telemetryLogEnabled = false;
uint32_t g_lastTelemetryMs = 0;

// ============================================================================
//  五、显式函数原型声明
// ============================================================================

const char* stateToString(SystemState st);
const char* stateToShortCode(SystemState st);
const char* simLevelToString(SimLevelOverride sim);
const char* simWaterToString(SimWaterOverride sim);

void setPumpRelay(bool on, PumpReason reason, uint32_t now);
void setAuxRelay(bool on, uint32_t now);
void setLedOutputs(bool greenOn, bool redOn);
void resetDebouncers(uint32_t now);
void enterState(SystemState nextState, uint32_t now, const char* reasonMsg);
void resetSystem(const char* sourceMsg, uint32_t now);

void initSensors();
uint16_t readAdcFiltered(uint8_t pin);
uint32_t readAdcMilliVoltsFiltered(uint8_t pin);
bool readBasinRawDry();
void sampleUltrasonic(uint32_t now);
bool readTankRawDry();
bool readWaterQualityRawBad();
void updateDebounce(DebounceState& db, bool newRaw, uint32_t toTrueMs, uint32_t toFalseMs, uint32_t now);
void sampleSensors(uint32_t now);

void updatePauseSwitch(uint32_t now);
void updateStateMachine(uint32_t now);
void updateAuxRelaySafety(uint32_t now);
void updateLeds(uint32_t now);

void printHelp();
void printStatus(uint32_t now);
void processSerialLine(char* line, uint32_t now);
void pollSerial(uint32_t now);

void initWifiWeb();
void updateWifiWeb(uint32_t now);

// ============================================================================
//  六、文本映射与双继电器核心安全控制
// ============================================================================

const char* stateToString(SystemState st) {
  switch (st) {
    case STATE_BOOT_SAFE: return "BOOT_SAFE(上电安全自检)";
    case STATE_IDLE: return "IDLE(自动待机监控)";
    case STATE_PUMPING: return "PUMPING(正在自动补水)";
    case STATE_COOLDOWN: return "COOLDOWN(补水冷却中)";
    case STATE_FAULT_TANK_EMPTY: return "FAULT_TANK_EMPTY(水箱空箱防干烧锁死)";
    case STATE_FAULT_TIMEOUT: return "FAULT_TIMEOUT(抽水超时防溢出锁死)";
    case STATE_MANUAL_TEST: return "MANUAL_TEST(串口手动自测)";
    case STATE_PAUSED: return "PAUSED(KCD1开关暂停维护)";
    default: return "UNKNOWN";
  }
}

const char* stateToShortCode(SystemState st) {
  switch (st) {
    case STATE_BOOT_SAFE: return "BOOT";
    case STATE_IDLE: return "IDLE";
    case STATE_PUMPING: return "PUMPING";
    case STATE_COOLDOWN: return "COOLDOWN";
    case STATE_FAULT_TANK_EMPTY: return "TANK_DRY";
    case STATE_FAULT_TIMEOUT: return "TIMEOUT!";
    case STATE_MANUAL_TEST: return "TEST";
    case STATE_PAUSED: return "PAUSED";
    default: return "UNKNOWN";
  }
}

const char* simLevelToString(SimLevelOverride sim) {
  switch (sim) {
    case SIM_REAL: return "真实传感器";
    case SIM_FORCE_OK: return "软件模拟:有水";
    case SIM_FORCE_DRY: return "软件模拟:缺水";
    default: return "?";
  }
}

const char* simWaterToString(SimWaterOverride sim) {
  switch (sim) {
    case SIM_WATER_REAL: return "真实传感器";
    case SIM_WATER_OK: return "软件模拟:正常";
    case SIM_WATER_DIRTY: return "软件模拟:超标";
    default: return "?";
  }
}

// 统一补水泵继电器控制入口（HW-803 #1, G6）
void setPumpRelay(bool on, PumpReason reason, uint32_t now) {
  digitalWrite(PIN_RELAY_PUMP, on ? RELAY1_ON_LEVEL : RELAY1_OFF_LEVEL);

  if (on && !g_pumpOn) {
    g_pumpOn = true;
    g_pumpReason = reason;
    g_pumpStartMs = now;
    g_totalPumpRuns++;
    Serial.print(F("[继电器#1 补水泵] >>> 吸合抽水 (ON, G"));
    Serial.print(PIN_RELAY_PUMP);
    Serial.print(RELAY1_ON_LEVEL == HIGH ? F("=HIGH") : F("=LOW"));
    Serial.println(F(")"));
  } else if (!on && g_pumpOn) {
    uint32_t runMs = (uint32_t)(now - g_pumpStartMs);
    g_totalPumpMs += runMs;
    g_pumpOn = false;
    g_pumpReason = PUMP_REASON_NONE;
    Serial.print(F("[继电器#1 补水泵] <<< 断开停泵 (OFF, 本次运行 "));
    Serial.print(runMs);
    Serial.println(F(" ms)"));
  }
}

// 统一预留继电器 2 控制入口（HW-803 #2, G7）
void setAuxRelay(bool on, uint32_t now) {
#if !ENABLE_RELAY2
  // 宏禁用时无论调用什么，硬件脚永远锁死为断开电平
  (void)on;
  (void)now;
  digitalWrite(PIN_RELAY_AUX, RELAY2_OFF_LEVEL);
  g_auxOn = false;
  g_auxPulseActive = false;
  return;
#else
  digitalWrite(PIN_RELAY_AUX, on ? RELAY2_ON_LEVEL : RELAY2_OFF_LEVEL);

  if (on && !g_auxOn) {
    g_auxOn = true;
    g_auxStartMs = now;
    Serial.print(F("[继电器#2 预留路] >>> 吸合 (ON, G"));
    Serial.print(PIN_RELAY_AUX);
    Serial.print(RELAY2_ON_LEVEL == HIGH ? F("=HIGH") : F("=LOW"));
    Serial.println(F(")"));
  } else if (!on && g_auxOn) {
    uint32_t runMs = (uint32_t)(now - g_auxStartMs);
    g_auxOn = false;
    g_auxPulseActive = false;
    Serial.print(F("[继电器#2 预留路] <<< 断开 (OFF, 本次运行 "));
    Serial.print(runMs);
    Serial.println(F(" ms)"));
  }
#endif
}

void setLedOutputs(bool greenOn, bool redOn) {
  g_ledGreenOn = greenOn;
  g_ledRedOn = redOn;
#if ENABLE_LEDS
  digitalWrite(PIN_LED_GREEN, greenOn ? LED_ON_LEVEL : LED_OFF_LEVEL);
  digitalWrite(PIN_LED_RED, redOn ? LED_ON_LEVEL : LED_OFF_LEVEL);
#endif
}

void resetDebouncers(uint32_t now) {
  g_basinDb.stableState = false;
  g_basinDb.candidateState = false;
  g_basinDb.changeMs = now;

  g_tankDb.stableState = false;
  g_tankDb.candidateState = false;
  g_tankDb.changeMs = now;
}

// 统一状态切换入口：切入任何非抽水态前强制先断泵，杜绝遗留吸合
void enterState(SystemState nextState, uint32_t now, const char* reasonMsg) {
  if (nextState != STATE_PUMPING) {
    setPumpRelay(false, PUMP_REASON_NONE, now);
    g_postFillActive = false;
    g_manualPulseActive = false;
    g_pulseReturnToAuto = false;
  }

  // 进入故障锁死或硬件暂停态时，顺带安全切断预留继电器 2
  if (nextState == STATE_FAULT_TANK_EMPTY || nextState == STATE_FAULT_TIMEOUT || nextState == STATE_PAUSED) {
    setAuxRelay(false, now);
  }

  SystemState prev = g_state;
  g_state = nextState;
  g_stateEnterMs = now;
  g_badWaterBlockLogged = false;

  Serial.print(F("[状态切换] "));
  Serial.print(stateToShortCode(prev));
  Serial.print(F(" -> "));
  Serial.print(stateToString(nextState));
  if (reasonMsg != nullptr && reasonMsg[0] != '\0') {
    Serial.print(F(" | 原因: "));
    Serial.print(reasonMsg);
  }
  Serial.println();
}

void resetSystem(const char* sourceMsg, uint32_t now) {
  g_manualPulseActive = false;
  g_pulseReturnToAuto = false;
  g_postFillActive = false;
  g_basinAnalogDry = false;
  g_ultraTankDry = false;
  g_ultraNoEchoStreak = 0;
  g_relay2AutoTriggered = false;
  setPumpRelay(false, PUMP_REASON_NONE, now);
  setAuxRelay(false, now);
  resetDebouncers(now);

#if ENABLE_PAUSE_SWITCH
  // 若 KCD1 #2 船型开关当前仍拨在暂停档，复位后保持在 PAUSED 安全态
  if (g_pauseSwStable) {
    enterState(STATE_PAUSED, now, "系统已复位，但 KCD1#2 仍处于暂停档");
    return;
  }
#endif

  enterState(STATE_IDLE, now, sourceMsg);

  if (g_simBasin != SIM_REAL || g_simTank != SIM_REAL || g_simWater != SIM_WATER_REAL) {
    Serial.println(F("[提示] 当前仍有软件模拟覆盖生效，如需恢复真实传感器请发送: sim clear"));
  }
}

// ============================================================================
//  七、传感器初始化、滤波采样与防抖逻辑
// ============================================================================

void initSensors() {
  // 配置 12 位 ADC 分辨率（0~4095），ADC_11db 约对应 0~3.3V 量程
  analogReadResolution(12);

  // 1) 绿色水位检测模块 (G4，+棕 3V3 / -黄 GND / O黑 G4)
#if ENABLE_BASIN_SENSOR
#if BASIN_READ_MODE == SENSOR_MODE_DIGITAL
#if BASIN_SENSOR_NPN_OPEN_DRAIN
  pinMode(PIN_BASIN_SENSOR, INPUT_PULLUP);
#elif USE_INTERNAL_PULL
  pinMode(PIN_BASIN_SENSOR, (BASIN_DRY_DIGITAL_LEVEL == LOW) ? INPUT_PULLUP : INPUT_PULLDOWN);
#else
  pinMode(PIN_BASIN_SENSOR, INPUT);
#endif
#else
  analogSetPinAttenuation(PIN_BASIN_SENSOR, ADC_11db);
#endif
#endif

  // 2) HC-SR04 超声波 (G8=Trig, G9=Echo)
  // ⚠️ Echo 严禁开启内部上下拉，否则会与 5V->3.3V 外部分压电阻并联拉偏电压！
#if ENABLE_ULTRASONIC
  digitalWrite(PIN_ULTRA_TRIG, LOW);
  pinMode(PIN_ULTRA_TRIG, OUTPUT);
  digitalWrite(PIN_ULTRA_TRIG, LOW);
  pinMode(PIN_ULTRA_ECHO, INPUT);
#endif

  // 3) 红色浊度模块 (G1, ADC1_CH0)
#if ENABLE_TURBIDITY
#if TURBIDITY_READ_MODE == SENSOR_MODE_DIGITAL
#if USE_INTERNAL_PULL
  pinMode(PIN_TURBIDITY, (TURBIDITY_DIRTY_DIGITAL_LEVEL == LOW) ? INPUT_PULLUP : INPUT_PULLDOWN);
#else
  pinMode(PIN_TURBIDITY, INPUT);
#endif
#else
  analogSetPinAttenuation(PIN_TURBIDITY, ADC_11db);
#endif
#endif

  // 4) 蓝色 TDS BOARD V1.0 (G2, ADC1_CH1, LMV324A 接 3V3)
#if ENABLE_TDS
  analogSetPinAttenuation(PIN_TDS, ADC_11db);
#endif

  // 5) KCD1 #2 船型开关（可选暂停维护开关，G12 与 GND）
#if ENABLE_PAUSE_SWITCH
  pinMode(PIN_PAUSE_SWITCH, INPUT_PULLUP);
  bool paused = (digitalRead(PIN_PAUSE_SWITCH) == LOW);
  g_pauseSwLastRaw = paused;
  g_pauseSwStable = paused;
  g_pauseSwDebounceMs = millis();
#endif
}

// 8 点去极值均值滤波（原始 ADC 码值 0~4095）
uint16_t readAdcFiltered(uint8_t pin) {
  uint32_t sum = 0;
  uint16_t minVal = 4095;
  uint16_t maxVal = 0;

  for (uint8_t i = 0; i < ADC_SAMPLE_COUNT; i++) {
    uint16_t v = (uint16_t)analogRead(pin);
    sum += v;
    if (v < minVal) minVal = v;
    if (v > maxVal) maxVal = v;
  }
  return (uint16_t)((sum - minVal - maxVal) / (ADC_SAMPLE_COUNT - 2));
}

// 8 点去极值均值滤波（利用 ESP32-S3 出厂 eFuse 校准直接读取精准毫伏值 mV）
uint32_t readAdcMilliVoltsFiltered(uint8_t pin) {
  uint32_t sum = 0;
  uint32_t minVal = 0xFFFFFFFFUL;
  uint32_t maxVal = 0;

  for (uint8_t i = 0; i < ADC_SAMPLE_COUNT; i++) {
    uint32_t mv = (uint32_t)analogReadMilliVolts(pin);
    sum += mv;
    if (mv < minVal) minVal = mv;
    if (mv > maxVal) maxVal = mv;
  }
  return (sum - minVal - maxVal) / (ADC_SAMPLE_COUNT - 2);
}

// 读取水盆绿色水位模块原始缺水状态（true=缺水, false=水位正常）
bool readBasinRawDry() {
  if (g_simBasin != SIM_REAL) {
    return (g_simBasin == SIM_FORCE_DRY);
  }

#if !ENABLE_BASIN_SENSOR
  return false;
#elif BASIN_READ_MODE == SENSOR_MODE_DIGITAL
  return (digitalRead(PIN_BASIN_SENSOR) == BASIN_DRY_DIGITAL_LEVEL);
#else
  g_basinAdcLast = readAdcFiltered(PIN_BASIN_SENSOR);
#if BASIN_ANALOG_HIGHER_WET
  if (!g_basinAnalogDry && g_basinAdcLast < BASIN_ADC_LOW_THRESHOLD) {
    g_basinAnalogDry = true;
  } else if (g_basinAnalogDry && g_basinAdcLast > BASIN_ADC_FULL_THRESHOLD) {
    g_basinAnalogDry = false;
  }
#else
  if (!g_basinAnalogDry && g_basinAdcLast > BASIN_ADC_LOW_THRESHOLD) {
    g_basinAnalogDry = true;
  } else if (g_basinAnalogDry && g_basinAdcLast < BASIN_ADC_FULL_THRESHOLD) {
    g_basinAnalogDry = false;
  }
#endif
  return g_basinAnalogDry;
#endif
}

// 周期触发 HC-SR04 超声波测距 + 5 点滑动中值滤波
void sampleUltrasonic(uint32_t now) {
#if !ENABLE_ULTRASONIC
  (void)now;
  return;
#else
  if ((uint32_t)(now - g_lastUltraMs) < ULTRASONIC_SAMPLE_INTERVAL_MS) {
    return;
  }
  g_lastUltraMs = now;

  // 发送 10us 高电平触发脉冲
  digitalWrite(PIN_ULTRA_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_ULTRA_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_ULTRA_TRIG, LOW);

  uint32_t durUs = pulseIn(PIN_ULTRA_ECHO, HIGH, ULTRASONIC_TIMEOUT_US);
  float rawCm = (durUs > 0UL) ? ((durUs * 0.0343f) * 0.5f) : -1.0f;

  if (rawCm >= ULTRASONIC_MIN_VALID_CM && rawCm <= ULTRASONIC_MAX_VALID_CM) {
    g_ultraNoEchoStreak = 0;
    g_ultraWindow[g_ultraWindowIdx] = rawCm;
    g_ultraWindowIdx = (uint8_t)((g_ultraWindowIdx + 1) % ULTRASONIC_MEDIAN_WINDOW);
    if (g_ultraWindowCount < ULTRASONIC_MEDIAN_WINDOW) {
      g_ultraWindowCount++;
    }

    // 复制并小规模插入排序取中值，彻底滤除水面反光单次尖峰
    float sorted[ULTRASONIC_MEDIAN_WINDOW];
    for (uint8_t i = 0; i < g_ultraWindowCount; i++) {
      sorted[i] = g_ultraWindow[i];
    }
    for (uint8_t i = 1; i < g_ultraWindowCount; i++) {
      float key = sorted[i];
      int8_t j = (int8_t)i - 1;
      while (j >= 0 && sorted[j] > key) {
        sorted[j + 1] = sorted[j];
        j--;
      }
      sorted[j + 1] = key;
    }

    g_ultraDistCm = sorted[g_ultraWindowCount / 2];
    g_ultraHasValid = true;

    // 迟滞双阈值判断储水箱是否空箱
    if (!g_ultraTankDry && g_ultraDistCm > TANK_EMPTY_DIST_CM) {
      g_ultraTankDry = true;
    } else if (g_ultraTankDry && g_ultraDistCm < TANK_OK_DIST_CM) {
      g_ultraTankDry = false;
    }
  } else {
    if (g_ultraNoEchoStreak < 255) {
      g_ultraNoEchoStreak++;
    }
    if (g_ultraNoEchoStreak == ULTRASONIC_NO_ECHO_WARN_COUNT) {
      Serial.println(F("[超声波] 连续 10 次未检测到有效回波（若暂未接 HC-SR04 可忽略，或将 ENABLE_ULTRASONIC 改为 0）"));
    }
  }
#endif
}

// 读取储水箱原始缺水状态（true=空箱需防干烧, false=水箱有水）
bool readTankRawDry() {
  if (g_simTank != SIM_REAL) {
    return (g_simTank == SIM_FORCE_DRY);
  }

#if !ENABLE_ULTRASONIC
  return false;
#else
#if ULTRASONIC_NO_ECHO_AS_FAULT
  if (g_ultraNoEchoStreak >= ULTRASONIC_NO_ECHO_WARN_COUNT) {
    return true;  // 严格模式：超声波断线/无回波时按缺水保护停泵
  }
#endif
  if (!g_ultraHasValid) {
    return false;  // 尚未接上 HC-SR04 或首帧前，不误锁桌面自测
  }
  return g_ultraTankDry;
#endif
}

// 读取浊度 + TDS 水质综合原始异常状态（true=水质超标, false=正常）
bool readWaterQualityRawBad() {
  // 即便处于软件模拟覆盖，若硬件传感器已启用仍刷新最新数值供 status 查看
#if ENABLE_TURBIDITY
#if TURBIDITY_READ_MODE == SENSOR_MODE_DIGITAL
  g_turbidityRawDirty = (digitalRead(PIN_TURBIDITY) == TURBIDITY_DIRTY_DIGITAL_LEVEL);
#else
  g_turbidityAdcLast = readAdcFiltered(PIN_TURBIDITY);
  g_turbidityMvLast = readAdcMilliVoltsFiltered(PIN_TURBIDITY);
#if TURBIDITY_LOWER_MEANS_DIRTY
  if (!g_turbidityRawDirty && g_turbidityAdcLast < TURBIDITY_DIRTY_ADC) {
    g_turbidityRawDirty = true;
  } else if (g_turbidityRawDirty && g_turbidityAdcLast > TURBIDITY_CLEAN_ADC) {
    g_turbidityRawDirty = false;
  }
#else
  if (!g_turbidityRawDirty && g_turbidityAdcLast > TURBIDITY_DIRTY_ADC) {
    g_turbidityRawDirty = true;
  } else if (g_turbidityRawDirty && g_turbidityAdcLast < TURBIDITY_CLEAN_ADC) {
    g_turbidityRawDirty = false;
  }
#endif
#endif
#else
  g_turbidityRawDirty = false;
#endif

#if ENABLE_TDS
  g_tdsMvLast = readAdcMilliVoltsFiltered(PIN_TDS);
  float voltage = (float)g_tdsMvLast / 1000.0f;
  float compCoeff = 1.0f + 0.02f * (TDS_TEMP_C - 25.0f);
  float compV = (compCoeff > 0.1f) ? (voltage / compCoeff) : voltage;
  float ppm = (133.42f * compV * compV * compV
               - 255.86f * compV * compV
               + 857.39f * compV)
              * 0.5f * TDS_CALIBRATION_FACTOR;
  if (ppm < 0.0f) ppm = 0.0f;
  g_tdsPpmLast = ppm;

  if (!g_tdsRawDirty && g_tdsPpmLast > TDS_WARN_HIGH_PPM) {
    g_tdsRawDirty = true;
  } else if (g_tdsRawDirty && g_tdsPpmLast < TDS_RECOVER_LOW_PPM) {
    g_tdsRawDirty = false;
  }
#else
  g_tdsRawDirty = false;
#endif

  if (g_simWater != SIM_WATER_REAL) {
    return (g_simWater == SIM_WATER_DIRTY);
  }
  return (g_turbidityRawDirty || g_tdsRawDirty);
}

// 通用非阻塞时间防抖器（严格使用 uint32_t 差值，完全免疫 49.7 天 millis() 溢出）
void updateDebounce(DebounceState& db, bool newRaw, uint32_t toTrueMs, uint32_t toFalseMs, uint32_t now) {
  db.rawState = newRaw;

  if (newRaw == db.stableState) {
    db.candidateState = db.stableState;
    db.changeMs = now;
    return;
  }

  if (newRaw != db.candidateState) {
    db.candidateState = newRaw;
    db.changeMs = now;
    return;
  }

  uint32_t requiredMs = newRaw ? toTrueMs : toFalseMs;
  if ((uint32_t)(now - db.changeMs) >= requiredMs) {
    db.stableState = newRaw;
  }
}

void sampleSensors(uint32_t now) {
  // 超声波按独立 250ms 周期采样
  sampleUltrasonic(now);

  if ((uint32_t)(now - g_lastSensorMs) < SENSOR_SAMPLE_INTERVAL_MS) {
    return;
  }
  g_lastSensorMs = now;

  bool basinRaw = readBasinRawDry();
  bool tankRaw = readTankRawDry();
  bool waterBad = readWaterQualityRawBad();

  updateDebounce(g_basinDb, basinRaw, BASIN_LOW_DEBOUNCE_MS, BASIN_FULL_DEBOUNCE_MS, now);

  uint32_t tankDryDebounce = g_pumpOn ? TANK_PUMP_DEBOUNCE_MS : TANK_IDLE_DEBOUNCE_MS;
  updateDebounce(g_tankDb, tankRaw, tankDryDebounce, TANK_RECOVER_DEBOUNCE_MS, now);

  updateDebounce(g_waterQualityDb, waterBad, WATER_QUALITY_DEBOUNCE_MS, WATER_QUALITY_DEBOUNCE_MS, now);

  // 水质稳定态变化事件日志与可选继电器 2 单次联动
  if (g_waterQualityDb.stableState != g_lastWaterQualityNotified) {
    g_lastWaterQualityNotified = g_waterQualityDb.stableState;
    if (g_waterQualityDb.stableState) {
      Serial.println(F("[水质警报] 检测到水质异常（浊度或 TDS 超标），红灯常亮提醒换水！"));
#if ENABLE_RELAY2 && RELAY2_AUTO_ON_BAD_WATER
      if (!g_relay2AutoTriggered && (g_state == STATE_IDLE || g_state == STATE_PUMPING || g_state == STATE_COOLDOWN)) {
        g_relay2AutoTriggered = true;
        Serial.println(F("[联动] 触发预留继电器#2（水质异常自动联动）"));
        setAuxRelay(true, now);
      }
#endif
    } else {
      Serial.println(F("[水质恢复] 水质已恢复正常范围"));
      g_relay2AutoTriggered = false;
      g_badWaterBlockLogged = false;
    }
  }
}

// ============================================================================
//  八、KCD1 #2 船型开关、主控状态机、预留继电器安全与红绿 LED 驱动
// ============================================================================

void updatePauseSwitch(uint32_t now) {
#if !ENABLE_PAUSE_SWITCH
  (void)now;
  return;
#else
  bool rawPaused = (digitalRead(PIN_PAUSE_SWITCH) == LOW);
  if (rawPaused != g_pauseSwLastRaw) {
    g_pauseSwLastRaw = rawPaused;
    g_pauseSwDebounceMs = now;
  }

  if ((uint32_t)(now - g_pauseSwDebounceMs) >= SWITCH_DEBOUNCE_MS) {
    if (rawPaused != g_pauseSwStable) {
      g_pauseSwStable = rawPaused;
      if (g_pauseSwStable) {
        enterState(STATE_PAUSED, now, "KCD1#2 船型开关闭合，安全停泵进入暂停维护态");
      } else if (g_state == STATE_PAUSED) {
        resetSystem("KCD1#2 船型开关断开，恢复自动补水监控", now);
      }
    }
  }
#endif
}

void updateStateMachine(uint32_t now) {
  switch (g_state) {
    case STATE_BOOT_SAFE:
      if (g_pumpOn) {
        setPumpRelay(false, PUMP_REASON_NONE, now);
      }
      if ((uint32_t)(now - g_stateEnterMs) >= BOOT_SAFE_DELAY_MS) {
        resetDebouncers(now);
#if ENABLE_PAUSE_SWITCH
        if (g_pauseSwStable) {
          enterState(STATE_PAUSED, now, "上电检测到 KCD1#2 处于暂停档，保持停泵待机");
          break;
        }
#endif
        enterState(STATE_IDLE, now, "上电安全延时与 LED 自检完成，进入自动监控");
      }
      break;

    case STATE_IDLE:
      if (g_pumpOn) {
        setPumpRelay(false, PUMP_REASON_NONE, now);
      }
      // 优先级 1：储水箱防干烧（HC-SR04 距离超限或软件模拟空箱）
      if (g_tankDb.stableState) {
        enterState(STATE_FAULT_TANK_EMPTY, now, "储水箱缺水（超声波防干烧），禁止启动补水泵");
        break;
      }
      // 优先级 2：水盆缺水确认且水箱未瞬时缺水
      if (g_basinDb.stableState && !g_tankDb.rawState) {
#if BLOCK_PUMP_ON_BAD_WATER
        if (g_waterQualityDb.stableState) {
          if (!g_badWaterBlockLogged) {
            g_badWaterBlockLogged = true;
            Serial.println(F("[水质拦截] 水盆缺水但水质超标（BLOCK_PUMP_ON_BAD_WATER=1），暂不启动补水"));
          }
          break;
        }
#endif
        g_postFillActive = false;
        enterState(STATE_PUMPING, now, "绿色水位模块确认水盆缺水，启动自动补水");
        setPumpRelay(true, PUMP_REASON_AUTO, now);
      }
      break;

    case STATE_PUMPING:
      // 最高安全优先级 1：抽水中储水箱实时防干烧
      if (g_tankDb.stableState) {
        enterState(STATE_FAULT_TANK_EMPTY, now, "抽水期间储水箱缺水，紧急断泵防干烧！");
        break;
      }

      // 最高安全优先级 2：单次最长抽水超时防溢出保护（永久锁死，绝不自动重试）
      if ((uint32_t)(now - g_pumpStartMs) >= MAX_PUMP_DURATION_MS) {
        enterState(STATE_FAULT_TIMEOUT, now, "单次抽水超时(防溢出锁死)，请排查水管/水位探头后发 reset");
        break;
      }

#if BLOCK_PUMP_ON_BAD_WATER
      if (g_waterQualityDb.stableState) {
        enterState(STATE_COOLDOWN, now, "补水中检测到水质异常，暂停补水");
        break;
      }
#endif

      // 正常停泵分支：水位恢复防抖确认 + 单探头补水余量抬高液位
      if (!g_postFillActive) {
        if (!g_basinDb.stableState) {
          if (POST_FILL_EXTRA_MS == 0UL) {
            enterState(STATE_COOLDOWN, now, "水盆水位恢复，自动停泵");
          } else {
            g_postFillActive = true;
            g_postFillStartMs = now;
            Serial.print(F("[补水] 水面已达探头水位，继续补水余量 "));
            Serial.print(POST_FILL_EXTRA_MS);
            Serial.println(F(" ms..."));
          }
        }
      } else {
        if (g_basinDb.stableState) {
          g_postFillActive = false;
          Serial.println(F("[补水] 余量期间水位再次偏低，取消余量计时继续补水"));
        } else if ((uint32_t)(now - g_postFillStartMs) >= POST_FILL_EXTRA_MS) {
          enterState(STATE_COOLDOWN, now, "补水及余量完成，停泵进入冷却期");
        }
      }
      break;

    case STATE_COOLDOWN:
      if (g_pumpOn) {
        setPumpRelay(false, PUMP_REASON_NONE, now);
      }
      if (g_tankDb.stableState) {
        enterState(STATE_FAULT_TANK_EMPTY, now, "冷却期检测到储水箱缺水");
        break;
      }
      if ((uint32_t)(now - g_stateEnterMs) >= COOLDOWN_DURATION_MS) {
        enterState(STATE_IDLE, now, "补水冷却结束，恢复待机监控");
      }
      break;

    case STATE_FAULT_TANK_EMPTY:
      if (g_pumpOn) {
        setPumpRelay(false, PUMP_REASON_NONE, now);
      }
#if AUTO_RECOVER_TANK_FAULT
      if (!g_tankDb.stableState) {
        enterState(STATE_IDLE, now, "储水箱已加水确认，自动解除防干烧锁定");
      }
#endif
      break;

    case STATE_FAULT_TIMEOUT:
      // 防溢出锁死：严禁自动恢复，必须人工检查后发送 reset 或重启
      if (g_pumpOn) {
        setPumpRelay(false, PUMP_REASON_NONE, now);
      }
      break;

    case STATE_PAUSED:
      if (g_pumpOn) {
        setPumpRelay(false, PUMP_REASON_NONE, now);
      }
      break;

    case STATE_MANUAL_TEST:
      if (g_pumpOn) {
        // 点动定时结束自动断开（若由自动态发起，则自动重置防抖并恢复 IDLE）
        if (g_manualPulseActive && (uint32_t)(now - g_manualPulseStartMs) >= g_manualPulseDurationMs) {
          bool needReturnAuto = g_pulseReturnToAuto;
          g_manualPulseActive = false;
          g_pulseReturnToAuto = false;
          setPumpRelay(false, PUMP_REASON_NONE, now);
          if (needReturnAuto) {
            Serial.println(F("[自测] 补水泵点动定时结束，已自动断开并恢复自动监控"));
            resetDebouncers(now);
            enterState(STATE_IDLE, now, "点动测试完成，自动恢复待机监控");
          } else {
            Serial.println(F("[自测] 补水泵点动定时结束，已自动断开（仍处于手动自测模式，发 mode auto 恢复自动监控）"));
          }
        }
        // 即便在手动自测模式，仍强制保留 15s 单次最长抽水兜底保护！
        else if ((uint32_t)(now - g_pumpStartMs) >= MAX_PUMP_DURATION_MS) {
          bool needReturnAuto = g_pulseReturnToAuto;
          g_manualPulseActive = false;
          g_pulseReturnToAuto = false;
          setPumpRelay(false, PUMP_REASON_NONE, now);
          Serial.println(F("[安全兜底] 手动模式达到补水泵最长抽水上限，已强制断开 HW-803 #1！"));
          if (needReturnAuto) {
            resetDebouncers(now);
            enterState(STATE_IDLE, now, "点动测试触及安全上限，已断开并恢复待机监控");
          }
        }
      }
      break;
  }
}

// 预留继电器 2 独立超时与点动保护（绝不滞留吸合）
void updateAuxRelaySafety(uint32_t now) {
#if ENABLE_RELAY2
  if (!g_auxOn) return;

  if (g_auxPulseActive && (uint32_t)(now - g_auxPulseStartMs) >= g_auxPulseDurationMs) {
    g_auxPulseActive = false;
    setAuxRelay(false, now);
    Serial.println(F("[自测] 预留继电器#2 点动定时结束，已自动断开"));
  } else if ((uint32_t)(now - g_auxStartMs) >= MAX_RELAY2_DURATION_MS) {
    g_auxPulseActive = false;
    setAuxRelay(false, now);
    Serial.println(F("[安全兜底] 预留继电器#2 达到单次最长吸合上限，已强制断开！"));
  }
#else
  (void)now;
#endif
}

// 红绿 LED 非阻塞状态指示驱动
void updateLeds(uint32_t now) {
  // 串口 led test 2 秒交互灯效自检
  if (g_ledTestActive) {
    uint32_t elapsed = (uint32_t)(now - g_ledTestStartMs);
    if (elapsed >= 2000UL) {
      g_ledTestActive = false;
      Serial.println(F("[自测] 红绿 LED 测试结束，恢复正常状态指示"));
    } else if (elapsed < 600UL) {
      setLedOutputs(true, false);  // 前 0.6s 仅亮绿灯
      return;
    } else if (elapsed < 1200UL) {
      setLedOutputs(false, true);  // 中 0.6s 仅亮红灯
      return;
    } else {
      setLedOutputs(true, true);  // 后 0.8s 红绿同亮
      return;
    }
  }

  bool badWater = g_waterQualityDb.stableState;
  bool greenOn = false;
  bool redOn = false;

  switch (g_state) {
    case STATE_BOOT_SAFE:
      // 上电 1s 红绿双灯同亮自检，直观验证两颗 LED 接法与亮度
      greenOn = true;
      redOn = true;
      break;

    case STATE_IDLE:
    case STATE_COOLDOWN:
      // 绿灯常亮；水质异常时红灯常亮提醒，正常时红灯灭
      greenOn = true;
      redOn = badWater;
      break;

    case STATE_PUMPING:
      // 补水中绿灯 1Hz 慢闪；水质异常时红灯常亮提醒
      greenOn = (((now / 500UL) % 2UL) == 0UL);
      redOn = badWater;
      break;

    case STATE_FAULT_TANK_EMPTY:
    case STATE_FAULT_TIMEOUT:
      // 严重故障（储水箱空 / 抽水超时）：红灯 ~3Hz 快闪，绿灯灭
      greenOn = false;
      redOn = (((now / 160UL) % 2UL) == 0UL);
      break;

    case STATE_MANUAL_TEST:
    case STATE_PAUSED:
      // 手动自测 / KCD1 暂停维护态：红绿交替慢闪，防止忘记切回自动
      greenOn = (((now / 500UL) % 2UL) == 0UL);
      redOn = !greenOn;
      break;
  }

  setLedOutputs(greenOn, redOn);
}

// ============================================================================
//  九、串口交互自测与全传感器标定指令系统（115200 波特率）
// ============================================================================

void printHelp() {
  Serial.println(F("\n============= ESP32-S3 宠物自动补水器 (方案 B) 串口指令 ============="));
  Serial.println(F("  help / ?         : 显示本帮助菜单"));
  Serial.println(F("  status / s       : 查看状态机、双继电器、水位电平、超声波cm、浊度与TDS"));
  Serial.println(F("  pulse [ms]       : 点动 HW-803 #1 补水泵(默认2000ms，自动态结束后自动回IDLE)"));
  Serial.println(F("  pump on / off    : 手动开关 HW-803 #1（进入自测态，受15s兜底保护）"));
  Serial.println(F("  relay2 on / off  : 手动开关预留 HW-803 #2（需 ENABLE_RELAY2=1）"));
  Serial.println(F("  pulse2 [ms]      : 点动预留 HW-803 #2 指定毫秒（默认2000ms）"));
  Serial.println(F("  led test         : 依次点亮绿灯 -> 红灯 -> 双亮，2s 后恢复"));
  Serial.println(F("  mode test / auto : 手动自测模式 / 自动补水监控模式切换"));
  Serial.println(F("  sim basin low/ok : 软件模拟【水盆缺水 / 有水】"));
  Serial.println(F("  sim tank empty/ok: 软件模拟【储水箱空箱 / 有水】"));
  Serial.println(F("  sim water dirty/ok:软件模拟【水质超标(红灯常亮) / 水质正常】"));
  Serial.println(F("  sim clear        : 清除全部软件模拟覆盖，恢复读取真实传感器"));
  Serial.println(F("  reset            : 解除故障锁死并回到安全待机（模拟超时后先 sim clear 再 reset）"));
  Serial.println(F("  log on / log off : 开启/关闭每 2 秒自动状态心跳日志"));
  Serial.println(F("=====================================================================\n"));
}

void printStatus(uint32_t now) {
  Serial.println(F("\n---------------------- 系统实时状态 (方案 B) ----------------------"));
  Serial.print(F("当前状态     : "));
  Serial.println(stateToString(g_state));

  // 继电器 #1
  Serial.print(F("补水泵 #1    : "));
  Serial.print(g_pumpOn ? F("ON (吸合抽水)") : F("OFF (断开停泵)"));
  Serial.print(F("  [G"));
  Serial.print(PIN_RELAY_PUMP);
  Serial.print(RELAY1_ACTIVE_HIGH ? F(", H档HIGH触发]") : F(", L档LOW触发]"));
  if (g_pumpOn) {
    Serial.print(F("  已运行 "));
    Serial.print((uint32_t)(now - g_pumpStartMs));
    Serial.print(F("/"));
    Serial.print(MAX_PUMP_DURATION_MS);
    Serial.print(F("ms"));
  }
  Serial.println();

  // 继电器 #2
  Serial.print(F("预留路 #2    : "));
  Serial.print(ENABLE_RELAY2 ? F("[启用] ") : F("[宏关闭] "));
  Serial.print(g_auxOn ? F("ON (吸合)") : F("OFF (断开)"));
  Serial.print(F("  [G"));
  Serial.print(PIN_RELAY_AUX);
  Serial.println(F("]"));

  // 红绿 LED
  Serial.print(F("红绿 LED     : "));
  Serial.print(ENABLE_LEDS ? F("[启用] ") : F("[宏关闭] "));
  Serial.print(F("绿灯(G"));
  Serial.print(PIN_LED_GREEN);
  Serial.print(F(")="));
  Serial.print(g_ledGreenOn ? F("亮") : F("灭"));
  Serial.print(F(" | 红灯(G"));
  Serial.print(PIN_LED_RED);
  Serial.print(F(")="));
  Serial.println(g_ledRedOn ? F("亮") : F("灭"));

  // 水盆绿色水位检测模块 (G4)
  Serial.print(F("水盆绿模块   : G"));
  Serial.print(PIN_BASIN_SENSOR);
  Serial.print(ENABLE_BASIN_SENSOR ? F(" [启用] ") : F(" [宏关闭] "));
  Serial.print(F("来源="));
  Serial.print(simLevelToString(g_simBasin));
#if (BASIN_READ_MODE == SENSOR_MODE_DIGITAL) && ENABLE_BASIN_SENSOR
  Serial.print(F(" | 引脚="));
  Serial.print(digitalRead(PIN_BASIN_SENSOR) == HIGH ? F("HIGH(1)") : F("LOW(0)"));
#elif (BASIN_READ_MODE == SENSOR_MODE_ANALOG) && ENABLE_BASIN_SENSOR
  Serial.print(F(" | ADC="));
  Serial.print(g_basinAdcLast);
#endif
  Serial.print(F(" | 原始="));
  Serial.print(g_basinDb.rawState ? F("缺水") : F("有水"));
  Serial.print(F(" | 防抖="));
  Serial.println(g_basinDb.stableState ? F("缺水") : F("有水"));

  // HC-SR04 超声波水箱防干烧 (G8/G9)
  Serial.print(F("水箱超声波   : G"));
  Serial.print(PIN_ULTRA_TRIG);
  Serial.print(F("/G"));
  Serial.print(PIN_ULTRA_ECHO);
  Serial.print(ENABLE_ULTRASONIC ? F(" [启用] ") : F(" [宏关闭] "));
  Serial.print(F("来源="));
  Serial.print(simLevelToString(g_simTank));
#if ENABLE_ULTRASONIC
  if (g_ultraHasValid) {
    Serial.print(F(" | 距离="));
    Serial.print(g_ultraDistCm, 1);
    Serial.print(F(" cm"));
  } else {
    Serial.print(F(" | 距离=无有效回波"));
  }
  Serial.print(F(" (空>"));
  Serial.print(TANK_EMPTY_DIST_CM, 1);
  Serial.print(F("/满<"));
  Serial.print(TANK_OK_DIST_CM, 1);
  Serial.print(F("cm)"));
  Serial.print(F(" | 防抖="));
  Serial.println(g_tankDb.stableState ? F("空箱锁死") : F("有水"));
#else
  Serial.print(F(" | 防抖="));
  Serial.print(g_tankDb.stableState ? F("空箱锁死") : F("有水"));
  Serial.println(F(" （接好 Echo 分压进 G9 后将 ENABLE_ULTRASONIC 改为 1，当前仍可用 sim tank empty 仿真）"));
#endif

  // 红色浊度模块 (G1)
  Serial.print(F("浊度模块     : G"));
  Serial.print(PIN_TURBIDITY);
  Serial.print(ENABLE_TURBIDITY ? F(" [启用] ") : F(" [宏关闭] "));
#if ENABLE_TURBIDITY
#if TURBIDITY_READ_MODE == SENSOR_MODE_DIGITAL
  Serial.print(F("引脚="));
  Serial.print(digitalRead(PIN_TURBIDITY) == HIGH ? F("HIGH(1)") : F("LOW(0)"));
#else
  Serial.print(F("ADC="));
  Serial.print(g_turbidityAdcLast);
  Serial.print(F(" ("));
  Serial.print((float)g_turbidityMvLast * TURBIDITY_DIVIDER_RATIO / 1000.0f, 2);
  Serial.print(TURBIDITY_LOWER_MEANS_DIRTY ? F("V, 浊<") : F("V, 浊>"));
  Serial.print(TURBIDITY_DIRTY_ADC);
  Serial.print(TURBIDITY_LOWER_MEANS_DIRTY ? F("/清>") : F("/清<"));
  Serial.print(TURBIDITY_CLEAN_ADC);
  Serial.print(F(")"));
#endif
  Serial.print(F(" | 判定="));
  Serial.println(g_turbidityRawDirty ? F("浑浊") : F("清澈"));
#else
  Serial.println(F("（接上 G1 后将 ENABLE_TURBIDITY 改为 1）"));
#endif

  // 蓝色 TDS BOARD V1.0 (G2)
  Serial.print(F("TDS 水质     : G"));
  Serial.print(PIN_TDS);
  Serial.print(ENABLE_TDS ? F(" [启用] ") : F(" [宏关闭] "));
#if ENABLE_TDS
  Serial.print(F("电压="));
  Serial.print((float)g_tdsMvLast / 1000.0f, 3);
  Serial.print(F("V | TDS="));
  Serial.print(g_tdsPpmLast, 0);
  Serial.print(F(" ppm (报警>"));
  Serial.print(TDS_WARN_HIGH_PPM, 0);
  Serial.print(F("/恢复<"));
  Serial.print(TDS_RECOVER_LOW_PPM, 0);
  Serial.print(F(") | 判定="));
  Serial.println(g_tdsRawDirty ? F("超标") : F("正常"));
#else
  Serial.println(F("（焊好 AO/T1/-/+ 排针接 G2 后将 ENABLE_TDS 改为 1）"));
#endif

  // 综合水质状态
  Serial.print(F("综合水质     : 来源="));
  Serial.print(simWaterToString(g_simWater));
  Serial.print(F(" | 防抖结果="));
  Serial.println(g_waterQualityDb.stableState ? F("异常(红灯常亮)") : F("正常"));

#if ENABLE_PAUSE_SWITCH
  Serial.print(F("KCD1#2 开关  : G"));
  Serial.print(PIN_PAUSE_SWITCH);
  Serial.println(g_pauseSwStable ? F(" = 闭合(暂停维护态)") : F(" = 断开(自动运行档)"));
#endif

  if (g_state == STATE_COOLDOWN) {
    uint32_t elapsed = (uint32_t)(now - g_stateEnterMs);
    uint32_t remain = (elapsed < COOLDOWN_DURATION_MS) ? (COOLDOWN_DURATION_MS - elapsed) : 0;
    Serial.print(F("冷却剩余     : "));
    Serial.print(remain);
    Serial.println(F(" ms"));
  }

  Serial.print(F("累计统计     : 补水="));
  Serial.print(g_totalPumpRuns);
  Serial.print(F(" 次 | 累计抽水="));
  Serial.print(g_totalPumpMs / 1000UL);
  Serial.print(F(" s | 运行="));
  Serial.print(now / 1000UL);
  Serial.println(F(" s"));

#if ENABLE_WIFI_WEB
  Serial.print(F("WiFi 状态    : "));
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("已连接 http://"));
    Serial.println(WiFi.localIP());
  } else {
    Serial.println(F("连接中/未连接"));
  }
#endif
  Serial.println(F("---------------------------------------------------------------------\n"));
}

void processSerialLine(char* line, uint32_t now) {
  while (*line == ' ' || *line == '\t') line++;
  size_t len = strlen(line);
  while (len > 0 && (line[len - 1] == ' ' || line[len - 1] == '\t' || line[len - 1] == '\r' || line[len - 1] == '\n')) {
    line[--len] = '\0';
  }
  if (len == 0) return;

  for (size_t i = 0; i < len; i++) {
    if (line[i] >= 'A' && line[i] <= 'Z') {
      line[i] = (char)(line[i] - 'A' + 'a');
    }
  }

  if (strcmp(line, "help") == 0 || strcmp(line, "?") == 0) {
    printHelp();
  } else if (strcmp(line, "status") == 0 || strcmp(line, "s") == 0) {
    printStatus(now);
  } else if (strcmp(line, "mode test") == 0 || strcmp(line, "test") == 0) {
    if (g_state == STATE_PAUSED) {
      Serial.println(F("[拒绝] 当前 KCD1#2 船型开关处于暂停维护档，请先拨回运行档再切换模式！"));
      return;
    }
    enterState(STATE_MANUAL_TEST, now, "串口指令进入手动自测模式");
  } else if (strcmp(line, "mode auto") == 0 || strcmp(line, "auto") == 0) {
    resetSystem("串口指令恢复自动补水模式", now);
  } else if (strcmp(line, "reset") == 0) {
    resetSystem("串口指令复位系统并解除故障锁死", now);
  } else if (strcmp(line, "led test") == 0) {
    g_ledTestActive = true;
    g_ledTestStartMs = now;
    Serial.println(F("[自测] 开始红绿 LED 测试（绿 0.6s -> 红 0.6s -> 双亮 0.8s）..."));
  } else if (strcmp(line, "pump off") == 0 || strcmp(line, "off") == 0) {
    g_manualPulseActive = false;
    if (g_state == STATE_PUMPING) {
      enterState(STATE_COOLDOWN, now, "串口指令手动停泵");
    } else if (g_state == STATE_MANUAL_TEST && g_pulseReturnToAuto) {
      g_pulseReturnToAuto = false;
      setPumpRelay(false, PUMP_REASON_NONE, now);
      resetDebouncers(now);
      enterState(STATE_IDLE, now, "点动测试已手动中止，自动恢复待机监控");
    } else {
      setPumpRelay(false, PUMP_REASON_NONE, now);
      if (g_state == STATE_MANUAL_TEST) {
        Serial.println(F("[提示] 当前仍处于手动自测模式，发送 mode auto 可恢复自动监控"));
      }
    }
  } else if (strcmp(line, "pump on") == 0 || strcmp(line, "on") == 0) {
    if (g_state == STATE_FAULT_TIMEOUT || g_state == STATE_FAULT_TANK_EMPTY || g_state == STATE_PAUSED) {
      Serial.println(F("[拒绝] 当前处于故障锁定或硬件暂停态！请先解除暂停 / 发 reset 或 mode test 后再操作。"));
      return;
    }
    if (g_state != STATE_MANUAL_TEST) {
      enterState(STATE_MANUAL_TEST, now, "串口 pump on 自动切入自测模式");
    }
    g_manualPulseActive = false;
    g_pulseReturnToAuto = false;
    setPumpRelay(true, PUMP_REASON_MANUAL_SERIAL, now);
  } else if (strcmp(line, "pulse") == 0 || strncmp(line, "pulse ", 6) == 0) {
    if (g_state == STATE_FAULT_TIMEOUT || g_state == STATE_FAULT_TANK_EMPTY || g_state == STATE_PAUSED) {
      Serial.println(F("[拒绝] 当前处于故障锁定或硬件暂停态！请先解除暂停 / 发 reset 或 mode test 后再点动。"));
      return;
    }
    uint32_t ms = 2000UL;
    if (strncmp(line, "pulse ", 6) == 0) {
      long parsed = atol(line + 6);
      if (parsed < 100L) parsed = 100L;
      if ((uint32_t)parsed > MAX_PUMP_DURATION_MS) parsed = (long)MAX_PUMP_DURATION_MS;
      ms = (uint32_t)parsed;
    }
    bool returnToAuto = (g_state != STATE_MANUAL_TEST) || g_pulseReturnToAuto;
    if (g_state != STATE_MANUAL_TEST) {
      enterState(STATE_MANUAL_TEST, now, "串口 pulse 临时切入点动测试");
    }
    g_pulseReturnToAuto = returnToAuto;
    g_manualPulseActive = true;
    g_manualPulseStartMs = now;
    g_manualPulseDurationMs = ms;
    Serial.print(F("[自测] 开始补水泵继电器#1 点动测试，时长 "));
    Serial.print(ms);
    Serial.println(F(" ms..."));
    setPumpRelay(true, PUMP_REASON_MANUAL_SERIAL, now);
  } else if (strcmp(line, "relay2 on") == 0) {
#if !ENABLE_RELAY2
    Serial.println(F("[提示] 预留继电器#2 当前被宏禁用，请在顶部将 ENABLE_RELAY2 改为 1 后重新烧录"));
#else
    if (g_state == STATE_PAUSED) {
      Serial.println(F("[拒绝] 当前 KCD1#2 处于暂停态，无法吸合继电器#2"));
      return;
    }
    g_auxPulseActive = false;
    setAuxRelay(true, now);
#endif
  } else if (strcmp(line, "relay2 off") == 0) {
    g_auxPulseActive = false;
    setAuxRelay(false, now);
  } else if (strcmp(line, "pulse2") == 0 || strncmp(line, "pulse2 ", 7) == 0) {
#if !ENABLE_RELAY2
    Serial.println(F("[提示] 预留继电器#2 当前被宏禁用，请在顶部将 ENABLE_RELAY2 改为 1 后重新烧录"));
#else
    if (g_state == STATE_PAUSED) {
      Serial.println(F("[拒绝] 当前 KCD1#2 处于暂停态，无法点动继电器#2"));
      return;
    }
    uint32_t ms = 2000UL;
    if (strncmp(line, "pulse2 ", 7) == 0) {
      long parsed = atol(line + 7);
      if (parsed < 100L) parsed = 100L;
      if ((uint32_t)parsed > MAX_RELAY2_DURATION_MS) parsed = (long)MAX_RELAY2_DURATION_MS;
      ms = (uint32_t)parsed;
    }
    g_auxPulseActive = true;
    g_auxPulseStartMs = now;
    g_auxPulseDurationMs = ms;
    Serial.print(F("[自测] 开始预留继电器#2 点动测试，时长 "));
    Serial.print(ms);
    Serial.println(F(" ms..."));
    setAuxRelay(true, now);
#endif
  } else if (strcmp(line, "sim basin low") == 0) {
    g_simBasin = SIM_FORCE_DRY;
    Serial.println(F("[仿真] 水盆传感器已覆盖为【缺水】(DRY)"));
    if (g_state == STATE_MANUAL_TEST) {
      Serial.println(F("[提示] 当前在手动自测模式，发送 mode auto 可观察自动补水状态机响应"));
    }
  } else if (strcmp(line, "sim basin ok") == 0) {
    g_simBasin = SIM_FORCE_OK;
    Serial.println(F("[仿真] 水盆传感器已覆盖为【有水】(OK)"));
  } else if (strcmp(line, "sim tank empty") == 0) {
    g_simTank = SIM_FORCE_DRY;
    Serial.println(F("[仿真] 储水箱传感器已覆盖为【空箱】(EMPTY)"));
    if (g_state == STATE_MANUAL_TEST) {
      Serial.println(F("[提示] 当前在手动自测模式，发送 mode auto 可观察防干烧急停响应"));
    }
  } else if (strcmp(line, "sim tank ok") == 0) {
    g_simTank = SIM_FORCE_OK;
    Serial.println(F("[仿真] 储水箱传感器已覆盖为【有水】(OK)"));
  } else if (strcmp(line, "sim water dirty") == 0) {
    g_simWater = SIM_WATER_DIRTY;
    Serial.println(F("[仿真] 水质状态已覆盖为【超标浑浊】(DIRTY)，3s 防抖后红灯常亮"));
  } else if (strcmp(line, "sim water ok") == 0) {
    g_simWater = SIM_WATER_OK;
    Serial.println(F("[仿真] 水质状态已覆盖为【清澈正常】(OK)"));
  } else if (strcmp(line, "sim clear") == 0) {
    g_simBasin = SIM_REAL;
    g_simTank = SIM_REAL;
    g_simWater = SIM_WATER_REAL;
    Serial.println(F("[仿真] 已清除全部软件模拟覆盖，恢复读取真实传感器"));
  } else if (strcmp(line, "log on") == 0) {
    g_telemetryLogEnabled = true;
    g_lastTelemetryMs = now;
    Serial.println(F("[日志] 已开启每 2 秒周期遥测打印"));
  } else if (strcmp(line, "log off") == 0) {
    g_telemetryLogEnabled = false;
    Serial.println(F("[日志] 已关闭周期遥测打印"));
  } else {
    Serial.print(F("[未知指令] \""));
    Serial.print(line);
    Serial.println(F("\" —— 输入 help 查看全部支持指令"));
  }
}

void pollSerial(uint32_t now) {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (g_serialBufLen > 0) {
        g_serialBuf[g_serialBufLen] = '\0';
        processSerialLine(g_serialBuf, now);
        g_serialBufLen = 0;
      }
    } else if (c == '\b' || c == 0x7F) {
      if (g_serialBufLen > 0) g_serialBufLen--;
    } else if (g_serialBufLen < SERIAL_BUF_SIZE - 1) {
      g_serialBuf[g_serialBufLen++] = c;
    }
  }

  if (g_telemetryLogEnabled && (uint32_t)(now - g_lastTelemetryMs) >= TELEMETRY_INTERVAL_MS) {
    g_lastTelemetryMs = now;
    Serial.print(F("[遥测] 状态="));
    Serial.print(stateToShortCode(g_state));
    Serial.print(F(" 泵1="));
    Serial.print(g_pumpOn ? F("ON") : F("OFF"));
    Serial.print(F(" 水盆="));
    Serial.print(g_basinDb.stableState ? F("缺水") : F("正常"));
    Serial.print(F(" 水箱="));
    Serial.print(g_tankDb.stableState ? F("空箱") : F("有水"));
    if (g_ultraHasValid) {
      Serial.print(F("("));
      Serial.print(g_ultraDistCm, 1);
      Serial.print(F("cm)"));
    }
    Serial.print(F(" 水质="));
    Serial.print(g_waterQualityDb.stableState ? F("超标") : F("正常"));
#if ENABLE_TURBIDITY && (TURBIDITY_READ_MODE == SENSOR_MODE_ANALOG)
    Serial.print(F(" 浊ADC="));
    Serial.print(g_turbidityAdcLast);
#endif
#if ENABLE_TDS
    Serial.print(F(" TDS="));
    Serial.print(g_tdsPpmLast, 0);
    Serial.print(F("ppm"));
#endif
    Serial.println();
  }
}

// ============================================================================
//  十、可选局域网 WiFi 状态页（内置 WebServer，零第三方库）
// ============================================================================

void initWifiWeb() {
#if ENABLE_WIFI_WEB
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print(F("[WiFi] 正在后台连接: "));
  Serial.println(WIFI_SSID);

  g_webServer.on("/", HTTP_GET, []() {
    uint32_t now = millis();
    String html = F("<!DOCTYPE html><html><head><meta charset='utf-8'>"
                    "<meta http-equiv='refresh' content='3'>"
                    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                    "<title>ESP32-S3 宠物自动补水器 (方案 B)</title>"
                    "<style>body{font-family:sans-serif;max-width:480px;margin:20px auto;padding:0 16px;}"
                    ".card{border:1px solid #ddd;border-radius:10px;padding:16px;margin-bottom:12px;}"
                    "button{padding:10px 16px;margin-right:8px;border:none;border-radius:6px;cursor:pointer;color:#fff;}"
                    ".stop{background:#d9534f;}.rst{background:#0275d8;}</style></head><body>"
                    "<h2>ESP32-S3 宠物自动补水器 (方案 B)</h2><div class='card'>");
    html += F("<p><b>系统状态：</b>");
    html += stateToString(g_state);
    html += F("</p>");
    html += F("<p><b>补水泵 #1 (G6)：</b>");
    html += (g_pumpOn ? F("吸合抽水中 (ON)") : F("断开待机 (OFF)"));
    html += F("</p>");
    html += F("<p><b>水盆水位 (G4)：</b>");
    html += (g_basinDb.stableState ? F("缺水") : F("正常"));
    html += F("</p>");
    html += F("<p><b>储水箱超声波 (G8/G9)：</b>");
    if (g_ultraHasValid) {
      html += String(g_ultraDistCm, 1);
      html += F(" cm (");
      html += (g_tankDb.stableState ? F("空箱报警") : F("有水"));
      html += F(")");
    } else {
      html += (g_tankDb.stableState ? F("空箱报警") : F("无回波/待接"));
    }
    html += F("</p>");
    html += F("<p><b>水质监测 (浊度G1/TDS G2)：</b>");
    html += (g_waterQualityDb.stableState ? F("异常超标(红灯常亮)") : F("正常"));
    html += F("</p>");
    html += F("<p><b>累计补水：</b>");
    html += String(g_totalPumpRuns);
    html += F(" 次 / ");
    html += String(g_totalPumpMs / 1000UL);
    html += F(" 秒（运行 ");
    html += String(now / 1000UL);
    html += F(" 秒）</p></div>");
    html += F("<form method='POST' action='/stop' style='display:inline'><button class='stop'>紧急停泵</button></form>");
    html += F("<form method='POST' action='/reset' style='display:inline'><button class='rst'>复位故障锁定</button></form>");
    html += F("</body></html>");
    g_webServer.send(200, "text/html; charset=utf-8", html);
  });

  g_webServer.on("/api/status", HTTP_GET, []() {
    uint32_t now = millis();
    String json = "{";
    json += "\"state\":\"" + String(stateToShortCode(g_state)) + "\",";
    json += "\"pump1_on\":" + String(g_pumpOn ? "true" : "false") + ",";
    json += "\"relay2_on\":" + String(g_auxOn ? "true" : "false") + ",";
    json += "\"basin_dry\":" + String(g_basinDb.stableState ? "true" : "false") + ",";
    json += "\"tank_empty\":" + String(g_tankDb.stableState ? "true" : "false") + ",";
    json += "\"tank_dist_cm\":" + String(g_ultraHasValid ? g_ultraDistCm : -1.0f, 1) + ",";
    json += "\"water_bad\":" + String(g_waterQualityDb.stableState ? "true" : "false") + ",";
    json += "\"turbidity_adc\":" + String(g_turbidityAdcLast) + ",";
    json += "\"tds_ppm\":" + String(g_tdsPpmLast, 0) + ",";
    json += "\"runs\":" + String(g_totalPumpRuns) + ",";
    json += "\"uptime_s\":" + String(now / 1000UL);
    json += "}";
    g_webServer.send(200, "application/json", json);
  });

  g_webServer.on("/stop", HTTP_POST, []() {
    uint32_t now = millis();
    bool needReturnAuto = (g_state == STATE_MANUAL_TEST && g_pulseReturnToAuto);
    g_manualPulseActive = false;
    g_pulseReturnToAuto = false;
    g_auxPulseActive = false;
    setAuxRelay(false, now);
    if (g_state == STATE_PUMPING) {
      enterState(STATE_COOLDOWN, now, "网页端点击紧急停泵");
    } else if (needReturnAuto) {
      setPumpRelay(false, PUMP_REASON_NONE, now);
      resetDebouncers(now);
      enterState(STATE_IDLE, now, "网页端中止点动测试，自动恢复待机监控");
    } else {
      setPumpRelay(false, PUMP_REASON_NONE, now);
    }
    g_webServer.sendHeader("Location", "/");
    g_webServer.send(303);
  });

  g_webServer.on("/reset", HTTP_POST, []() {
    resetSystem("网页端点击复位解除故障", millis());
    g_webServer.sendHeader("Location", "/");
    g_webServer.send(303);
  });

  g_webServer.begin();
#endif
}

void updateWifiWeb(uint32_t now) {
#if ENABLE_WIFI_WEB
  (void)now;
  if (!g_wifiConnectedNotified && WiFi.status() == WL_CONNECTED) {
    g_wifiConnectedNotified = true;
    Serial.print(F("[WiFi] 连接成功！状态页地址: http://"));
    Serial.println(WiFi.localIP());
  }
  g_webServer.handleClient();
#else
  (void)now;
#endif
}

// ============================================================================
//  十一、Arduino 标准入口 setup() 与 loop()
// ============================================================================

void setup() {
  // 【安全第一条】上电最优先将双 HW-803 继电器均锁死为断开电平，杜绝启动毛刺误抽水！
  digitalWrite(PIN_RELAY_PUMP, RELAY1_OFF_LEVEL);
  pinMode(PIN_RELAY_PUMP, OUTPUT);
  digitalWrite(PIN_RELAY_PUMP, RELAY1_OFF_LEVEL);

  digitalWrite(PIN_RELAY_AUX, RELAY2_OFF_LEVEL);
  pinMode(PIN_RELAY_AUX, OUTPUT);
  digitalWrite(PIN_RELAY_AUX, RELAY2_OFF_LEVEL);

#if ENABLE_LEDS
  digitalWrite(PIN_LED_GREEN, LED_OFF_LEVEL);
  pinMode(PIN_LED_GREEN, OUTPUT);
  digitalWrite(PIN_LED_RED, LED_OFF_LEVEL);
  pinMode(PIN_LED_RED, OUTPUT);
#endif

  // 初始化 CH343 串口（最多等待 1s，离线供电时绝不阻塞卡死）
  Serial.begin(SERIAL_BAUD_RATE);
  uint32_t serialWaitStart = millis();
  while (!Serial && (uint32_t)(millis() - serialWaitStart) < 1000UL) {
    delay(10);
  }

  initSensors();
  initWifiWeb();

  uint32_t now = millis();
  g_state = STATE_BOOT_SAFE;
  g_stateEnterMs = now;
  g_lastSensorMs = now;
  g_lastUltraMs = now;
  resetDebouncers(now);

  // 运行期浮点迟滞阈值合法性自检提醒
  if (TANK_OK_DIST_CM >= TANK_EMPTY_DIST_CM) {
    Serial.println(F("[配置警告] TANK_OK_DIST_CM 应小于 TANK_EMPTY_DIST_CM 以保持超声波迟滞！"));
  }
  if (TDS_RECOVER_LOW_PPM >= TDS_WARN_HIGH_PPM) {
    Serial.println(F("[配置警告] TDS_RECOVER_LOW_PPM 应小于 TDS_WARN_HIGH_PPM 以保持 TDS 迟滞！"));
  }

  Serial.println();
  Serial.println(F("=================================================================="));
  Serial.println(F("  ESP32-S3 宠物自动补水器 (方案 B | CORE-ESP32S3-A10) 启动成功"));
  Serial.println(F("=================================================================="));
  Serial.print(F("补水泵 #1 : G"));
  Serial.print(PIN_RELAY_PUMP);
  Serial.print(RELAY1_ACTIVE_HIGH ? F(" (HW-803 H档 HIGH=抽水)") : F(" (L档 LOW=抽水)"));
  Serial.print(F(" | 预留#2: G"));
  Serial.print(PIN_RELAY_AUX);
  Serial.println(ENABLE_RELAY2 ? F(" [启用]") : F(" [宏关闭,已锁LOW]"));

  Serial.print(F("水盆水位  : G"));
  Serial.print(PIN_BASIN_SENSOR);
  Serial.println(F(" (绿色模块: +棕3V3 / -黄GND / O黑->G4!)"));

  Serial.print(F("储水箱    : HC-SR04 G"));
  Serial.print(PIN_ULTRA_TRIG);
  Serial.print(F("(Trig)/G"));
  Serial.print(PIN_ULTRA_ECHO);
  Serial.println(ENABLE_ULTRASONIC ? F("(Echo) [启用]") : F("(Echo) [宏关闭]"));

  Serial.print(F("水质监测  : 浊度G"));
  Serial.print(PIN_TURBIDITY);
  Serial.print(ENABLE_TURBIDITY ? F("[开]") : F("[关]"));
  Serial.print(F(" | TDS G"));
  Serial.print(PIN_TDS);
  Serial.println(ENABLE_TDS ? F("[开]") : F("[关]"));

  Serial.print(F("状态指示  : 绿LED=G"));
  Serial.print(PIN_LED_GREEN);
  Serial.print(F(" / 红LED=G"));
  Serial.println(PIN_LED_RED);
  Serial.println(F("发送 help 查看全部串口调试指令（今天可先发 pulse 2000 或 status 自测）"));
}

void loop() {
  uint32_t now = millis();

  pollSerial(now);
  sampleSensors(now);
  updatePauseSwitch(now);
  updateStateMachine(now);
  updateAuxRelaySafety(now);
  updateLeds(now);
  updateWifiWeb(now);
}
