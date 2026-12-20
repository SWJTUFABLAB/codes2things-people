/* =============================================================================
 * EC11 独立测试：调平工程的阈值调整、短按归零、长按恢复
 * 开发板：ESP32S2 Dev Module
 * 串口  ：115200 波特率，与主程序相同；不读取 MPU6050，不使用第三方库
 *
 * 接线（与调平主程序一致）：
 *   EC11 +   → 3V3
 *   EC11 GND → GND
 *   EC11 A   → GPIO16
 *   EC11 B   → GPIO17
 *   EC11 S   → GPIO21（INPUT_PULLUP，按下为 LOW）
 * 注意：GPIO18 是 ESP32-S2 mini 的板载 RGB 灯，本测试不使用它。
 * 模块必须使用 3V3，不要使用 5V。
 *
 * 为什么使用模拟角度：
 *   本程序只验证编码器，不验证姿态解算。固定 roll=2.40°、pitch=-1.20°，
 *   短按后应变成 roll=0.00°、pitch=0.00°、tilt=0.00°，这样可以明确检查
 *   “取水平基准”的逻辑是否正确，而不受 MPU6050 接线和姿态数据影响。
 *
 * 测试项目与预期：
 *   1. 旋转编码器：thr 按 0.5°/解码计数变化，范围限制在 1.0~10.0°。
 *      dThr 表示最近一次实际阈值变化；到限位后继续旋转应显示 dThr=+0.0。
 *   2. 短按并松开：输出 [SHORT_ZERO]，roll/pitch/tilt 应全部归零。
 *   3. 长按 1 秒：输出 [LONG_RESET]，thr 恢复 5.0°，零点清除，
 *      roll/pitch 恢复为模拟值 2.40°/-1.20°，tilt 约为 2.68°。
 *   4. 每秒输出 [IDLE]，用于观察静止电平和确认程序仍在运行。
 *
 * 关于“每个机械档位的精度”：
 *   clicks 是四状态解码计数。有些 EC11 每经过一个机械档位会累计 4 个 clicks，
 *   此时按主程序的 0.5°/click 计算，thr 会变化 2.0°，而不是 0.5°。
 *   本测试把 clicks 和 dThr 同时打印，就是为了确认你的编码器属于哪种情况。
 *
 * 原始信号诊断：
 *   - 旋转时 ISR、edgeA、edgeB 都不增加：优先检查接线、供电和公共 GND。
 *   - 只有 edgeA 或只有 edgeB 增加：另一相接线/触点有问题。
 *   - invalid 持续增加：出现两相同时跳变，检查是否短接、接错或信号异常。
 *   - clicks 能变化且 thr 能变化：说明编码器输入和阈值逻辑均已工作。
 * ========================================================================== */

/* ===================== 1. 测试参数（与调平主程序保持一致） ===================== */

#define PIN_ENC_A            16
#define PIN_ENC_B            17
#define PIN_ENC_SW           21       // GPIO18 是板载 RGB 灯，按键使用 GPIO21

#define THR_STEP_PER_CLICK   0.5f     // 每个四状态解码计数对应的阈值变化
#define TILT_THR_DEFAULT     5.0f
#define TILT_THR_MIN         1.0f
#define TILT_THR_MAX         10.0f

#define ENC_SW_DEBOUNCE_MS   30
#define ENC_SW_LONG_MS       1000UL
#define HEARTBEAT_MS         1000UL

// 固定模拟倾角，仅用于验证短按取基准、长按清基准；可按需改成其他测试值
#define DEMO_ROLL_DEG        2.40f
#define DEMO_PITCH_DEG      (-1.20f)

const float RAD_TO_DEG_F = 57.2957795131f;
const float DEG_TO_RAD_F = 0.0174532925f;

/* ===================== 2. 编码器与测试状态 ===================== */

volatile int32_t  encoderClicks = 0;  // 四状态查表累计计数
volatile uint8_t  encLastState  = 0;  // 上次 A/B 状态，bit1=A、bit0=B
volatile uint32_t isrCalls      = 0;  // 中断总进入次数
volatile uint32_t edgeA         = 0;  // A 相变化次数
volatile uint32_t edgeB         = 0;  // B 相变化次数
volatile uint32_t invalidJumps  = 0;  // 非法状态跳变次数

static int32_t encLastCount = 0;      // 阈值逻辑上次处理到的计数

static float alarmThr     = TILT_THR_DEFAULT;  // 当前报警阈值
static float lastThrDelta = 0.0f;              // 最近一次阈值实际变化量
static float zeroRoll     = 0.0f;              // 短按记录的水平基准
static float zeroPitch    = 0.0f;

/* ===================== 3. 四状态查表解码（逻辑与主程序相同） ===================== */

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

// A、B 都挂 CHANGE 中断；中断里只读引脚和计数，不做串口输出
static void IRAM_ATTR encoderISR(void) {
  uint8_t prev = encLastState;
  uint8_t curr = encReadState();
  uint8_t changed = prev ^ curr;

  isrCalls++;
  if (changed & 0x02) edgeA++;
  if (changed & 0x01) edgeB++;

  int8_t delta = ENC_TABLE[(uint8_t)((prev << 2) | curr)];
  encoderClicks += delta;

  if ((curr != prev) && (delta == 0)) invalidJumps++;
  encLastState = curr;
}

/* ===================== 4. 阈值调整：0.5°/click，限制 1.0~10.0° ===================== */

// 返回 true 表示读到了新的编码器计数；到限位时也返回 true，便于观察 dThr=0
static bool handleEncoderThreshold(void) {
  int32_t clicks = encoderClicks;
  if (clicks == encLastCount) return false;

  int32_t delta = clicks - encLastCount;
  encLastCount  = clicks;

  float oldThr = alarmThr;
  float newThr = oldThr + (float)delta * THR_STEP_PER_CLICK;
  if (newThr < TILT_THR_MIN) newThr = TILT_THR_MIN;
  if (newThr > TILT_THR_MAX) newThr = TILT_THR_MAX;

  alarmThr     = newThr;
  lastThrDelta = newThr - oldThr;   // 被限位截住时为 0，能直观看出已到达边界
  return true;
}

/* ===================== 5. 按键：短按归零，长按恢复默认 ===================== */

enum ButtonEvent : uint8_t {
  BUTTON_NONE = 0,
  BUTTON_SHORT_ZERO,
  BUTTON_LONG_RESET
};

// 返回类型用 uint8_t 而不是自定义枚举，避免 Arduino 自动生成函数前置声明时，
// 把声明放到 ButtonEvent 定义之前而报 "does not name a type"
static uint8_t handleEncoderButton(uint32_t nowMs) {
  static uint8_t  stableState  = HIGH;
  static uint8_t  lastRawState = HIGH;
  static uint32_t lastChangeMs = 0;
  static uint32_t pressStartMs = 0;
  static bool     longFired    = false;

  uint8_t raw = digitalRead(PIN_ENC_SW);

  // 电平变化后必须连续稳定 30ms 才认可，避免机械抖动造成多次触发
  if (raw != lastRawState) {
    lastRawState = raw;
    lastChangeMs = nowMs;
  }

  if (raw != stableState) {
    if ((uint32_t)(nowMs - lastChangeMs) < ENC_SW_DEBOUNCE_MS) {
      return BUTTON_NONE;
    }
    stableState = raw;

    if (stableState == LOW) {
      // 确认按下：先计时，松开时才能区分短按和长按
      pressStartMs = lastChangeMs;
      longFired    = false;
      return BUTTON_NONE;
    }

    // 确认松开：没有触发长按才算短按，取当前模拟角度作为水平基准
    if (!longFired) {
      zeroRoll  = DEMO_ROLL_DEG;
      zeroPitch = DEMO_PITCH_DEG;
      return BUTTON_SHORT_ZERO;
    }

    longFired = false;
    return BUTTON_NONE;
  }

  // 持续按住满 1 秒：只触发一次，恢复阈值并清除水平基准
  if ((stableState == LOW) && !longFired &&
      ((uint32_t)(nowMs - pressStartMs) >= ENC_SW_LONG_MS)) {
    longFired = true;

    float oldThr = alarmThr;
    alarmThr     = TILT_THR_DEFAULT;
    lastThrDelta = alarmThr - oldThr;
    zeroRoll     = 0.0f;
    zeroPitch    = 0.0f;

    noInterrupts();
    encoderClicks = 0;
    encLastState  = encReadState();  // 同步当前相位，避免清零后沿用旧状态
    interrupts();
    encLastCount = 0;

    return BUTTON_LONG_RESET;
  }

  return BUTTON_NONE;
}

/* ===================== 6. 状态输出 ===================== */

static void printStatus(const char *tag) {
  // 一次性快照中断共享变量，避免同一行里的数据互相不对应
  noInterrupts();
  int32_t  clicks  = encoderClicks;
  uint32_t calls   = isrCalls;
  uint32_t countA  = edgeA;
  uint32_t countB  = edgeB;
  uint32_t invalid = invalidJumps;
  interrupts();

  uint8_t state = encReadState();
  uint8_t sw    = digitalRead(PIN_ENC_SW);

  // 模拟角度减去水平基准；短按后这三项应全部变成 0
  float roll  = DEMO_ROLL_DEG  - zeroRoll;
  float pitch = DEMO_PITCH_DEG - zeroPitch;

  float cosTilt = cosf(roll * DEG_TO_RAD_F) * cosf(pitch * DEG_TO_RAD_F);
  if (cosTilt >  1.0f) cosTilt =  1.0f;
  if (cosTilt < -1.0f) cosTilt = -1.0f;
  float tilt = acosf(cosTilt) * RAD_TO_DEG_F;

  Serial.printf("[%s] t=%lu A=%d B=%d SW=%d ISR=%lu edgeA=%lu edgeB=%lu "
                "clicks=%ld invalid=%lu thr=%.1f dThr=%+.1f "
                "zeroR=%.2f zeroP=%.2f roll=%.2f pitch=%.2f tilt=%.2f\n",
                tag,
                (unsigned long)millis(),
                (state >> 1) & 1,
                state & 1,
                sw,
                (unsigned long)calls,
                (unsigned long)countA,
                (unsigned long)countB,
                (long)clicks,
                (unsigned long)invalid,
                alarmThr,
                lastThrDelta,
                zeroRoll,
                zeroPitch,
                roll,
                pitch,
                tilt);
}

/* ===================== 7. 初始化 ===================== */

void setup() {
  Serial.begin(115200);
  delay(500);  // 给 USB 串口监视器留出打开时间，不等待 while(!Serial)

  Serial.println();
  Serial.println("=== EC11 调平功能独立测试：A=GPIO16 B=GPIO17 S=GPIO21，115200 ===");
  Serial.println("本测试不读 MPU6050，固定模拟 roll=2.40°、pitch=-1.20°。");
  Serial.println("旋转：thr 以 0.5°/click 调整，范围 1.0~10.0°。");
  Serial.println("短按并松开：roll/pitch/tilt 应归零；长按 1 秒：thr=5.0 并清除基准。");
  Serial.println("请同时观察 clicks：若一个机械档位变化 4，thr 会相应变化 2.0°。");

  pinMode(PIN_ENC_A,  INPUT_PULLUP);
  pinMode(PIN_ENC_B,  INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);

  encLastState = encReadState();
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), encoderISR, CHANGE);

  printStatus("BOOT");
}

/* ===================== 8. 主循环 ===================== */

void loop() {
  static uint8_t  lastState       = 0xFF;
  static uint8_t  lastSw          = HIGH;
  static int32_t  lastShownClicks = 0;
  static uint32_t lastHeartbeat   = 0;

  uint32_t nowMs = millis();

  uint8_t buttonEvent = handleEncoderButton(nowMs);
  bool encoderMoved       = handleEncoderThreshold();

  uint8_t state = encReadState();
  uint8_t sw    = digitalRead(PIN_ENC_SW);

  noInterrupts();
  int32_t clicks = encoderClicks;
  interrupts();

  // 用不同的标签区分短按、长按、阈值变化和原始电平变化
  if (buttonEvent == BUTTON_SHORT_ZERO) {
    printStatus("SHORT_ZERO");
  } else if (buttonEvent == BUTTON_LONG_RESET) {
    printStatus("LONG_RESET");
  } else if (encoderMoved) {
    printStatus("THR");
  } else if ((state != lastState) || (sw != lastSw) ||
             (clicks != lastShownClicks)) {
    printStatus("CHANGE");
  }

  // 没有操作时也能看到当前电平、阈值和零点状态
  if ((uint32_t)(nowMs - lastHeartbeat) >= HEARTBEAT_MS) {
    printStatus("IDLE");
    lastHeartbeat = nowMs;
  }

  lastState       = state;
  lastSw          = sw;
  lastShownClicks = clicks;

  delay(1);  // 显示与按键约 1ms 检查一次；编码器计数由 GPIO 中断完成
}
