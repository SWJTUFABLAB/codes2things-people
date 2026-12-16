// ============================================================
//  patterns.cpp —— 六种玩法实现
//  共同点: 只用时间 + 位置，没有任何外部反馈
// ============================================================
#include "patterns.h"
#include "motion.h"
#include "config.h"
#include <math.h>
#include <string.h>

namespace {

uint8_t  cur     = MODE_ROULETTE;
uint8_t  phase   = 0;
int8_t   landedIdx = -1;
uint32_t tMark   = 0;
uint32_t beatAt  = 0;
bool     beatFlag = false;
bool     armed    = true;      // 急停后为 false，update 不再驱动电机

// 可调参数
float pBpm    = 90.0f;     // 节拍器 BPM
float pAmp    = 30.0f;     // 摆幅（度）
float pPeriod = 10.0f;     // 呼吸周期（秒）
float pSpeed  = 9000.0f;   // 陀螺目标速度（steps/s）
float pAngle  = 0.0f;      // 手动目标角度（度）

int32_t center = 0;        // 摆动中心
int8_t  swing  = 1;

// ---------- 工具 ----------
int32_t stepsPerDeg(float deg) {
  return (int32_t)(deg * STEPS_PER_REV / 360.0f);
}

int32_t normSteps(int32_t p) {
  int32_t m = p % (int32_t)STEPS_PER_REV;
  if (m < 0) m += (int32_t)STEPS_PER_REV;
  return m;
}

// 轮盘: 12 格，每格 533 步
void rouletteGo() {
  int   sec  = random(0, 12);
  int32_t p  = motion::position();
  int32_t mod = normSteps(p);
  int32_t want = sec * 533 + 266;                     // 格子中心
  int32_t delta = ((want - mod) % 6400 + 6400) % 6400;
  int32_t turns = 2 + random(0, 3);                   // 2~4 圈
  int32_t jit   = random(-100, 101);                  // 落点抖动
  motion::moveTo(p + turns * 6400 + delta + jit, 12000, 7000);
  landedIdx = -1;
  phase  = 1;
}

void enter(uint8_t m) {
  phase  = 0;
  landedIdx = -1;
  swing  = 1;
  tMark  = millis();
  beatAt = tMark;

  switch (m) {
    case MODE_ROULETTE:
      break;                                   // 等 GO

    case MODE_METRONOME: {
      center = motion::position();
      uint32_t half = (uint32_t)(30000.0f / pBpm);
      beatAt = millis() - half;                // 下一拍立刻开始
      break;
    }

    case MODE_BREATHE:
      break;                                   // update 里直接按正弦走

    case MODE_SPIN:
      phase = 1;
      motion::setVelocity(pSpeed, 7000);
      break;

    case MODE_SWEEP:
      center = motion::position();
      phase  = 1;
      motion::moveTo(center + stepsPerDeg(pAmp), 6000, 20000);
      break;

    case MODE_MANUAL:
      break;
  }
}

void metronomeTick() {
  uint32_t half = (uint32_t)(30000.0f / pBpm);
  if (half < 60) half = 60;

  // BPM 突然调快时不要"补拍"，直接把节拍点拉到现在
  if (millis() - beatAt > half * 3) beatAt = millis() - half;

  if (millis() - beatAt >= half) {
    beatAt += half;
    swing = -swing;

    int32_t a   = stepsPerDeg(pAmp);
    int32_t tgt = center + swing * a;
    float   halfS = half / 1000.0f;
    float   vpk = 2.0f * (float)a / halfS * 1.6f;   // 留 60% 余量
    if (vpk > 9000.0f) vpk = 9000.0f;
    float ac = vpk * 25.0f;
    if (ac > 80000.0f) ac = 80000.0f;

    motion::moveTo(tgt, vpk, ac);
    beatFlag = true;
  }
}

}  // namespace

namespace patterns {

void begin() {
  randomSeed(micros());
  cur = MODE_ROULETTE;
  enter(cur);
}

const char* name(uint8_t m) {
  static const char* n[MODE_COUNT] = {
      "roulette", "metronome", "breathe", "spin", "sweep", "manual"};
  return (m < MODE_COUNT) ? n[m] : "?";
}

void select(uint8_t m) {
  if (m >= MODE_COUNT) return;
  armed = true;
  motion::brake();
  cur = m;
  enter(cur);
}

void next() {
  select((cur + 1) % MODE_COUNT);
}

uint8_t current() { return cur; }
int8_t  landed()  { return landedIdx; }

bool takeBeat() {
  if (!beatFlag) return false;
  beatFlag = false;
  return true;
}

void trigger() {
  armed = true;
  switch (cur) {
    case MODE_ROULETTE:
      rouletteGo();
      break;

    case MODE_SPIN:
      phase = 1;
      motion::setVelocity(pSpeed, 7000);
      tMark = millis();
      break;

    case MODE_MANUAL:
      gotoAngle(pAngle);
      break;

    default:
      enter(cur);
      break;
  }
}

void stopAll() {
  armed  = false;
  phase  = 0;
  landedIdx = -1;
  motion::brake();
}

void gotoAngle(float deg) {
  float d = fmodf(deg, 360.0f);
  if (d < 0) d += 360.0f;
  int32_t curPos = motion::position();
  int32_t want   = stepsPerDeg(d);
  int32_t base   = curPos - normSteps(curPos) + want;   // 就近一圈
  if (base - curPos > 3200) base -= (int32_t)STEPS_PER_REV;
  if (curPos - base > 3200) base += (int32_t)STEPS_PER_REV;
  motion::moveTo(base, 6000, 15000);
}

void setParam(const char* k, float v) {
  if      (strcmp(k, "bpm") == 0)   pBpm    = fminf(200.0f, fmaxf(40.0f, v));
  else if (strcmp(k, "amp") == 0)   pAmp    = fminf(90.0f,  fmaxf(5.0f,  v));
  else if (strcmp(k, "per") == 0)   pPeriod = fminf(20.0f,  fmaxf(4.0f,  v));
  else if (strcmp(k, "spd") == 0)   pSpeed  = fminf(12000.0f, fmaxf(2000.0f, v));
  else if (strcmp(k, "angle") == 0) pAngle  = fminf(359.9f, fmaxf(0.0f, v));
}

float getParam(const char* k) {
  if      (strcmp(k, "bpm") == 0) return pBpm;
  else if (strcmp(k, "amp") == 0) return pAmp;
  else if (strcmp(k, "per") == 0) return pPeriod;
  else if (strcmp(k, "spd") == 0) return pSpeed;
  else if (strcmp(k, "angle") == 0) return pAngle;
  return 0;
}

void update() {
  if (!armed) return;
  uint32_t now = millis();

  switch (cur) {
    case MODE_ROULETTE:
      if (phase == 1 && !motion::busy()) {
        landedIdx = normSteps(motion::position()) / 533;
        if (landedIdx > 11) landedIdx = 11;
        phase = 2;
      }
      break;

    case MODE_METRONOME:
      metronomeTick();
      break;

    case MODE_BREATHE: {
      float w = 2.0f * PI / pPeriod;
      float t = (now - tMark) / 1000.0f;
      float amp = 600.0f;                        // ~33.75 度
      motion::setVelocity(amp * w * cosf(w * t), 4000.0f);
      break;
    }

    case MODE_SPIN:
      if (phase == 1 && now - tMark > 2000) {
        motion::setVelocity(0, 3500);            // 慢慢滑停
        phase = 2;
      }
      break;

    case MODE_SWEEP:
      if (phase == 1 && !motion::busy()) {
        swing = -swing;
        motion::moveTo(center + swing * stepsPerDeg(pAmp), 6000, 20000);
      }
      break;

    case MODE_MANUAL:
      break;
  }
}

}  // namespace patterns
