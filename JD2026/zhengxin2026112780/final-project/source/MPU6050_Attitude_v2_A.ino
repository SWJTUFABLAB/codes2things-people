/* =============================================================================
 * 期末项目 · A 部分：传感器与固件（半导体载台调平演示）
 * MPU6050 倾角测量 + 阈值报警判定（互补滤波）
 *
 * 开发环境：Arduino IDE + Arduino-ESP32 core
 * 开发板  ：ESP32S2 Dev Module
 * 依赖库  ：只用自带的 Wire 库，直接读写 MPU6050 寄存器，不需要任何 IMU 第三方库
 *
 * 场景说明：
 *   把 MPU6050 固定在半导体载台（或演示用平台）上，测量台面相对水平面的倾角。
 *   倾角超过阈值并持续 300ms 判 FAIL（需要调平），回落到阈值以下 0.3° 才判 PASS。
 *   旋转编码器可调阈值（0.1°/档，1.0~10.0°，默认 5.0°）；
 *   短按按键把当前姿态记为水平基准；长按 1 秒恢复默认阈值并清除基准。
 *   没有按键时，也可以在阈值到达上限或下限后，继续同向旋转 10 档自动调零；
 *   自动调零只更新水平基准，不改变当前阈值，反向旋转后才允许再次触发。
 *
 * 硬件接线（MPU6050 模块 → ESP32-S2）：
 *   VCC → 3V3        GND → GND
 *   SDA → GPIO8      SCL → GPIO9
 *   AD0 → GND（器件地址 0x68，接 3V3 则为 0x69）
 *   INT → 不接（本程序采用轮询方式读取，不用中断）
 *
 * 硬件接线（EC11 旋转编码器 → ESP32-S2，模块由 3V3 供电）：
 *   +  → 3V3         GND → GND
 *   A  → GPIO16      B   → GPIO17
 *   S  → GPIO21（按压开关，INPUT_PULLUP，按下为 LOW）
 *   说明：GPIO18 是 ESP32-S2 mini 开发板板载 RGB 灯的引脚，所以按键改用 GPIO21，
 *         避免按键动作干扰指示灯，也避免与 B 部分要用到的 LED 抢引脚。
 *
 * 按键操作：
 *   短按并松开：把当前 roll/pitch 记为零点基准，之后输出相对基准的倾角
 *               （演示时先把台面放平，再按一下）；
 *   长按 1 秒  ：阈值恢复默认 5.0°，同时清除零点基准。
 *   超量程调零：阈值已在 10.0° 或 1.0° 时，继续朝同一方向转 10 档，
 *               自动把当前姿态取为水平基准；阈值保持不变。
 *
 * 硬件建议：EC11 是机械触点编码器，触点抖动很明显，建议在 A、B 与 GND 之间各并
 *           一只 100nF 电容做硬件消抖；编码器模块务必用 3V3 供电，不要接 5V
 *           （ESP32 的 GPIO 不耐 5V）。
 *
 * 串口输出：115200 波特率，约 50Hz，每行一条 CSV：
 *   t_ms,roll,pitch,tilt,status,thr
 *   t_ms  ：开机后经过的毫秒数
 *   roll  ：横滚角（度），相对水平基准
 *   pitch ：俯仰角（度），相对水平基准
 *   tilt  ：合成倾角（度）＝ acos(cos(roll)·cos(pitch))，即台面法线与重力的夹角
 *   status：PASS（已调平）/ FAIL（超差，需要调平）
 *   thr   ：当前报警阈值（度）
 *
 * 给 B（OLED）和 D（蜂鸣器/LED）的统一接口：
 *   本文件集中维护全局结构体 gTiltInfo，包含 roll、pitch、tilt、thr 和状态枚举。
 *   B、D 部分请直接读取 gTiltInfo 来显示或报警，不要自己再读传感器、再判一次阈值，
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

/* ===================== 1. I2C 引脚与总线参数 ===================== */
#define PIN_I2C_SDA       8          // SDA 接 GPIO8
#define PIN_I2C_SCL       9          // SCL 接 GPIO9
#define I2C_FREQ_HZ       400000UL   // 400kHz 快速模式

/* ===================== 2. MPU6050 器件配置 ===================== */

#define REG_SMPLRT_DIV    0x19       // 采样率分频
#define REG_CONFIG        0x1A       // 数字低通滤波 DLPF
#define REG_GYRO_CONFIG   0x1B       // 陀螺量程
#define REG_ACCEL_CONFIG  0x1C       // 加速度量程
#define REG_ACCEL_XOUT_H  0x3B       // 数据起始寄存器（加速度 X 高字节）
#define REG_PWR_MGMT_1    0x6B       // 电源管理 1
#define REG_WHO_AM_I      0x75       // 器件 ID，正常读到 0x68

#define MPU6050_ADDR_DEFAULT  0x68   // AD0 接地时的默认地址

// DLPF_CFG=3：陀螺约 42Hz、加速度约 44Hz，滤掉部分振动噪声
#define MPU_DLPF_CFG      3

// 开启 DLPF 后陀螺输出率为 1kHz，1000/(1+4)=200Hz，与主循环 5ms 对齐
#define MPU_SMPLRT_DIV    4

// 陀螺量程编号 FS_SEL：0=±250, 1=±500, 2=±1000, 3=±2000 °/s
#define MPU_GYRO_FS_SEL   1
// 加速度量程编号 AFS_SEL：0=±2g, 1=±4g, 2=±8g, 3=±16g
#define MPU_ACCEL_FS_SEL  0

// 各量程对应的 LSB 换算系数
const float GYRO_LSB_PER_DPS[4] = {131.0f, 65.5f, 32.8f, 16.4f};
const float ACCEL_LSB_PER_G[4]  = {16384.0f, 8192.0f, 4096.0f, 2048.0f};
const float RAD_TO_DEG_F        = 57.2957795131f;
const float DEG_TO_RAD_F        = 0.0174532925f;

/* ===================== 3. 解算与判定参数 ===================== */

#define LOOP_PERIOD_US       5000UL   // 主循环固定周期 5ms（200Hz）
#define CSV_EVERY_N_LOOPS    4        // 每 4 次循环打印一行 → 约 50Hz
#define MAX_DT_S             0.05f    // dt 异常时用标称周期替代

#define COMP_ALPHA           0.95f    // 陀螺权重；静置场景加速度权重取 0.05，收敛更快
#define ACC_NORM_G           1.0f     // 静止时加速度模长理论值
#define ACC_TRUST_BAND_G     0.25f    // 偏离 1g 超过该值，认为受到敲击/手碰等扰动
#define ACC_WEIGHT_MIN       0.001f   // 受扰动时保留极小加速度权重，几乎只信陀螺

#define CALIB_SAMPLES        2000     // 上电静止校准的陀螺采样组数
#define CALIB_INTERVAL_US    1000UL   // 每组间隔 1ms，总计约 2 秒

#define TILT_THR_DEFAULT     5.0f     // 默认报警阈值（度）
#define TILT_THR_MIN         1.0f     // 阈值下限（度）
#define TILT_THR_MAX         10.0f    // 阈值上限（度）
#define FAIL_HOLD_MS         300UL    // 持续超阈值 300ms 才判 FAIL
#define PASS_HYSTERESIS_DEG  0.3f     // 回落到 thr-0.3° 以下才回 PASS

/* ===================== 4. EC11 编码器与按键参数 ===================== */

#define PIN_ENC_A            16       // 编码器 A 相（方向相反时可与 B 相对调）
#define PIN_ENC_B            17       // 编码器 B 相
#define PIN_ENC_SW           21       // 按键；GPIO18 是 S2 mini 板载 RGB 灯，故不用

#define THR_STEP_PER_CLICK   0.1f     // 每个有效解码计数修改 0.1°
#define ENC_SW_DEBOUNCE_MS   30       // 按键消抖时间
#define ENC_SW_LONG_MS       1000UL   // 按住满 1 秒判定为长按
#define AUTO_ZERO_EXTRA_CLICKS 10     // 到限位后继续同向转这么多档，自动取水平基准

/* ===================== 5. 全局变量与对外接口 ===================== */

uint8_t mpuAddr = MPU6050_ADDR_DEFAULT;

float gyroBiasX = 0.0f;
float gyroBiasY = 0.0f;
float gyroBiasZ = 0.0f;

volatile int32_t encoderClicks = 0;   // 中断中累加的编码器计数
volatile uint8_t encLastState  = 0;   // 上次 A/B 状态，bit1=A、bit0=B

static int32_t encLastCount = 0;      // 主循环上次处理到的计数
static float   zeroRoll     = 0.0f;   // 短按或超量程自动调零记录的水平基准
static float   zeroPitch    = 0.0f;
static int32_t overRangeClicks = 0;   // 已在限位时，继续同向转动的累计档数
static bool    autoZeroLatched = false; // 自动调零后锁定，反向转动才重新允许触发

// B（OLED）和 D（蜂鸣器/LED）直接使用这个状态枚举
enum TiltStatus : uint8_t {
  TILT_STATUS_PASS = 0,
  TILT_STATUS_FAIL = 1
};

/* -----------------------------------------------------------------------------
 * 对外统一接口：roll/pitch/tilt/status 在 updateTiltInfo() 中更新，
 * thr 由编码器和按键逻辑维护。B、D 部分只读 gTiltInfo，
 * 不要各自再读传感器或重复判定阈值。
 * -------------------------------------------------------------------------- */
struct TiltInfo {
  float      roll;
  float      pitch;
  float      tilt;
  float      thr;
  TiltStatus status;
};

TiltInfo gTiltInfo = {0.0f, 0.0f, 0.0f, TILT_THR_DEFAULT, TILT_STATUS_PASS};

/* ===================== 6. MPU6050 底层寄存器读写 ===================== */

static void mpuWriteReg(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(mpuAddr);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

static uint8_t mpuReadReg(uint8_t reg) {
  Wire.beginTransmission(mpuAddr);
  Wire.write(reg);
  Wire.endTransmission(false);
  if (Wire.requestFrom((uint8_t)mpuAddr, (uint8_t)1) != 1) return 0;
  return (uint8_t)Wire.read();
}

// 从 0x3B 连续读 14 字节，保证各通道来自同一采样时刻
static bool mpuReadRaw(int16_t *ax, int16_t *ay, int16_t *az,
                       int16_t *gx, int16_t *gy, int16_t *gz) {
  Wire.beginTransmission(mpuAddr);
  Wire.write(REG_ACCEL_XOUT_H);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)mpuAddr, (uint8_t)14) != 14) return false;

  uint8_t b[14];
  for (uint8_t i = 0; i < 14; i++) b[i] = (uint8_t)Wire.read();

  *ax = (int16_t)(((uint16_t)b[0]  << 8) | b[1]);
  *ay = (int16_t)(((uint16_t)b[2]  << 8) | b[3]);
  *az = (int16_t)(((uint16_t)b[4]  << 8) | b[5]);
  // b[6]、b[7] 为芯片温度，本部分不使用
  *gx = (int16_t)(((uint16_t)b[8]  << 8) | b[9]);
  *gy = (int16_t)(((uint16_t)b[10] << 8) | b[11]);
  *gz = (int16_t)(((uint16_t)b[12] << 8) | b[13]);
  return true;
}

/* ===================== 7. I2C 总线扫描 ===================== */

static uint8_t scanI2C(void) {
  Serial.println("[I2C] 开始扫描总线...");
  uint8_t firstFound = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("[I2C] 发现设备: 0x%02X\n", addr);
      if (firstFound == 0) firstFound = addr;
    }
  }

  if (firstFound == 0) {
    Serial.println("[I2C] 未发现设备，请检查 VCC/GND/SDA(GPIO8)/SCL(GPIO9)");
  } else if (firstFound == MPU6050_ADDR_DEFAULT) {
    Serial.println("[I2C] 预期地址 0x68 已确认（AD0 接地）");
  }
  return firstFound;
}

/* ===================== 8. MPU6050 初始化 ===================== */

static void initMPU6050(void) {
  mpuWriteReg(REG_PWR_MGMT_1, 0x80);  // 软复位
  delay(100);
  mpuWriteReg(REG_PWR_MGMT_1, 0x01);  // 退出睡眠，时钟源选 X 轴陀螺 PLL
  delay(10);

  mpuWriteReg(REG_SMPLRT_DIV,   MPU_SMPLRT_DIV);
  mpuWriteReg(REG_CONFIG,       MPU_DLPF_CFG);
  mpuWriteReg(REG_GYRO_CONFIG,  (uint8_t)(MPU_GYRO_FS_SEL  << 3));  // ±500°/s
  mpuWriteReg(REG_ACCEL_CONFIG, (uint8_t)(MPU_ACCEL_FS_SEL << 3));  // ±2g
  delay(50);

  Serial.printf("[MPU6050] 初始化完成：采样率 200Hz，DLPF=%d，陀螺 ±%s°/s，加速度 ±%s g\n",
                MPU_DLPF_CFG,
                (MPU_GYRO_FS_SEL == 0) ? "250" : (MPU_GYRO_FS_SEL == 1) ? "500" :
                (MPU_GYRO_FS_SEL == 2) ? "1000" : "2000",
                (MPU_ACCEL_FS_SEL == 0) ? "2" : (MPU_ACCEL_FS_SEL == 1) ? "4" :
                (MPU_ACCEL_FS_SEL == 2) ? "8" : "16");
}

/* ===================== 9. 上电静止校准（陀螺零偏） ===================== */

static void calibrateGyro(void) {
  Serial.println("[校准] 请保持传感器完全静止，校准约 2 秒...");
  delay(1500);  // 留出时间让人松手、线缆停止晃动

  int64_t sumX = 0, sumY = 0, sumZ = 0;
  int goodCount = 0;
  int16_t ax, ay, az, gx, gy, gz;
  uint32_t t0 = micros();

  for (int i = 0; i < CALIB_SAMPLES; i++) {
    if (mpuReadRaw(&ax, &ay, &az, &gx, &gy, &gz)) {
      sumX += gx;
      sumY += gy;
      sumZ += gz;
      goodCount++;
    }
    while ((int32_t)(micros() - t0) <
           (int32_t)((uint32_t)(i + 1) * CALIB_INTERVAL_US)) {
      // 按绝对时刻等待，避免累计误差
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

  Serial.printf("[校准] 有效样本 %d/%d\n", goodCount, CALIB_SAMPLES);
  Serial.printf("[校准] 陀螺零偏（原始值）: X=%.1f Y=%.1f Z=%.1f\n",
                gyroBiasX, gyroBiasY, gyroBiasZ);
  Serial.printf("[校准] 陀螺零偏（物理量）: X=%.3f Y=%.3f Z=%.3f °/s\n",
                gyroBiasX / GYRO_LSB_PER_DPS[MPU_GYRO_FS_SEL],
                gyroBiasY / GYRO_LSB_PER_DPS[MPU_GYRO_FS_SEL],
                gyroBiasZ / GYRO_LSB_PER_DPS[MPU_GYRO_FS_SEL]);
}

/* ===================== 10. EC11 四状态查表解码 =====================
 * A、B 两相都挂 CHANGE 中断，把上次状态和本次状态拼成 4 位索引查表。
 * 合法的一步相邻跳变计 ±1；00→11 这类两相同时变化记 0，防止抖动计数。
 * 相比单边沿 ++，这种方法能区分方向，也不会把一次抖动重复算成多档。
 * ========================================================================== */

DRAM_ATTR static const int8_t ENC_TABLE[16] = {
  //                本次:  00   01   10   11
  /* 上次 00 */          0,  -1,   1,   0,
  /* 上次 01 */          1,   0,   0,  -1,
  /* 上次 10 */         -1,   0,   0,   1,
  /* 上次 11 */          0,   1,  -1,   0
};

static inline uint8_t encReadState(void) {
  return (uint8_t)((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B));
}

// 中断里只读引脚、查表和累加，绝不进行串口输出
static void IRAM_ATTR encoderISR(void) {
  uint8_t curr = encReadState();
  uint8_t idx  = (uint8_t)((encLastState << 2) | curr);
  encoderClicks = encoderClicks + ENC_TABLE[idx];
  encLastState = curr;
}

/* ===================== 11. 编码器调阈值与按键操作 ===================== */

// 每个有效计数调整 0.1°；到限位后停住，反向转动立即生效。
// 已经在限位时继续同向转 AUTO_ZERO_EXTRA_CLICKS 档，自动取当前姿态为水平基准。
static void handleEncoderThreshold(float rollNow, float pitchNow) {
  int32_t clicks = encoderClicks;
  if (clicks == encLastCount) return;

  int32_t delta = clicks - encLastCount;
  encLastCount  = clicks;

  float oldThr = gTiltInfo.thr;
  float thr = oldThr + (float)delta * THR_STEP_PER_CLICK;
  if (thr < TILT_THR_MIN) thr = TILT_THR_MIN;
  if (thr > TILT_THR_MAX) thr = TILT_THR_MAX;
  gTiltInfo.thr = thr;

  if (thr != oldThr) {
    Serial.printf("[编码器] 报警阈值 = %.1f°\n", gTiltInfo.thr);
  }

  // 只有“上一次已经在限位”才算继续超量程；刚从量程内转到限位不计数
  bool pushingUpper = (oldThr >= TILT_THR_MAX) && (delta > 0);
  bool pushingLower = (oldThr <= TILT_THR_MIN) && (delta < 0);

  if (pushingUpper || pushingLower) {
    if (!autoZeroLatched) {
      overRangeClicks += (delta > 0) ? delta : -delta;

      if (overRangeClicks >= AUTO_ZERO_EXTRA_CLICKS) {
        zeroRoll  = rollNow;
        zeroPitch = pitchNow;
        overRangeClicks = 0;
        autoZeroLatched = true;  // 防止持续同向旋转时反复调零
        Serial.printf("[自动调零] 超量程同向继续 %d 档，基准：roll=%.2f° pitch=%.2f°，阈值保持 %.1f°\n",
                      AUTO_ZERO_EXTRA_CLICKS, zeroRoll, zeroPitch, gTiltInfo.thr);
      }
    }
  } else {
    // 反向转动或离开限位后，重新计数并允许下一次自动调零
    overRangeClicks = 0;
    autoZeroLatched = false;
  }
}

// 短按并松开取水平基准；按住满 1 秒恢复默认阈值并清除基准
static void handleEncoderButton(uint32_t nowMs, float rollNow, float pitchNow) {
  static uint8_t  stableState  = HIGH;
  static uint8_t  lastRawState = HIGH;
  static uint32_t lastChangeMs = 0;
  static uint32_t pressStartMs = 0;
  static bool     longFired    = false;

  uint8_t raw = digitalRead(PIN_ENC_SW);

  if (raw != lastRawState) {
    lastRawState = raw;
    lastChangeMs = nowMs;
  }

  if (raw != stableState) {
    if ((uint32_t)(nowMs - lastChangeMs) < ENC_SW_DEBOUNCE_MS) return;
    stableState = raw;

    if (stableState == LOW) {
      pressStartMs = lastChangeMs;
      longFired    = false;
      return;
    }

    // 确认松开且此前未触发长按，才算一次短按
    if (!longFired) {
      zeroRoll  = rollNow;
      zeroPitch = pitchNow;
      Serial.printf("[按键] 已取水平基准：roll=%.2f° pitch=%.2f°\n",
                    zeroRoll, zeroPitch);
    }
    longFired = false;
    return;
  }

  // 持续按住满 1 秒，只触发一次
  if ((stableState == LOW) && !longFired &&
      ((uint32_t)(nowMs - pressStartMs) >= ENC_SW_LONG_MS)) {
    longFired = true;

    zeroRoll      = 0.0f;
    zeroPitch     = 0.0f;
    gTiltInfo.thr = TILT_THR_DEFAULT;

    noInterrupts();
    encoderClicks = 0;
    encLastState  = encReadState();
    interrupts();
    encLastCount = 0;
    overRangeClicks = 0;
    autoZeroLatched = false;

    Serial.printf("[按键] 长按：阈值恢复 %.1f°，水平基准已清除\n",
                  TILT_THR_DEFAULT);
  }
}

/* ===================== 12. 合成倾角与 PASS/FAIL 判定 =====================
 * 这是 gTiltInfo 的唯一更新点，B（OLED）和 D（蜂鸣器/LED）只读结果。
 * PASS→FAIL：tilt > thr 持续 300ms；FAIL→PASS：tilt < thr-0.3°。
 * ========================================================================== */
static void updateTiltInfo(float rollDeg, float pitchDeg, uint32_t nowMs) {
  static uint32_t overSinceMs     = 0;
  static bool     overTimerActive = false;

  gTiltInfo.roll  = rollDeg;
  gTiltInfo.pitch = pitchDeg;

  // 精确合成倾角；小角度时可近似 sqrt(roll²+pitch²)，这里使用 acos 精确式
  float cosTilt = cosf(rollDeg * DEG_TO_RAD_F) * cosf(pitchDeg * DEG_TO_RAD_F);
  if (cosTilt >  1.0f) cosTilt =  1.0f;
  if (cosTilt < -1.0f) cosTilt = -1.0f;
  gTiltInfo.tilt = acosf(cosTilt) * RAD_TO_DEG_F;

  switch (gTiltInfo.status) {
    case TILT_STATUS_PASS:
      if (gTiltInfo.tilt > gTiltInfo.thr) {
        if (!overTimerActive) {
          overTimerActive = true;
          overSinceMs     = nowMs;
        } else if ((uint32_t)(nowMs - overSinceMs) >= FAIL_HOLD_MS) {
          gTiltInfo.status = TILT_STATUS_FAIL;
          overTimerActive  = false;
        }
      } else {
        overTimerActive = false;  // 中途回落，重新计时
      }
      break;

    case TILT_STATUS_FAIL:
      if (gTiltInfo.tilt < (gTiltInfo.thr - PASS_HYSTERESIS_DEG)) {
        gTiltInfo.status = TILT_STATUS_PASS;
      }
      break;
  }
}

/* ===================== 13. 初始化流程 ===================== */

void setup() {
  Serial.begin(115200);
  delay(300);  // 不用 while(!Serial)，避免 USB 未连接时卡死

  Serial.println();
  Serial.println("=== 半导体载台调平演示（A 部分：传感器与固件）===");
  Serial.println("使用说明：");
  Serial.println("  1) 台面放平后短按并松开编码器 → 取当前姿态为水平基准；");
  Serial.println("  2) 旋转编码器 → 调阈值（0.1°/档，1.0~10.0°，默认 5.0°）；");
  Serial.println("  3) 长按 1 秒 → 阈值恢复 5.0° 并清除水平基准。");
  Serial.println("  4) 无按键调零：阈值到限位后继续同向转 10 档，自动取当前姿态为基准；");

  // 1) 初始化 EC11：A/B 双相 CHANGE 中断，按键使用 GPIO21
  pinMode(PIN_ENC_A,  INPUT_PULLUP);
  pinMode(PIN_ENC_B,  INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);
  encLastState = encReadState();
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), encoderISR, CHANGE);

  Serial.printf("[编码器] A=GPIO%d B=GPIO%d S=GPIO%d 就绪，按键初始状态: %s\n",
                PIN_ENC_A, PIN_ENC_B, PIN_ENC_SW,
                (digitalRead(PIN_ENC_SW) == LOW) ? "按下" : "松开");
  if (digitalRead(PIN_ENC_SW) == LOW) {
    Serial.println("[警告] 上电时 SW=0。若未按住按键，请检查 S 接线或开关是否短路。");
  }

  // 2) 启动 I2C：SDA=GPIO8、SCL=GPIO9、400kHz
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(I2C_FREQ_HZ);
  delay(10);

  // 3) 扫描总线并确认 MPU6050 在线
  uint8_t found = scanI2C();
  if (found == 0) {
    while (true) {
      Serial.println("[错误] 未找到 MPU6050，程序停止。请检查接线后按 RST 重启。");
      delay(3000);
    }
  }
  mpuAddr = found;
  if (mpuAddr != MPU6050_ADDR_DEFAULT) {
    Serial.printf("[提示] 器件地址为 0x%02X，程序已自动适配\n", mpuAddr);
  }

  // 4) 读取器件 ID
  uint8_t who = mpuReadReg(REG_WHO_AM_I);
  Serial.printf("[MPU6050] WHO_AM_I = 0x%02X（正常为 0x68）\n", who);
  if (who != 0x68) {
    Serial.println("[提示] WHO_AM_I 非 0x68，可能是兼容芯片，程序将继续运行");
  }

  // 5) 配置寄存器
  initMPU6050();

  // 6) 静止校准陀螺零偏
  calibrateGyro();

  // 7) 输出 CSV 表头
  Serial.printf("[判定] 默认阈值 %.1f°，持续超阈值 %lu ms 才判 FAIL\n",
                gTiltInfo.thr, (unsigned long)FAIL_HOLD_MS);
  Serial.println("t_ms,roll,pitch,tilt,status,thr");
}

/* ===================== 14. 主循环：采样 → 解算 → 判定 → 输出 ===================== */

void loop() {
  static uint32_t nextTick   = micros();
  static uint32_t lastMicros = micros();
  static uint32_t loopCount  = 0;

  static float rollFused   = 0.0f;
  static float pitchFused  = 0.0f;
  static bool  firstSample = true;

  // ---------- 1) 读取 14 字节原始数据 ----------
  int16_t rawAx, rawAy, rawAz, rawGx, rawGy, rawGz;
  if (!mpuReadRaw(&rawAx, &rawAy, &rawAz, &rawGx, &rawGy, &rawGz)) {
    nextTick += LOOP_PERIOD_US;
    while ((int32_t)(micros() - nextTick) < 0) { }
    return;
  }
  (void)rawGz;  // 调平不需要 yaw，Z 轴陀螺不参与解算

  // ---------- 2) 实测 dt 并做异常保护 ----------
  uint32_t nowUs = micros();
  float dt = (float)(nowUs - lastMicros) * 1e-6f;
  lastMicros = nowUs;
  if (dt <= 0.0f || dt > MAX_DT_S) dt = (float)LOOP_PERIOD_US * 1e-6f;

  // ---------- 3) 原始值换算成物理量 ----------
  float ax = (float)rawAx / ACCEL_LSB_PER_G[MPU_ACCEL_FS_SEL];
  float ay = (float)rawAy / ACCEL_LSB_PER_G[MPU_ACCEL_FS_SEL];
  float az = (float)rawAz / ACCEL_LSB_PER_G[MPU_ACCEL_FS_SEL];
  float gx = ((float)rawGx - gyroBiasX) / GYRO_LSB_PER_DPS[MPU_GYRO_FS_SEL];
  float gy = ((float)rawGy - gyroBiasY) / GYRO_LSB_PER_DPS[MPU_GYRO_FS_SEL];

  // ---------- 4) 由重力分量计算加速度计绝对角 ----------
  float rollAcc  = atan2f(ay, az) * RAD_TO_DEG_F;
  float pitchAcc = atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD_TO_DEG_F;

  // ---------- 5) 判断加速度是否受到敲击/手碰等扰动 ----------
  float aNorm = sqrtf(ax * ax + ay * ay + az * az);
  float wAcc  = 1.0f - COMP_ALPHA;  // 正常时加速度权重 0.05
  if (fabsf(aNorm - ACC_NORM_G) > ACC_TRUST_BAND_G) {
    wAcc = ACC_WEIGHT_MIN;          // 受扰动时几乎只信陀螺
  }
  float alphaEff = 1.0f - wAcc;

  // ---------- 6) 互补滤波 ----------
  if (firstSample) {
    rollFused   = rollAcc;
    pitchFused  = pitchAcc;
    firstSample = false;
  }
  rollFused  = alphaEff * (rollFused  + gx * dt) + wAcc * rollAcc;
  pitchFused = alphaEff * (pitchFused + gy * dt) + wAcc * pitchAcc;

  // ---------- 7) 编码器按键与阈值 ----------
  uint32_t nowMs = millis();
  handleEncoderButton(nowMs, rollFused, pitchFused);
  handleEncoderThreshold(rollFused, pitchFused);

  // ---------- 8) 相对基准的倾角与判定（唯一更新点） ----------
  updateTiltInfo(rollFused - zeroRoll, pitchFused - zeroPitch, nowMs);

  // ---------- 9) CSV 输出，约 50Hz ----------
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

  // ---------- 10) 固定 5ms 周期等待 ----------
  nextTick += LOOP_PERIOD_US;
  if ((int32_t)(micros() - nextTick) > (int32_t)LOOP_PERIOD_US) {
    nextTick = micros();  // 严重超时时重新对齐，不追赶旧周期
  }
  while ((int32_t)(micros() - nextTick) < 0) { }
}
