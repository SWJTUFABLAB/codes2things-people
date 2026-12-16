// ============================================================
//  motion.cpp —— 步进运动内核实现
//  参考思路: 定时器中断里"一步一算"，用 sqrt(2*a*d) 得到
//  剩余距离允许的最高速度，天然形成梯形曲线。
// ============================================================
#include "motion.h"
#include "config.h"
#include <math.h>

namespace {
hw_timer_t*     tim      = nullptr;

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
// 3.x 合并了 2.x 的 timerAlarmWrite / timerAlarmEnable，这里做同名垫片，
// 让下面的运动代码不用改。
static inline void timerAlarmWrite(hw_timer_t* t, uint64_t us, bool ar) {
  timerAlarm(t, us, ar, 0);
}
static inline void timerAlarmEnable(hw_timer_t*) {}
#endif
volatile int32_t g_pos   = 0;
volatile int32_t g_target= 0;
volatile float   g_v     = 0;        // 速率绝对值 steps/s
volatile int8_t  g_dir   = 1;        // 当前实际运动方向
volatile float   g_vmax  = MAX_RATE;
volatile float   g_acc   = ACCEL_DEF;
volatile float   g_vcmd  = 0;        // 速度模式目标（带符号）
volatile uint8_t g_mode  = 0;        // 0 停  1 位置  2 速度
volatile bool    g_en    = false;

const uint32_t IDLE_TICK_US = 1000000UL;

inline uint32_t usFor(float v) {
  if (v < MIN_RATE) v = MIN_RATE;
  return (uint32_t)(1000000.0f / v);
}

inline void pulse() {
  digitalWrite(PIN_STEP, HIGH);
  delayMicroseconds(2);          // DRV8825 最小脉宽 1.9us
  digitalWrite(PIN_STEP, LOW);
}

void IRAM_ATTR onTimer() {
  timerWrite(tim, 0);            // 从这一刻重新计时，保证周期准确

  if (g_mode == 0) {
    timerAlarmWrite(tim, IDLE_TICK_US, true);
    return;
  }

  float dt = 1.0f / fmaxf(g_v, 1.0f);

  // ---------------- 速度模式 ----------------
  if (g_mode == 2) {
    if (g_vcmd == 0.0f) {
      // 平滑刹车
      g_v -= g_acc * dt;
      if (g_v <= MIN_RATE) {
        g_v = 0;
        g_mode = 0;
        timerAlarmWrite(tim, IDLE_TICK_US, true);
        return;
      }
    } else {
      int8_t nd = (g_vcmd > 0) ? 1 : -1;
      float tgt = fabsf(g_vcmd);
      if (tgt < MIN_RATE) tgt = MIN_RATE;

      // 需要反向: 先减到 0，本 tick 不出脉冲
      if (g_v > MIN_RATE && g_dir != nd) {
        g_v -= g_acc * 2.0f * dt;
        if (g_v < MIN_RATE) {
          g_v = MIN_RATE;
          g_dir = nd;
          digitalWrite(PIN_DIR, g_dir > 0 ? HIGH : LOW);
        }
        timerAlarmWrite(tim, usFor(g_v), true);
        return;
      }
      if (g_v < MIN_RATE) {
        g_v = MIN_RATE;
        g_dir = nd;
      }
      if (g_v < tgt) {
        g_v += g_acc * dt;
        if (g_v > tgt) g_v = tgt;
      } else {
        g_v -= g_acc * dt;
        if (g_v < tgt) g_v = tgt;
      }
      g_dir = nd;
    }

    digitalWrite(PIN_DIR, g_dir > 0 ? HIGH : LOW);
    pulse();
    g_pos += g_dir;
    timerAlarmWrite(tim, usFor(g_v), true);
    return;
  }

  // ---------------- 位置模式 ----------------
  int32_t d = g_target - g_pos;
  if (d == 0) {
    g_v = 0;
    g_mode = 0;
    timerAlarmWrite(tim, IDLE_TICK_US, true);
    return;
  }

  int8_t  dirn = (d > 0) ? 1 : -1;
  int32_t ad   = (d > 0) ? d : -d;

  // 方向与速度相反: 先减速过零，本 tick 不出脉冲
  if (g_v > MIN_RATE && g_dir != dirn) {
    g_v -= g_acc * 2.0f * dt;
    if (g_v < MIN_RATE) {
      g_v = MIN_RATE;
      g_dir = dirn;
      digitalWrite(PIN_DIR, g_dir > 0 ? HIGH : LOW);
    }
    timerAlarmWrite(tim, usFor(g_v), true);
    return;
  }

  if (g_v < MIN_RATE) {
    g_v = MIN_RATE;
    g_dir = dirn;
  }

  // 剩余距离允许的最高速度
  float vlim = sqrtf(2.0f * g_acc * (float)ad);
  if (vlim > g_vmax) vlim = g_vmax;

  if (g_v < vlim) {
    g_v += g_acc * dt;
    if (g_v > vlim) g_v = vlim;
  } else {
    g_v -= g_acc * 2.0f * dt;    // 跟踪下降的 vlim
    if (g_v < vlim) g_v = vlim;
  }

  g_dir = dirn;
  digitalWrite(PIN_DIR, g_dir > 0 ? HIGH : LOW);
  pulse();
  g_pos += g_dir;
  timerAlarmWrite(tim, usFor(g_v), true);
}

}  // namespace

namespace motion {

void begin() {
  pinMode(PIN_STEP, OUTPUT); digitalWrite(PIN_STEP, LOW);
  pinMode(PIN_DIR,  OUTPUT); digitalWrite(PIN_DIR,  LOW);
  pinMode(PIN_EN,   OUTPUT); digitalWrite(PIN_EN,   HIGH);   // 先断使能
  pinMode(PIN_SLP,  OUTPUT); digitalWrite(PIN_SLP,  HIGH);
  pinMode(PIN_RST,  OUTPUT); digitalWrite(PIN_RST,  HIGH);
  pinMode(PIN_M0,   OUTPUT); digitalWrite(PIN_M0,   HIGH);
  pinMode(PIN_M1,   OUTPUT); digitalWrite(PIN_M1,   HIGH);
  pinMode(PIN_M2,   OUTPUT); digitalWrite(PIN_M2,   HIGH);

#if defined(PIN_LED) && (PIN_LED >= 0)
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
#endif

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  tim = timerBegin(1000000);                  // 3.x 直接给频率
  timerAttachInterrupt(tim, &onTimer);
#else
  tim = timerBegin(0, 80, true);              // 2.x: 80MHz / 80 = 1MHz
  timerAttachInterrupt(tim, &onTimer, true);
#endif
  timerAlarmWrite(tim, IDLE_TICK_US, true);
  timerAlarmEnable(tim);
  enable(true);                              // 上电即锁住转盘
}

void moveTo(int32_t targetSteps, float vmax, float accel) {
  if (vmax  <= 0)     vmax  = 3000;
  if (vmax  > MAX_RATE) vmax = MAX_RATE;
  if (accel < 800)    accel = 800;

  g_vmax   = vmax;
  g_acc    = accel;
  g_target = targetSteps;

  if (!g_en) enable(true);
  if (g_v < MIN_RATE) {
    g_v   = MIN_RATE;
    g_dir = (targetSteps >= g_pos) ? 1 : -1;
  }
  g_mode = 1;
  timerWrite(tim, 0);
  timerAlarmWrite(tim, usFor(g_v), true);
}

void setVelocity(float stepsPerSec, float accel) {
  if (accel < 800) accel = 800;
  if (stepsPerSec >  MAX_RATE) stepsPerSec =  MAX_RATE;
  if (stepsPerSec < -MAX_RATE) stepsPerSec = -MAX_RATE;

  g_acc  = accel;
  g_vcmd = stepsPerSec;

  if (stepsPerSec != 0.0f && !g_en) enable(true);

  // 已经在速度模式里跑，就不要重置定时器，避免呼吸模式每 10ms 抖一下
  bool wake = (g_mode != 2);

  if (g_v < MIN_RATE && stepsPerSec != 0.0f) {
    g_v   = MIN_RATE;
    g_dir = (stepsPerSec > 0) ? 1 : -1;
  }
  g_mode = 2;
  if (wake) {
    timerWrite(tim, 0);
    timerAlarmWrite(tim, usFor(g_v), true);
  }
}

void brake() {
  g_vcmd = 0;
  g_mode = 2;
  timerWrite(tim, 0);
  timerAlarmWrite(tim, usFor(g_v), true);
}

void hardStop() {
  g_mode = 0;
  g_v    = 0;
  g_vcmd = 0;
  enable(false);
  timerAlarmWrite(tim, IDLE_TICK_US, true);
}

void enable(bool on) {
  g_en = on;
  digitalWrite(PIN_EN, on ? LOW : HIGH);
}

bool enabled() { return g_en; }
bool busy()    { return g_mode != 0; }
int32_t position() { return g_pos; }
float velocity()   { return g_v * (float)g_dir; }

void zero() {
  if (!busy()) g_pos = 0;
}

float angleDeg() {
  int32_t r = g_pos % (int32_t)STEPS_PER_REV;
  float a = (float)r * 360.0f / STEPS_PER_REV;
  if (a < 0) a += 360.0f;
  return a;
}

}  // namespace motion
