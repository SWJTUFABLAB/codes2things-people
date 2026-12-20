/* =============================================================================
 * EC11 调平功能独立测试（修正版）
 * 功能：旋转调阈值、短按取水平基准、长按 1 秒恢复默认
 * 开发板：ESP32S2 Dev Module；串口：115200；不读取 MPU6050
 *
 * 接线：
 *   EC11 +   → 3V3        EC11 GND → GND
 *   EC11 A   → GPIO16     EC11 B   → GPIO17
 *   EC11 S   → GPIO21（INPUT_PULLUP，按下为 LOW）
 * GPIO18 是 ESP32-S2 mini 的板载 RGB 灯，本测试不使用。
 *
 * 本测试用固定的 roll=2.40°、pitch=-1.20° 模拟台面倾角：
 *   - 短按并松开：roll/pitch/tilt 应全部归零；
 *   - 长按 1 秒：thr 恢复 5.0°，基准清除，模拟倾角重新显示；
 *   - 旋转：thr 按 0.1°/解码计数变化，限制在 1.0~10.0°；
 *   - 自动调零：已经在上下限位时继续同向转 10 档，输出 [AUTO_ZERO]，
 *     模拟 roll/pitch/tilt 归零，阈值保持不变；反向旋转后重新允许触发。
 *
 * 当前编码器已实测：一个机械档位对应 ±1 个 click，因此阈值每档变化 ±0.1°。
 * 观察 clicks、dThr、edgeA、edgeB，可以同时检查档位精度和两相信号是否正常。
 * ========================================================================== */

/* ===================== 1. 参数 ===================== */

#define PIN_ENC_A            16
#define PIN_ENC_B            17
#define PIN_ENC_SW           21

#define THR_STEP_PER_CLICK   0.1f
#define TILT_THR_DEFAULT     5.0f
#define TILT_THR_MIN         1.0f
#define TILT_THR_MAX         10.0f

#define ENC_SW_DEBOUNCE_MS   30
#define ENC_SW_LONG_MS       1000UL
#define AUTO_ZERO_EXTRA_CLICKS 10
#define HEARTBEAT_MS         1000UL

#define DEMO_ROLL_DEG        2.40f
#define DEMO_PITCH_DEG      (-1.20f)

// 按键事件用普通整数常量，函数签名也只使用标准类型，
// 避免 Arduino 自动生成前置声明时出现自定义类型未定义的问题
#define BUTTON_NONE          0
#define BUTTON_SHORT_ZERO    1
#define BUTTON_LONG_RESET    2

const float RAD_TO_DEG_F = 57.2957795131f;
const float DEG_TO_RAD_F = 0.0174532925f;

/* ===================== 2. 全局状态 ===================== */

volatile int32_t  encoderClicks = 0;
volatile uint8_t  encLastState  = 0;
volatile uint32_t isrCalls      = 0;
volatile uint32_t edgeA         = 0;
volatile uint32_t edgeB         = 0;
volatile uint32_t invalidJumps  = 0;

static int32_t encLastCount = 0;

static float alarmThr     = TILT_THR_DEFAULT;
static float lastThrDelta = 0.0f;
static float zeroRoll     = 0.0f;
static float zeroPitch    = 0.0f;
static int32_t overRangeClicks = 0;
static bool autoZeroLatched = false;
static bool autoZeroEvent   = false;

/* ===================== 3. 四状态查表解码 ===================== */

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

// A、B 两相都使用 CHANGE 中断；中断里不做串口输出
static void IRAM_ATTR encoderISR(void) {
  uint8_t prev    = encLastState;
  uint8_t curr    = encReadState();
  uint8_t changed = prev ^ curr;

  // 使用加法赋值，避免新版 C++ 对 volatile++ 给出弃用警告
  isrCalls = isrCalls + 1;
  if (changed & 0x02) edgeA = edgeA + 1;
  if (changed & 0x01) edgeB = edgeB + 1;

  int8_t delta = ENC_TABLE[(uint8_t)((prev << 2) | curr)];
  encoderClicks = encoderClicks + delta;

  if ((curr != prev) && (delta == 0)) {
    invalidJumps = invalidJumps + 1;
  }
  encLastState = curr;
}

/* ===================== 4. 编码器调整阈值 ===================== */

// 到限位后继续同向转 10 档，自动取模拟角度为水平基准，阈值保持不变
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
  lastThrDelta = newThr - oldThr;  // 到限位后继续旋转，实际变化量为 0

  bool pushingUpper = (oldThr >= TILT_THR_MAX) && (delta > 0);
  bool pushingLower = (oldThr <= TILT_THR_MIN) && (delta < 0);

  if (pushingUpper || pushingLower) {
    if (!autoZeroLatched) {
      overRangeClicks += (delta > 0) ? delta : -delta;

      if (overRangeClicks >= AUTO_ZERO_EXTRA_CLICKS) {
        zeroRoll  = DEMO_ROLL_DEG;
        zeroPitch = DEMO_PITCH_DEG;
        overRangeClicks = 0;
        autoZeroLatched = true;
        autoZeroEvent   = true;
      }
    }
  } else {
    // 反向或离开限位后重新计数，并允许下一次自动调零
    overRangeClicks = 0;
    autoZeroLatched = false;
  }

  return true;
}

/* ===================== 5. 短按归零与长按恢复 ===================== */

static uint8_t handleEncoderButton(uint32_t nowMs) {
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
    // 电平必须连续稳定 30ms 才认可，滤掉按键机械抖动
    if ((uint32_t)(nowMs - lastChangeMs) < ENC_SW_DEBOUNCE_MS) {
      return BUTTON_NONE;
    }
    stableState = raw;

    if (stableState == LOW) {
      pressStartMs = lastChangeMs;
      longFired    = false;
      return BUTTON_NONE;
    }

    // 松开时仍未触发长按，才作为一次短按
    if (!longFired) {
      zeroRoll  = DEMO_ROLL_DEG;
      zeroPitch = DEMO_PITCH_DEG;
      return BUTTON_SHORT_ZERO;
    }

    longFired = false;
    return BUTTON_NONE;
  }

  // 持续按住满 1 秒，只触发一次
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
    encLastState  = encReadState();
    interrupts();
    encLastCount = 0;
    overRangeClicks = 0;
    autoZeroLatched = false;
    autoZeroEvent   = false;

    return BUTTON_LONG_RESET;
  }

  return BUTTON_NONE;
}

/* ===================== 6. 串口状态输出 ===================== */

static void printStatus(const char *tag) {
  noInterrupts();
  int32_t  clicks  = encoderClicks;
  uint32_t calls   = isrCalls;
  uint32_t countA  = edgeA;
  uint32_t countB  = edgeB;
  uint32_t invalid = invalidJumps;
  interrupts();

  uint8_t state = encReadState();
  uint8_t sw    = digitalRead(PIN_ENC_SW);

  float roll  = DEMO_ROLL_DEG  - zeroRoll;
  float pitch = DEMO_PITCH_DEG - zeroPitch;

  float cosTilt = cosf(roll * DEG_TO_RAD_F) * cosf(pitch * DEG_TO_RAD_F);
  if (cosTilt >  1.0f) cosTilt =  1.0f;
  if (cosTilt < -1.0f) cosTilt = -1.0f;
  float tilt = acosf(cosTilt) * RAD_TO_DEG_F;

  Serial.printf("[%s] t=%lu A=%d B=%d SW=%d ISR=%lu edgeA=%lu edgeB=%lu "
                "clicks=%ld invalid=%lu thr=%.1f dThr=%+.1f over=%ld "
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
                (long)overRangeClicks,
                zeroRoll,
                zeroPitch,
                roll,
                pitch,
                tilt);
}

/* ===================== 7. 初始化 ===================== */

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("=== EC11 调平功能测试（修正版）：A=16 B=17 S=21，115200 ===");
  Serial.println("模拟角度：roll=2.40°、pitch=-1.20°，不读取 MPU6050。");
  Serial.println("旋转：阈值每档变化 0.1°；短按松开归零；长按 1 秒恢复 thr=5.0 并清基准。");
  Serial.println("自动调零：阈值到限位后继续同向转 10 档，输出 [AUTO_ZERO]；over 显示累计档数。");
  Serial.println("无操作时每秒输出 [IDLE]。");

  pinMode(PIN_ENC_A,  INPUT_PULLUP);
  pinMode(PIN_ENC_B,  INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);

  // 未按时 SW 应由内部上拉保持 HIGH；若上电就是 LOW，优先检查接线或开关短路
  if (digitalRead(PIN_ENC_SW) == LOW) {
    Serial.println("[警告] 上电时 SW=0。若未按住按键，请检查 S 接线或开关是否短路。");
  }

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
  bool encoderMoved   = handleEncoderThreshold();

  uint8_t state = encReadState();
  uint8_t sw    = digitalRead(PIN_ENC_SW);

  noInterrupts();
  int32_t clicks = encoderClicks;
  interrupts();

  if (autoZeroEvent) {
    autoZeroEvent = false;
    printStatus("AUTO_ZERO");
  } else if (buttonEvent == BUTTON_SHORT_ZERO) {
    printStatus("SHORT_ZERO");
  } else if (buttonEvent == BUTTON_LONG_RESET) {
    printStatus("LONG_RESET");
  } else if (encoderMoved) {
    printStatus("THR");
  } else if ((state != lastState) || (sw != lastSw) ||
             (clicks != lastShownClicks)) {
    printStatus("CHANGE");
  }

  if ((uint32_t)(nowMs - lastHeartbeat) >= HEARTBEAT_MS) {
    printStatus("IDLE");
    lastHeartbeat = nowMs;
  }

  lastState       = state;
  lastSw          = sw;
  lastShownClicks = clicks;

  delay(1);
}
