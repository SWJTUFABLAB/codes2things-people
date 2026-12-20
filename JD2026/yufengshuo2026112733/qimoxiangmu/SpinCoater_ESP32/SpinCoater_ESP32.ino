/* =====================================================================
 *  ESP32 匀胶机/旋涂台 主控固件（Arduino IDE 工程）  v3.4
 *  工程名: SpinCoater_ESP32.ino
 * ---------------------------------------------------------------------
 *  功能需求：
 *   1. 上电自检：OLED 显示 "READY"，读 MT6701A 记零点（含稳定性校验）；
 *   2. 读限位：罩盖/载片光电限位在位才允许启动，运行中脱开即故障；
 *   3. 设定转速：电位器 / 串口 S<rpm> / 多段工艺配方 R<n>；
 *   4. 软启动：设定值斜坡上升 + PID 闭环（前馈 + 分段增益 + 测量值微分）；
 *   5. 运行中：每 200ms 刷新 OLED（设定值/实际值/偏差/配方段/圈数）；
 *   6. 停止：设定值斜坡降 0（PID 全程闭环）→ 等停转 → 泵延时 1s 关。
 *
 *  v3 修订（针对第二批评审 1~8 条）：
 *   1) 毛刺阈值改为动态：按"当前设定/实际转速中较大者 + 余量"折算每周期
 *      最大可信角度增量，提高 MAX_RPM 不会误判 glitch；
 *   2) 急停改为 GPIO 中断（ISR 内直接 gpio_set_level 切断 PWM 与泵），
 *      响应不依赖 10ms 轮询；注释明确工业做法：急停硬件回路应串联在
 *      驱动电源/真空泵继电器主回路，本固件急停仅作辅助联锁；
 *   3) I2C 恢复改为标准流程：软件模拟 9 个 SCL 时钟释放 SDA，必要时补
 *      STOP 条件，再重建 Wire，覆盖从机拉死 SDA 的场景；
 *   4) 新增多段工艺配方系统：内置 3 条配方（段=转速+斜坡+保持），串口
 *      R1~R3 选择、R0 回手动；所选配方号存 NVS(Preferences)，掉电保留；
 *   5) 新增保护：超速（>110% 量程）故障；堵转检测（设定>300rpm 而实际
 *      长期<25% 即 STALL）；可选电机电流采样（ACS712 接 GPIO35，宏开关）
 *      过流故障；
 *   6) 串口指令支持可选校验和：`CMD*HH`，HH=指令体字节和 mod 256 的两位
 *      十六进制；带校验和时严格校验，另做字符白名单过滤乱码；
 *   7) absPos 改 int64_t，圈数累计不再受 int32 范围限制；
 *   8) PID 微分改为对测量值微分（derivative-on-measurement），设定值阶跃
 *      不再经 D 项放大，抑制编码器噪声引起的微分冲击。
 *
 *  v3.1 修订（针对第三批评审 1~9 条）：
 *   1) 补 saveMode() 前向声明（实现位于文件后部，此前先调用后定义会编译报错）；
 *   2) enterFault 改用 snprintf 写 faultMsg，边界安全无越界风险；
 *   3) 急停 ISR 保留 gpio_set_level 直写逻辑，补充中断上下文调用约束注释；
 *   4) potRpm() 采样累加器加上限钳位，消除静态变量累加溢出隐患；
 *   5) 配方跳段瞬间 holdT0 清零重起，避免保持计时跨段错乱；
 *   6) elapsedMs() 补充 uint32 回绕说明注释（无符号减法回绕安全）；
 *   7) 串口 R0 回手动模式时显式按当前设定源重算 targetRpm，消除赋值分支隐患；
 *   8) pidCompute 输出增加 NaN/inf 显式防护，新增 pwmFromPid() 统一做
 *      "非正→0、超上限→PWM_MAX" 的安全转换，调用点不再裸强转 uint32；
 *   9) 中断注册处注明：estopIsr 已带 IRAM_ATTR，注册函数必须保持该标注。
 *
 *  v3.2 修订（全文件复查纠错）：
 *   1) pidReset() 定义前移到 pidCompute 之前（原实现位于其后，编译报未声明）；
 *   2) 两处 `F("MANUAL") : name` 三目运算改为 if/else（__FlashStringHelper
 *      与 const char* 无公共类型，原写法编译报错）；
 *   3) handleSerial 设 Serial.setTimeout(5)，半截指令不再阻塞控制周期 1s；
 *   4) 字符白名单放行 '?'，修复 HELP/? 指令被误判乱码；
 *   5) 校验和注释示例更正（START*E6、S1500*EF）；
 *   6) 急停 ISR 注释补充：LEDC 引脚上 gpio_set_level 无效，真正停 PWM 靠
 *      主循环 10ms 内 E-STOP 检测切 FAULT，直写仅对普通 GPIO 泵脚生效。
 *
 *  v3.3 修订（适配 ESP32-S3-N16R8 实物板）：
 *   引脚整体迁移：S3 无 GPIO22~25，26~32 为 SPI Flash、33~37 为八角 PSRAM、
 *   0/3/45/46 为 strap、19/20 原生 USB、43/44 UART0、48 板载 RGB，均避开；
 *   新映射 PWM=4、限位=5/6、急停=7、泵=8、电位器=2(ADC1_CH1)、电流=1(ADC1_CH0)、
 *   I2C SDA=9/SCL=10（OLED 与 MT6701A 共总线）；接线表与注释同步更新。
 *
 *  v3.4 修订（按用户实物 OLED 接法调整 I2C）：
 *   OLED 按 SDA=GPIO8、SCL=GPIO9、VCC=3V3、GND=GND 接线（社区常用组合）；
 *   原占用 GPIO8 的真空泵控制改到 GPIO10，MT6701A 与 OLED 仍共该 I2C 总线；
 *   其余引脚不变：PWM=4、限位=5/6、急停=7、电位器=2、电流(可选)=1。
 *
 *  硬件接线（ESP32-S3-N16R8 开发板，实物核对；引脚宏见下方配置区）：
 *  ┌──────────────────┬──────────────┬────────────────────────────────┐
 *  │ 模块             │ S3 引脚       │ 说明                           │
 *  ├──────────────────┼──────────────┼────────────────────────────────┤
 *  │ 电机驱动 PWM 输入 │ GPIO4        │ 3.3V PWM → 驱动板 IN1；        │
 *  │                  │              │ GND 必须与驱动/电源共地         │
 *  │ MT6701A (I2C)    │ SDA=8 SCL=9  │ 从机 0x06，与 OLED 共总线       │
 *  │ OLED HS96L03     │ SDA=8 SCL=9  │ 从机 0x3C；排针序 SDA SCL VCC   │
 *  │ 0.96" IIC        │              │ GND → 对应 3V3/GND             │
 *  │ 罩盖光电限位      │ GPIO5        │ INPUT_PULLUP，遮挡=LOW（可改）  │
 *  │ 载片光电限位      │ GPIO6        │ INPUT_PULLUP，遮挡=LOW（可改）  │
 *  │ 急停按钮          │ GPIO7        │ 上拉、按下接地；建议硬件回路另串 │
 *  │                  │              │ 联驱动电源/泵继电器主回路(工业)  │
 *  │ MOS/继电器(真空泵)│ GPIO10       │ HIGH=泵开；12V→XL1509降5V→MOS→泵│
 *  │ 10k 电位器       │ GPIO2        │ 中抽（ADC1_CH1，仅输入）        │
 *  │ 电流传感器(可选)  │ GPIO1        │ ACS712-05B 等，宏开关启用       │
 *  │ USB 串口         │ UART0(43/44) │ 115200，即板上 USB 口，指令见    │
 *  │                  │              │ handleSerial()                 │
 *  └──────────────────┴──────────────┴────────────────────────────────┘
 *  电源：OLED/编码器/限位/电位器取板上 3V3 与 GND；驱动板 VM 取 12V/24V 电机
 *  电源，其 GND 与 S3 GND 共地；真空泵经 XL1509 5V 输出供 MOS 模块电源端。
 *
 *  依赖库：Adafruit GFX Library、Adafruit SSD1306（Preferences 为内置）
 *  开发板：ESP32 Dev Module（Arduino ESP32 core 2.x / 3.x 均兼容）。
 * ===================================================================== */

#include <Wire.h>
#include <Preferences.h>
#include "driver/gpio.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

/* ------------------------- 引脚与参数配置 -------------------------
 * 目标板：ESP32-S3-N16R8 开发板（实物核对）。S3 上 GPIO22~25 不存在、
 * GPIO26~32 为 SPI Flash、GPIO33~37 为八角 PSRAM(R8)、0/3/45/46 为 strap、
 * 19/20 为原生 USB、43/44 为 UART0、48 为板载 RGB，全部避开；
 * 以下引脚均取自开发板排针实际引出的安全 GPIO。 */
#define PIN_MOTOR_PWM     4       // PWM 调速 -> 驱动板 IN1
#define PIN_LIMIT_LID     5       // 罩盖光电限位（内部上拉）
#define PIN_LIMIT_SLIDE   6       // 载片光电限位（内部上拉）
#define PIN_ESTOP         7       // 中断急停（上拉，按下接地）
#define PIN_PUMP_MOS      10      // MOS 模块/继电器（真空泵）
#define PIN_POT           2       // 10k 电位器中抽（S3 ADC1_CH1）
#define PIN_CURRENT       1       // 可选电流采样（S3 ADC1_CH0，仅输入）

#define I2C_SDA           8       // OLED(HS96L03) 与 MT6701A 共总线
#define I2C_SCL           9

#define USE_CURRENT_SENSE 0       // 1=装了 ACS712 类电流传感器时启用
#define CUR_SENS_V_PER_A  0.185f  // ACS712-05B 灵敏度 185mV/A
#define CUR_ZERO_V        1.65f   // 零电流输出（VCC/2）
#define CUR_OC_A          4.0f    // 过流阈值（A）

#define I2C_HZ            400000
#define I2C_TIMEOUT_MS    20
#define OLED_ADDR         0x3C    // HS96L03 0.96" IIC OLED（实测丝印 SDA SCL VCC GND）
#define MT6701_ADDR       0x06    // 以批次手册为准
#define MT6701_REG_ANGLE  0x03

#define PWM_FREQ          20000
#define PWM_BITS          10
#define PWM_MAX           ((1 << PWM_BITS) - 1)

#define LIMIT_ACTIVE_LOW  1
#define ESTOP_ACTIVE_LOW  1

#define MAX_RPM           3000.0f
#define MIN_RUN_RPM       100.0f
#define STOP_RPM          30.0f
#define RAMP_UP_MS        1500    // 手动模式升速斜坡（配方模式用各段自带值）
#define RAMP_DOWN_MS      800     // 降速斜坡（PID 闭环跟踪）
#define STOP_TIMEOUT_MS   8000
#define PUMP_OFF_DELAY_MS 1000
#define STALL_MS          1500    // 堵转判定持续时长
#define OVERSPEED_RATIO   1.10f   // 实际转速超量程比例即故障

#define CTRL_PERIOD_MS    10
#define SPEED_WIN_MS      100
#define OLED_PERIOD_MS    200

/* ------------------------- PID 分段增益（归一化） ------------------ */
#define KFF   0.85f
struct PidGains { float kp, ki, kd; };
const PidGains GAINS_LOW  = { 1.60f, 2.50f, 0.03f };  // < 800 rpm
const PidGains GAINS_MID  = { 1.20f, 2.00f, 0.05f };  // 800~1800
const PidGains GAINS_HIGH = { 0.90f, 1.50f, 0.08f };  // > 1800
#define BAND_LO 800.0f
#define BAND_HI 1800.0f
#define BAND_HYST 50.0f
#define I_MAX 0.40f

#define RPM_EMA_ALPHA     0.50f
#define POT_EMA_ALPHA     0.35f
#define POT_DEADBAND      (MAX_RPM * 0.004f)

/* ------------------------- 工艺配方 -------------------------------
 * 段 = {目标rpm, 斜坡ms, 保持ms}；末段保持结束自动进入停止时序。 */
struct RecipeStep { float rpm; uint16_t rampMs; uint16_t holdMs; };
struct Recipe     { const char *name; const RecipeStep *steps; uint8_t n; };
const RecipeStep REC1_STEPS[] = { { 500.0f, 1000, 3000 }, { 3000.0f, 2000, 20000 } };
const RecipeStep REC2_STEPS[] = { { 1000.0f, 1500, 10000 }, { 2500.0f, 2000, 10000 } };
const RecipeStep REC3_STEPS[] = { { 2000.0f, 1500, 30000 } };
const Recipe RECIPES[] = {
  { "R1 500/3s->3000/20s", REC1_STEPS, 2 },
  { "R2 1000/10s->2500/10s", REC2_STEPS, 2 },
  { "R3 2000/30s", REC3_STEPS, 1 },
};
#define RECIPE_COUNT 3

/* ------------------------- LEDC PWM 版本适配 ----------------------- */
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #define PWM_INIT(pin)      ledcAttach(pin, PWM_FREQ, PWM_BITS)
  #define PWM_OUT(pin, val)  ledcWrite(pin, val)
#else
  #define PWM_INIT(pin)      do { ledcSetup(0, PWM_FREQ, PWM_BITS); ledcAttachPin(pin, 0); } while (0)
  #define PWM_OUT(pin, val)  ledcWrite(0, val)
#endif

static inline uint32_t elapsedMs(uint32_t t0) { return (uint32_t)(millis() - t0); }
/* 注：所有"now - t0"型时间差一律走 elapsedMs()：uint32 无符号减法在
 * millis() 约 49.7 天回绕时结果仍正确；禁止再写 (int)(now - t0) 之类的
 * 有符号比较，回绕后会变负数导致判断失效。 */

/* ------------------------- 全局对象与状态 -------------------------- */
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Preferences prefs;
void saveMode();   // NVS 模式保存（实现在文件后部），前向声明防编译报错

enum State : uint8_t {
  ST_SELFTEST, ST_IDLE, ST_STARTING, ST_RUNNING, ST_STOPPING, ST_FAULT
};
State state = ST_SELFTEST;

volatile bool cmdStart = false, cmdStop = false;
volatile bool estopLatch = false;          // 急停中断置位
bool   serialSetMode = false;              // true=串口S设定, false=电位器
uint8_t runMode = 0;                       // 0=手动, 1..N=配方编号
float  serialSetRpm  = 0.0f;
bool   pumpOn        = false;

float  targetRpm    = 0.0f;                // 当前段/手动目标
float  slewSetpoint = 0.0f;                // 限速后的 PID 设定值
float  actualRpm    = 0.0f;
uint32_t stopT0 = 0, pumpOffT0 = 0, holdT0 = 0, stallT0 = 0;
uint8_t  stopPhase = 0;
uint8_t  segIdx = 0;                       // 配方当前段
bool     atTarget = false;

/* 编码器：absPos 为相对上电零点的累计角度计数（int64，多圈不溢出） */
uint16_t encZero = 0, encLast = 0;
int64_t  absPos = 0, spdWinPos = 0;
uint32_t spdWinT0 = 0;
bool     encValid = false;
uint8_t  encErrCnt = 0, glitchCnt = 0;

float    pidInteg = 0.0f, pidLastMeas = 0.0f;
uint8_t  gainBand = 1;
float    curAmp = 0.0f;                    // 电流 EMA（A）
uint32_t ctrlT0 = 0, oledT0 = 0, lastMillis = 0;
char     faultMsg[22] = "";

/* ------------------------- 急停 ISR（硬件级快速切断） ---------------
 * 工业注：急停按钮的硬件回路应串联在电机驱动电源与真空泵继电器主回路中，
 * 做到物理断电；此处 GPIO 中断切断仅为固件辅助联锁（第二道）。
 * 中断上下文约束：本 ISR 仅做两件事——置标志位 + 两次 gpio_set_level
 * 直写寄存器级 IO。ESP32 中断上下文不建议调用串口/动态分配/I2C 等重操作，
 * 此处调用量极小（每次急停边沿最多 2 次），保留原逻辑并在此提醒：
 * 后续若扩展 ISR 功能，禁止在其中加入任何非 IRAM 安全函数。
 * 注意：若 PIN_MOTOR_PWM 使用 LEDC 外设输出，gpio_set_level 对其无效，
 * 真正立即停 PWM 依赖主循环 10ms 内的 E-STOP 检测把状态切到 FAULT；
 * 此处直写仅对配置为普通 GPIO 的输出（泵脚）立即生效。 */
void IRAM_ATTR estopIsr() {
  if (
#if ESTOP_ACTIVE_LOW
      digitalRead(PIN_ESTOP) == LOW
#else
      digitalRead(PIN_ESTOP) == HIGH
#endif
  ) {
    estopLatch = true;
    gpio_set_level((gpio_num_t)PIN_MOTOR_PWM, 0);   // ISR 安全：立即停 PWM
    gpio_set_level((gpio_num_t)PIN_PUMP_MOS, 0);    // 立即停泵
    pumpOn = false;
  }
}

/* =====================================================================
 *  MT6701A 读取（I2C，14bit）：写 0x03 连读 2 字节，angle=(H<<6)|(L>>2)。
 * ===================================================================== */
bool readEncoderRaw(uint16_t &raw) {
  Wire.beginTransmission(MT6701_ADDR);
  Wire.write(MT6701_REG_ANGLE);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MT6701_ADDR, (uint8_t)2) != 2) return false;
  uint8_t h = Wire.read();
  uint8_t l = Wire.read();
  raw = ((uint16_t)(h << 6) | (l >> 2)) & 0x3FFF;
  return true;
}

/* I2C 总线恢复：9 个 SCL 时钟释放被从机拉低的 SDA，必要时补 STOP，再重建 */
void i2cBusRecover() {
  Wire.end();
  pinMode(I2C_SCL, OUTPUT);
  pinMode(I2C_SDA, INPUT_PULLUP);
  for (uint8_t i = 0; i < 9; i++) {
    if (digitalRead(I2C_SDA) == HIGH) break;       // SDA 已释放
    digitalWrite(I2C_SCL, LOW);  delayMicroseconds(5);
    digitalWrite(I2C_SCL, HIGH); delayMicroseconds(5);
  }
  if (digitalRead(I2C_SDA) == LOW) {               // 补一个 STOP 条件
    digitalWrite(I2C_SCL, LOW);
    pinMode(I2C_SDA, OUTPUT); digitalWrite(I2C_SDA, LOW);
    delayMicroseconds(5);
    digitalWrite(I2C_SCL, HIGH); delayMicroseconds(5);
    digitalWrite(I2C_SDA, HIGH);
    pinMode(I2C_SDA, INPUT_PULLUP);
  }
  Wire.begin(I2C_SDA, I2C_SCL, I2C_HZ);
  Wire.setTimeOut(I2C_TIMEOUT_MS);
}

/* ------------------------- 限位 / 急停 ----------------------------- */
bool limitTriggered(uint8_t pin) {
#if LIMIT_ACTIVE_LOW
  return digitalRead(pin) == LOW;
#else
  return digitalRead(pin) == HIGH;
#endif
}
bool lidInPlace()   { return limitTriggered(PIN_LIMIT_LID); }
bool slideInPlace() { return limitTriggered(PIN_LIMIT_SLIDE); }
bool limitsOk()     { return lidInPlace() && slideInPlace(); }
bool estopActive()  {
#if ESTOP_ACTIVE_LOW
  return digitalRead(PIN_ESTOP) == LOW;
#else
  return digitalRead(PIN_ESTOP) == HIGH;
#endif
}

void setPump(bool on) {
  pumpOn = on;
  digitalWrite(PIN_PUMP_MOS, on ? HIGH : LOW);
}

/* ------------------------- 电位器（均值+EMA+死区） ------------------ */
float potRpm() {
  static uint32_t acc = 0; static uint8_t n = 0; static float lastPotRpm = 0.0f;
  /* 累加上限保护：正常路径 n 到 8 即清零；即使复位分支异常跳过，
   * acc 也被钳在窗口上限内（8*4095 远小于 uint32 上限，双重保险）。 */
  if (n < 8) { acc += (uint32_t)analogRead(PIN_POT); n++; }
  if (acc > 8UL * 4095UL) acc = 8UL * 4095UL;
  if (n >= 8) {
    float v = (float)acc / n / 4095.0f;
    acc = 0; n = 0;
    if (v < 0.02f) v = 0.0f;
    float rpm = v * MAX_RPM;
    rpm = lastPotRpm + POT_EMA_ALPHA * (rpm - lastPotRpm);
    if (fabsf(rpm - lastPotRpm) < POT_DEADBAND) rpm = lastPotRpm;
    lastPotRpm = rpm;
  }
  return lastPotRpm;
}

/* ------------------------- 配方访问 -------------------------------- */
bool recipeActive() { return runMode >= 1 && runMode <= RECIPE_COUNT; }
const Recipe &curRecipe() { return RECIPES[runMode - 1]; }
uint32_t curRampMs() { return recipeActive() ? curRecipe().steps[segIdx].rampMs : RAMP_UP_MS; }
uint32_t curHoldMs() { return recipeActive() ? curRecipe().steps[segIdx].holdMs : 0; }

/* ------------------------- OLED 输出 ------------------------------- */
void oledShow(const char *title) {
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);  oled.print(F("State: ")); oled.println(title);
  oled.setCursor(0, 8);  oled.print(F("Set : ")); oled.print(targetRpm, 0); oled.println(F(" rpm"));
  oled.setCursor(0, 16); oled.print(F("Act : ")); oled.print(actualRpm, 0); oled.println(F(" rpm"));
  oled.setCursor(0, 24); oled.print(F("Err : ")); oled.print(targetRpm - actualRpm, 0); oled.println(F(" rpm"));
  oled.setCursor(0, 32);
  oled.print(F("Pump:")); oled.print(pumpOn ? "ON " : "OFF");
  oled.print(F(" Lid:"));  oled.print(lidInPlace()   ? "OK" : "--");
  oled.print(F(" Slid:")); oled.println(slideInPlace() ? "OK" : "--");
  oled.setCursor(0, 40);
  if (recipeActive()) {
    oled.print(curRecipe().name);
    oled.print(F(" seg ")); oled.print(segIdx + 1); oled.print('/'); oled.print(curRecipe().n);
  } else {
    oled.print(F("Manual(")); oled.print(serialSetMode ? "SER)" : "POT)");
  }
  oled.setCursor(0, 48);
  oled.print(F("Pos : ")); oled.print((double)absPos / 16384.0, 2); oled.println(F(" rev"));
  oled.setCursor(0, 56);
  if (state == ST_FAULT) { oled.print(F("FAULT: ")); oled.print(faultMsg); }
#if USE_CURRENT_SENSE
  else { oled.print(F("Cur : ")); oled.print(curAmp, 2); oled.print(F(" A")); }
#endif
  oled.display();
}

/* ------------------------- PID（分段增益+前馈+测量值微分） ---------- */
void pidReset() { pidInteg = 0.0f; pidLastMeas = actualRpm; }   // 定义前移：pidCompute 内部会调用
void pidSelectGains(float ref) {
  if (gainBand == 0 && ref > BAND_LO + BAND_HYST)      gainBand = 1;
  else if (gainBand == 1) {
    if (ref < BAND_LO - BAND_HYST)                     gainBand = 0;
    else if (ref > BAND_HI + BAND_HYST)                gainBand = 2;
  }
  else if (gainBand == 2 && ref < BAND_HI - BAND_HYST) gainBand = 1;
}
float pidCompute(float setpoint, float measured, float dtSec) {
  pidSelectGains(setpoint);
  const PidGains g = (gainBand == 0) ? GAINS_LOW : (gainBand == 1 ? GAINS_MID : GAINS_HIGH);
  float en = (setpoint - measured) / MAX_RPM;
  pidInteg += en * dtSec;
  pidInteg  = constrain(pidInteg, -I_MAX, I_MAX);
  /* D 项对测量值微分：设定阶跃不产生微分冲击，噪声放大小于误差微分 */
  float dMeas = (measured - pidLastMeas) / dtSec / MAX_RPM;
  pidLastMeas = measured;
  float out = (KFF * (setpoint / MAX_RPM) + g.kp * en + g.ki * pidInteg - g.kd * dMeas) * PWM_MAX;
  if (isnan(out) || isinf(out)) { pidReset(); return 0.0f; }   // 显式防护：异常即复位并输出0
  return constrain(out, 0.0f, (float)PWM_MAX);                 // 返回值恒 >= 0
}
/* PID 输出转 PWM 寄存器值的统一安全转换：非正/NaN→0，超上限→PWM_MAX，
 * 所有写 PWM 的地方必须经此函数，禁止裸 (uint32_t) 强转。 */
static inline uint32_t pwmFromPid(float v) {
  if (isnan(v) || v <= 0.0f) return 0;
  if (v >= (float)PWM_MAX) return (uint32_t)PWM_MAX;
  return (uint32_t)v;
}
/* ------------------------- 设定值限速器（slew） -------------------- */
void slewStep(uint32_t dtMs, float goal, uint32_t rampUpMs) {
  float diff  = goal - slewSetpoint;
  float maxUp = (MAX_RPM / (float)rampUpMs)   * dtMs;
  float maxDn = (MAX_RPM / (float)RAMP_DOWN_MS) * dtMs;
  slewSetpoint += constrain(diff, -maxDn, maxUp);
}

void enterFault(const char *msg) {
  snprintf(faultMsg, sizeof(faultMsg), "%s", msg);   // 边界安全，永不越界
  PWM_OUT(PIN_MOTOR_PWM, 0);
  setPump(false);
  pidReset();
  targetRpm = 0; slewSetpoint = 0;
  state = ST_FAULT;
}

/* =====================================================================
 *  串口协议：指令体 + 可选校验和  `BODY*HH`
 *  HH = 指令体所有字节之和 mod 256 的两位十六进制。
 *  示例：START 各字节和 0x1E6 mod 256 = 0xE6 → 发送 "START*E6"；
 *        S1500 各字节和 0x1EF mod 256 = 0xEF → 发送 "S1500*EF"。
 *  带 * 时严格校验；不带则兼容旧用法。字符白名单过滤乱码（放行 '?'）。
 *  指令：S<rpm> | START | STOP | PUMP1 | PUMP0 | POT | R0..R3 | POS | HELP
 * ===================================================================== */
void handleSerial() {
  Serial.setTimeout(5);          // 无换行时最多等5ms，避免阻塞10ms控制周期
  while (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim(); line.toUpperCase();
    if (line.length() == 0) continue;   // 超时返回空串，丢弃半截指令，等下一条完整行

    String body = line;
    int star = line.indexOf('*');
    if (star >= 0) {
      body = line.substring(0, star);
      uint8_t want = (uint8_t)strtol(line.substring(star + 1).c_str(), NULL, 16);
      uint8_t sum = 0;
      for (uint16_t i = 0; i < body.length(); i++) sum += (uint8_t)body[i];
      if (sum != want) { Serial.println(F("CHK ERR")); continue; }
    }
    bool clean = body.length() > 0;
    for (uint16_t i = 0; clean && i < body.length(); i++) {
      char c = body[i];
      if (!isAlphaNumeric(c) && c != '?') clean = false;   // 放行 '?'，否则 HELP/? 被误杀
    }
    if (!clean) { Serial.println(F("BAD CHARS")); continue; }

    if      (body == "START")  { cmdStart = true; }
    else if (body == "STOP")   { cmdStop  = true; }
    else if (body == "PUMP1")  { setPump(true);  Serial.println(F("Pump ON")); }
    else if (body == "PUMP0")  { setPump(false); Serial.println(F("Pump OFF")); }
    else if (body == "POT")    { serialSetMode = false; runMode = 0; saveMode();
                                 Serial.println(F("Speed source: POT (manual)")); }
    else if (body == "POS")    {
      int64_t revs = absPos / 16384;
      int64_t ang  = absPos % 16384; if (ang < 0) ang += 16384;
      Serial.printf("Revs(from zero)=%lld Angle=%lld\n", (long long)revs, (long long)ang);
    }
    else if (body == "HELP" || body == "?") {
      Serial.println(F("Cmds: S<rpm>|START|STOP|PUMP1|PUMP0|POT|R0..R3|POS  (opt *HH checksum)"));
    }
    else if (body[0] == 'R') {
      uint8_t r = (uint8_t)body.substring(1).toInt();
      if (r <= RECIPE_COUNT) {
        runMode = r; segIdx = 0; atTarget = false; holdT0 = millis();
        if (r == 0) {   // 回手动：按当前设定源显式重算目标，避免残留配方值
          targetRpm = constrain(serialSetMode ? serialSetRpm : potRpm(), 0.0f, MAX_RPM);
        } else {
          targetRpm = RECIPES[r - 1].steps[0].rpm;   // 运行中切配方立即换目标
        }
        saveMode();
        Serial.print(F("Mode: "));
        if (r == 0) Serial.println(F("MANUAL"));      // 三目两侧类型不同，改 if/else 防编译报错
        else        Serial.println(RECIPES[r - 1].name);
      } else Serial.println(F("Recipe out of range"));
    }
    else if (body[0] == 'S') {
      float rpm = body.substring(1).toFloat();
      if (rpm >= 0 && rpm <= MAX_RPM) {
        serialSetRpm = rpm; serialSetMode = true; runMode = 0; saveMode();
        Serial.print(F("Set rpm = ")); Serial.println(rpm, 0);
      } else Serial.println(F("Rpm out of range (0~MAX_RPM)"));
    }
    else Serial.println(F("Unknown cmd, send HELP"));
  }
}

/* 模式（手动/配方号）存 NVS，掉电保留 */
void saveMode() { prefs.putUChar("mode", runMode); }

/* ===================================================================== */
void setup() {
  Serial.begin(115200);

  pinMode(PIN_LIMIT_LID,   INPUT_PULLUP);
  pinMode(PIN_LIMIT_SLIDE, INPUT_PULLUP);
  pinMode(PIN_ESTOP,       INPUT_PULLUP);
  pinMode(PIN_PUMP_MOS,    OUTPUT);
  setPump(false);

  PWM_INIT(PIN_MOTOR_PWM);
  PWM_OUT(PIN_MOTOR_PWM, 0);

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_POT, ADC_11db);
#if USE_CURRENT_SENSE
  analogSetPinAttenuation(PIN_CURRENT, ADC_11db);
#endif

  Wire.begin(I2C_SDA, I2C_SCL, I2C_HZ);
  Wire.setTimeOut(I2C_TIMEOUT_MS);
  oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  oled.clearDisplay(); oled.display();

  prefs.begin("spincoater", false);
  runMode = prefs.getUChar("mode", 0);
  if (runMode > RECIPE_COUNT) runMode = 0;

  /* 急停中断（边沿触发，ISR 内立即切断 PWM/泵）。
   * 注意：estopIsr 已标记 IRAM_ATTR；若日后更换/新增中断服务函数，
   * 必须同样加 IRAM_ATTR，否则 flash cache 关闭时中断会崩溃。 */
  attachInterrupt(digitalPinToInterrupt(PIN_ESTOP), estopIsr, CHANGE);

  /* ---- 1. 上电自检：READY + 编码器零点/稳定性校验 ---- */
  oled.setTextSize(2);
  oled.setCursor(24, 24);
  oled.println(F("READY"));
  oled.display();

  uint16_t raw, first = 0;
  uint8_t stable = 0;
  encValid = false;
  for (uint8_t i = 0; i < 12 && !encValid; i++) {   // 连续3次稳定读数才通过
    if (readEncoderRaw(raw)) {
      if (stable == 0) { first = raw; stable = 1; }
      else if (abs((int32_t)raw - (int32_t)first) <= 30) {
        if (++stable >= 3) encValid = true;
      } else { first = raw; stable = 1; }           // 读数跳变，重新取基准
    } else stable = 0;
    delay(20);
  }
  if (!encValid) enterFault("ENCODER NO ACK");
  else {
    encZero = first; encLast = first;
    absPos = 0; spdWinPos = 0; spdWinT0 = millis();
    Serial.print(F("Encoder zero = ")); Serial.println(encZero);
    Serial.print(F("Lid="));    Serial.print(lidInPlace()   ? "OK" : "MISSING");
    Serial.print(F(" Slide=")); Serial.print(slideInPlace() ? "OK" : "MISSING");
    Serial.print(F(" EStop=")); Serial.print(estopActive()  ? "PRESSED" : "OK");
    Serial.print(F(" Mode="));
    if (runMode == 0) Serial.println(F("MANUAL"));
    else              Serial.println(RECIPES[runMode - 1].name);
  }
  delay(600);

  state = ST_IDLE;
  ctrlT0 = lastMillis = oledT0 = millis();
}

void loop() {
  uint32_t now = millis();
  handleSerial();

  /* ---- 控制任务：固定 10ms 周期 ---- */
  if (elapsedMs(lastMillis) >= CTRL_PERIOD_MS) {
    uint32_t dtMs = elapsedMs(lastMillis);
    lastMillis = now;
    float dtSec = constrain(dtMs / 1000.0f, 0.005f, 0.05f);

    /* 编码器采样：解缠绕累加 absPos（int64 多圈计数） */
    uint16_t raw;
    if (readEncoderRaw(raw)) {
      int32_t d = (int32_t)raw - (int32_t)encLast;
      if (d >  8192) d -= 16384;
      if (d < -8192) d += 16384;
      /* 动态毛刺阈值：跟随当前转速 + 余量，提高量程不误判 */
      float rpmRef = max(max(slewSetpoint, actualRpm), 200.0f) + 600.0f;
      int32_t maxDelta = (int32_t)(rpmRef / 60.0f * dtSec * 16384.0f * 1.3f);
      if (maxDelta < 819) maxDelta = 819;             // 下限 0.05 圈/周期
      if (abs(d) <= maxDelta) { absPos += d; glitchCnt = 0; }
      else if (++glitchCnt >= 5 && state != ST_FAULT) enterFault("ENC GLITCH");
      encLast = raw;
      encErrCnt = 0;
      if (!encValid) encValid = true;
    } else if (++encErrCnt >= 50 && state != ST_FAULT) {
      enterFault("ENCODER LOST");
    }
    if (encErrCnt == 25) i2cBusRecover();

    /* 测速窗口：100ms 差分 + EMA */
    if (elapsedMs(spdWinT0) >= SPEED_WIN_MS) {
      float dt = elapsedMs(spdWinT0) / 1000.0f;
      float inst = (float)(absPos - spdWinPos) / 16384.0f * 60.0f / dt;
      if (fabsf(inst) <= MAX_RPM * 1.5f) actualRpm += RPM_EMA_ALPHA * (inst - actualRpm);
      spdWinPos = absPos; spdWinT0 = now;
    }

#if USE_CURRENT_SENSE
    {
      float v = analogRead(PIN_CURRENT) / 4095.0f * 3.3f;
      float a = fabsf((v - CUR_ZERO_V) / CUR_SENS_V_PER_A);
      curAmp += 0.2f * (a - curAmp);
    }
#endif

    /* 急停：中断置位或电平轮询，任一命中即故障（ISR 已先行切断输出） */
    if ((estopLatch || estopActive()) && state != ST_FAULT) {
      estopLatch = false;
      enterFault("E-STOP");
    }

    /* 运行中限位脱开 -> 故障 */
    if ((state == ST_STARTING || state == ST_RUNNING) && !limitsOk()) {
      enterFault("LIMIT OPEN");
    }

    /* 保护：超速 / 堵转 / 过流（仅运动状态判定） */
    if (state == ST_STARTING || state == ST_RUNNING) {
      if (actualRpm > MAX_RPM * OVERSPEED_RATIO) enterFault("OVERSPEED");
      else if (slewSetpoint > 300.0f && actualRpm < slewSetpoint * 0.25f) {
        if (stallT0 == 0) stallT0 = now;
        else if (elapsedMs(stallT0) > STALL_MS) enterFault("STALL");
      } else stallT0 = 0;
#if USE_CURRENT_SENSE
      if (curAmp > CUR_OC_A) enterFault("OVERCURRENT");
#endif
    } else stallT0 = 0;

    /* ---- 状态机 ---- */
    switch (state) {

      case ST_SELFTEST:
        break;

      case ST_IDLE: {
        PWM_OUT(PIN_MOTOR_PWM, 0);
        slewSetpoint = 0.0f;
        if (!recipeActive()) {
          targetRpm = constrain(serialSetMode ? serialSetRpm : potRpm(), 0.0f, MAX_RPM);
        }
        if (cmdStart) {
          cmdStart = false;
          if (!encValid)   { enterFault("NO ENCODER"); break; }
          if (estopActive()){ Serial.println(F("BLOCKED: E-STOP pressed")); break; }
          if (!limitsOk()) { Serial.println(F("BLOCKED: lid/slide limit not in place")); break; }
          if (recipeActive()) { segIdx = 0; atTarget = false; targetRpm = curRecipe().steps[0].rpm; }
          if (targetRpm < MIN_RUN_RPM) { Serial.println(F("BLOCKED: setpoint too low")); break; }
          setPump(true);
          pidReset();
          slewSetpoint = 0.0f;
          state = ST_STARTING;
          Serial.print(F("START -> ")); Serial.print(targetRpm, 0); Serial.println(F(" rpm"));
        }
        break;
      }

      case ST_STARTING: {
        slewStep(dtMs, targetRpm, curRampMs());
        PWM_OUT(PIN_MOTOR_PWM, pwmFromPid(pidCompute(slewSetpoint, actualRpm, dtSec)));
        if (slewSetpoint >= targetRpm - 0.5f) {
          atTarget = true; holdT0 = now;
          state = ST_RUNNING;
          Serial.println(F("RUNNING (ramp done, PID closed-loop)"));
        }
        break;
      }

      case ST_RUNNING: {
        if (recipeActive()) {
          /* 配方：到目标后保持 holdMs，再进下一段；末段结束自动停机 */
          if (fabsf(slewSetpoint - targetRpm) < 1.0f) {
            if (!atTarget) { atTarget = true; holdT0 = now; }
            else if (elapsedMs(holdT0) >= curHoldMs()) {
              segIdx++;
              if (segIdx >= curRecipe().n) {
                stopPhase = 0; stopT0 = now; state = ST_STOPPING;
                Serial.println(F("Recipe done -> stopping"));
                break;
              }
              targetRpm = curRecipe().steps[segIdx].rpm;
              atTarget = false;
              holdT0 = now;                          // 跳段瞬间清零重起保持计时
              Serial.print(F("Recipe seg ")); Serial.print(segIdx + 1);
              Serial.print(F(" -> ")); Serial.print(targetRpm, 0); Serial.println(F(" rpm"));
            }
          } else atTarget = false;
          slewStep(dtMs, targetRpm, curRampMs());
        } else {
          float newTarget = constrain(serialSetMode ? serialSetRpm : potRpm(), 0.0f, MAX_RPM);
          targetRpm = newTarget;
          if (targetRpm < MIN_RUN_RPM) {
            stopPhase = 0; stopT0 = now; state = ST_STOPPING;
            Serial.println(F("Setpoint to zero -> stopping"));
            break;
          }
          slewStep(dtMs, targetRpm, RAMP_UP_MS);
        }
        PWM_OUT(PIN_MOTOR_PWM, pwmFromPid(pidCompute(slewSetpoint, actualRpm, dtSec)));
        break;
      }

      case ST_STOPPING: {
        if (stopPhase == 0) {
          slewStep(dtMs, 0.0f, RAMP_DOWN_MS);
          PWM_OUT(PIN_MOTOR_PWM, pwmFromPid(pidCompute(slewSetpoint, actualRpm, dtSec)));
          if (slewSetpoint <= 0.5f) {
            slewSetpoint = 0.0f; PWM_OUT(PIN_MOTOR_PWM, 0);
            stopPhase = 1; stopT0 = now;
          }
        } else if (stopPhase == 1) {
          PWM_OUT(PIN_MOTOR_PWM, 0);
          if (fabsf(actualRpm) < STOP_RPM) { stopPhase = 2; pumpOffT0 = now; }
          else if (elapsedMs(stopT0) > STOP_TIMEOUT_MS) enterFault("STOP TIMEOUT");
        } else {
          if (elapsedMs(pumpOffT0) >= PUMP_OFF_DELAY_MS) {
            setPump(false);
            targetRpm = 0; slewSetpoint = 0;
            segIdx = 0; atTarget = false;
            state = ST_IDLE;
            Serial.println(F("STOPPED, pump off after 1s delay"));
          }
        }
        break;
      }

      case ST_FAULT: {
        PWM_OUT(PIN_MOTOR_PWM, 0);
        if (cmdStop) {
          cmdStop = false;
          if (estopActive())            Serial.println(F("Cannot clear: E-STOP still pressed"));
          else if (!limitsOk())         Serial.println(F("Cannot clear: lid/slide limit open"));
          else if (!readEncoderRaw(encLast)) Serial.println(F("Cannot clear: encoder not responding"));
          else {
            encValid = true; encErrCnt = 0; glitchCnt = 0; estopLatch = false;
            absPos = 0; spdWinPos = 0; spdWinT0 = millis();
            faultMsg[0] = '\0';
            state = ST_IDLE;
            Serial.println(F("Fault cleared -> IDLE"));
          }
        }
        break;
      }
    }

    if (cmdStop && (state == ST_STARTING || state == ST_RUNNING)) {
      cmdStop = false;
      stopPhase = 0; stopT0 = now;
      state = ST_STOPPING;
      Serial.println(F("STOP cmd: slewing setpoint down (PID active)..."));
    }
  }

  /* ---- 5. OLED 刷新：固定 200ms ---- */
  if (elapsedMs(oledT0) >= OLED_PERIOD_MS) {
    oledT0 = millis();
    const char *t = "IDLE";
    switch (state) {
      case ST_SELFTEST: t = "SELFTEST";   break;
      case ST_IDLE:     t = "IDLE";       break;
      case ST_STARTING: t = "SOFT-START"; break;
      case ST_RUNNING:  t = "RUNNING";    break;
      case ST_STOPPING: t = "STOPPING";   break;
      case ST_FAULT:    t = "FAULT";      break;
    }
    oledShow(t);
  }
}
