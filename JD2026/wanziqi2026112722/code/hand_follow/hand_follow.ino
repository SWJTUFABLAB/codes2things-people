// ============================================================================
//  小纸壳机器人 · 手跟随固件（ESP32-C3 SuperMini）
//  ----------------------------------------------------------------------------
//  功能：
//    · 两个红外避障模块当"眼睛"，哪边看到手，云台就往哪边转（跟随人手）
//    · OLED 显示表情：正常 / 开心 / 爱心 / 睡觉 / 找手中 / 晕
//    · TTP223 摸头：卖萌（爱心眼 + 摇头）
//    · 长按触摸 1.5 秒 或 串口发 t：进入"模块自检"（对应教程第5集模块测试）
//    · 超过 45 秒没人理 → 睡觉
//    · 串口 115200 有调试命令（h 查看）
//
//  烧录：Arduino IDE 选 "ESP32C3 Dev Module"，USB CDC On Boot = Enabled
//        或 arduino-cli：--fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc
//
//  接线：严格按 wiring/pinmap.md（config.h 里是引脚表）
//  依赖：零第三方库（OLED/舵机全部自己驱动）
// ============================================================================

#include <Arduino.h>
#include <Wire.h>
#include <math.h>

#include "config.h"
#include "font8x8.h"
#include "ssd1306.h"

// ---------------------------------------------------------------------------
// 全局对象 / 状态
// ---------------------------------------------------------------------------
Display oled;
bool oledOk = false;

enum RobotState : uint8_t {
  ST_IDLE,
  ST_TRACK,
  ST_SEARCH,
  ST_PET,
  ST_SLEEP,
  ST_SELFTEST
};
RobotState g_state = ST_IDLE;

enum FaceExpr : uint8_t {
  F_NORMAL,
  F_HAPPY,
  F_LOVE,
  F_SLEEP,
  F_SEARCH,
  F_DIZZY
};

// ---------------------------------------------------------------------------
// 舵机
// ---------------------------------------------------------------------------
static float g_panCur = PAN_CENTER_DEG, g_panTgt = PAN_CENTER_DEG;
static float g_tiltCur = TILT_CENTER_DEG, g_tiltTgt = TILT_CENTER_DEG;

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
#define LEDC_NEW_API 1
#else
#define LEDC_NEW_API 0
#define PAN_CH 0
#define TILT_CH 1
#endif

static uint16_t servoDuty(float deg, bool invert) {
  if (deg < 0) deg = 0;
  if (deg > 180) deg = 180;
  if (invert) deg = 180.0f - deg;
  uint32_t pulse = 500UL + (uint32_t)(deg * 2000.0f / 180.0f);  // 500~2500us
  return (uint16_t)((pulse * 65535UL) / 20000UL);
}

static void servoInit() {
#if LEDC_NEW_API
  ledcAttach(PIN_SERVO_PAN, 50, 16);
  ledcAttach(PIN_SERVO_TILT, 50, 16);
#else
  ledcSetup(PAN_CH, 50, 16);
  ledcSetup(TILT_CH, 50, 16);
  ledcAttachPin(PIN_SERVO_PAN, PAN_CH);
  ledcAttachPin(PIN_SERVO_TILT, TILT_CH);
#endif
}

static void servoWrite(float pan, float tilt) {
#if LEDC_NEW_API
  ledcWrite(PIN_SERVO_PAN, servoDuty(pan, PAN_ANGLE_INVERT));
  ledcWrite(PIN_SERVO_TILT, servoDuty(tilt, TILT_ANGLE_INVERT));
#else
  ledcWrite(PAN_CH, servoDuty(pan, PAN_ANGLE_INVERT));
  ledcWrite(TILT_CH, servoDuty(tilt, TILT_ANGLE_INVERT));
#endif
}

static float moveToward(float cur, float tgt, float maxStep) {
  if (cur < tgt) {
    cur += maxStep;
    if (cur > tgt) cur = tgt;
  } else if (cur > tgt) {
    cur -= maxStep;
    if (cur < tgt) cur = tgt;
  }
  return cur;
}

static void servoStep(uint32_t dtMs) {
  if (dtMs == 0) return;
  float step = SERVO_SPEED_DEG_S * (float)dtMs / 1000.0f;
  if (step > 30) step = 30;
  g_panCur = moveToward(g_panCur, g_panTgt, step);
  g_tiltCur = moveToward(g_tiltCur, g_tiltTgt, step);
  g_panCur = constrain(g_panCur, (float)PAN_MIN_DEG, (float)PAN_MAX_DEG);
  g_tiltCur = constrain(g_tiltCur, (float)TILT_MIN_DEG, (float)TILT_MAX_DEG);
  servoWrite(g_panCur, g_tiltCur);
}

// ---------------------------------------------------------------------------
// 红外 / 触摸 输入
// ---------------------------------------------------------------------------
static bool g_irLRaw = false, g_irRRaw = false;
static bool g_irL = false, g_irR = false;
static uint32_t g_irLChangeMs = 0, g_irRChangeMs = 0;

static bool g_touchHeld = false;
static uint32_t g_touchDownMs = 0;
static bool g_touchLongFired = false;
static bool g_evTap = false;
static bool g_evLong = false;

static void irPoll(uint32_t now) {
  bool l = (digitalRead(PIN_IR_LEFT) == IR_ACTIVE_LEVEL);
  bool r = (digitalRead(PIN_IR_RIGHT) == IR_ACTIVE_LEVEL);
  if (l != g_irLRaw) { g_irLRaw = l; g_irLChangeMs = now; }
  if (r != g_irRRaw) { g_irRRaw = r; g_irRChangeMs = now; }
  if (now - g_irLChangeMs >= IR_DEBOUNCE_MS) g_irL = g_irLRaw;
  if (now - g_irRChangeMs >= IR_DEBOUNCE_MS) g_irR = g_irRRaw;
}

static void touchPoll(uint32_t now) {
  bool down = (digitalRead(PIN_TOUCH) == TOUCH_ACTIVE_LEVEL);
  if (down && !g_touchHeld) {
    g_touchHeld = true;
    g_touchDownMs = now;
    g_touchLongFired = false;
  } else if (down && g_touchHeld && !g_touchLongFired &&
             (now - g_touchDownMs) >= TOUCH_LONG_MS) {
    g_touchLongFired = true;
    g_evLong = true;
  } else if (!down && g_touchHeld) {
    g_touchHeld = false;
    uint32_t held = now - g_touchDownMs;
    if (!g_touchLongFired && held >= TOUCH_TAP_MIN_MS && held <= TOUCH_TAP_MAX_MS) {
      g_evTap = true;
    }
  }
}

// ---------------------------------------------------------------------------
// OLED 表情绘制
// ---------------------------------------------------------------------------
static uint32_t g_nextBlinkMs = 0;
static uint32_t g_blinkStartMs = 0;
static uint8_t g_blinkCount = 0;

static void eyeOpen(int16_t cx, int16_t cy, int8_t lookX) {
  int16_t dx = (int16_t)lookX * 7;
  dx = constrain(dx, (int16_t)-9, (int16_t)9);
  oled.fillRoundRect(cx - 17, cy - 19, 34, 38, 12, true);
  oled.fillCircle(cx + dx, cy + 2, 8, false);
  oled.fillCircle(cx + dx - 3, cy - 3, 2, true);
}

static void eyeBlink(int16_t cx, int16_t cy) {
  oled.thickLine(cx - 13, cy, cx + 13, cy, 4, true);
}

static void eyeHappy(int16_t cx, int16_t cy) {
  oled.thickLine(cx - 12, cy + 5, cx, cy - 9, 4, true);
  oled.thickLine(cx, cy - 9, cx + 12, cy + 5, 4, true);
}

static void eyeDizzy(int16_t cx, int16_t cy) {
  oled.thickLine(cx - 10, cy - 10, cx + 10, cy + 10, 3, true);
  oled.thickLine(cx + 10, cy - 10, cx - 10, cy + 10, 3, true);
}

static void drawHeart(int16_t cx, int16_t cy, int16_t s, bool on = true) {
  int16_t r = s / 4 + 1;
  int16_t ly = cy - s / 4;
  oled.fillCircle(cx - r, ly, r, on);
  oled.fillCircle(cx + r, ly, r, on);
  // 下方三角
  for (int16_t y = 0; y <= s / 3 + 1; y++) {
    int16_t half = (int16_t)((float)(s / 2 + 1) * (1.0f - (float)y / (float)(s / 3 + 2)));
    if (half > 0) oled.hline(cx - half, ly + r + y, half * 2 + 1, on);
  }
}

static void eyeLove(int16_t cx, int16_t cy) {
  drawHeart(cx, cy - 2, 26, true);
}

// 让 OLED 显示当前表情/界面
static void drawScreen(uint32_t now);

// ---------------------------------------------------------------------------
// 状态机
// ---------------------------------------------------------------------------
static uint32_t g_stateSinceMs = 0;
static uint32_t g_lastActiveMs = 0;
static uint32_t g_lostAccMs = 0;

static void setState(RobotState s, uint32_t now) {
  g_state = s;
  g_stateSinceMs = now;
  switch (s) {
    case ST_IDLE:
      g_panTgt = PAN_CENTER_DEG;
      g_tiltTgt = TILT_CENTER_DEG;
      g_lastActiveMs = now;
      break;
    case ST_TRACK:
      g_lastActiveMs = now;
      g_lostAccMs = 0;
      break;
    case ST_SEARCH:
      break;
    case ST_PET:
      g_lastActiveMs = now;
      break;
    case ST_SLEEP:
      g_panTgt = PAN_CENTER_DEG;
      g_tiltTgt = TILT_CENTER_DEG + 10;
      break;
    default:
      break;
  }
}

// ---------------------------------------------------------------------------
// 模块自检（对应教程第 5 集：屏幕、红外、水平舵机、俯仰舵机、触摸）
// ---------------------------------------------------------------------------
static uint8_t g_stStep = 0;
static uint32_t g_stStepMs = 0;
static uint32_t g_stPrintMs = 0;
static char g_stMsg[24] = "";

static void selftestStart(uint32_t now) {
  g_state = ST_SELFTEST;
  g_stateSinceMs = now;
  g_stStep = 0;
  g_stStepMs = now;
  g_stPrintMs = 0;
  g_evTap = false;   // 清掉进入自检时残留的触摸事件
  g_evLong = false;
  g_panTgt = PAN_CENTER_DEG;
  g_tiltTgt = TILT_CENTER_DEG;
  Serial.println();
  Serial.println("[SELFTEST] 开始模块自检（串口看详细数据）");
}

static void selftestNext(uint32_t now) {
  g_stStep++;
  g_stStepMs = now;
  g_stPrintMs = 0;
  if (g_stStep > 4) {
    setState(ST_IDLE, now);
    Serial.println("[SELFTEST] 全部完成，回到跟随模式");
  }
}

static void selftestTick(uint32_t now) {
  uint32_t el = now - g_stStepMs;

  switch (g_stStep) {
    case 0: {  // 屏幕
      if (el > ST_OLED_MS) {
        Serial.println("[SELFTEST] 屏幕 OK：能看到测试图案就说明 OLED/I2C 正常");
        selftestNext(now);
      }
      break;
    }
    case 1: {  // 红外
      if (now - g_stPrintMs >= 200) {
        g_stPrintMs = now;
        Serial.printf("[SELFTEST] 红外 L=%d R=%d（手放在左右红外前看是否翻转）\n", g_irL ? 1 : 0, g_irR ? 1 : 0);
      }
      if (el > ST_IR_MS) {
        Serial.println("[SELFTEST] 红外测试结束");
        selftestNext(now);
      }
      break;
    }
    case 2: {  // 舵机：水平扫 + 俯仰扫
      float t = el / 1000.0f;
      g_panTgt = PAN_CENTER_DEG + 55.0f * sinf(t * 2.0f * PI * 0.55f);
      g_tiltTgt = TILT_CENTER_DEG + 30.0f * sinf(t * 2.0f * PI * 0.55f + 1.5f);
      if (now - g_stPrintMs >= 400) {
        g_stPrintMs = now;
        Serial.printf("[SELFTEST] 舵机 PAN=%.0f TILT=%.0f\n", g_panCur, g_tiltCur);
      }
      if (el > ST_SERVO_MS) {
        g_panTgt = PAN_CENTER_DEG;
        g_tiltTgt = TILT_CENTER_DEG;
        Serial.println("[SELFTEST] 舵机测试结束（两个舵机都动过=正常）");
        selftestNext(now);
      }
      break;
    }
    case 3: {  // 触摸
      if (now - g_stPrintMs >= 200) {
        g_stPrintMs = now;
        Serial.printf("[SELFTEST] 触摸 = %s\n", g_touchHeld ? "按下" : "松开");
      }
      if (el > ST_TOUCH_MS) {
        Serial.println("[SELFTEST] 触摸测试结束");
        selftestNext(now);
      }
      break;
    }
    case 4: {  // 汇总
      if (el > 2200) {
        Serial.println("[SELFTEST] 完成，回到跟随模式");
        setState(ST_IDLE, now);
      }
      break;
    }
  }
}

// ---------------------------------------------------------------------------
// 主控制
// ---------------------------------------------------------------------------
static uint32_t g_lastCtrlMs = 0;
static uint32_t g_lastOledMs = 0;

static void robotTick(uint32_t now) {
  uint32_t dt = now - g_lastCtrlMs;
  if (dt == 0) dt = CTRL_TICK_MS;
  if (dt > 200) dt = 200;
  g_lastCtrlMs = now;

  irPoll(now);
  touchPoll(now);

  switch (g_state) {
    case ST_IDLE: {
      // 轻微呼吸摆动，显得活着
      g_panTgt = PAN_CENTER_DEG + 6.0f * sinf((float)now * 0.0007f);
      g_tiltTgt = TILT_CENTER_DEG + 2.0f * sinf((float)now * 0.0011f);
      if (g_evLong) { g_evLong = false; selftestStart(now); break; }
      if (g_evTap) { g_evTap = false; setState(ST_PET, now); break; }
      if (g_irL || g_irR) {
        g_lastActiveMs = now;
        setState(ST_TRACK, now);
        break;
      }
      if (now - g_lastActiveMs > SLEEP_AFTER_MS) setState(ST_SLEEP, now);
      break;
    }

    case ST_TRACK: {
      g_lastActiveMs = now;
      if (g_evLong) { g_evLong = false; selftestStart(now); break; }
      if (g_evTap) { g_evTap = false; setState(ST_PET, now); break; }

      if (g_irL && !g_irR) {
        g_panTgt += PAN_TURN_LEFT_SIGN * PAN_RATE_DEG_S * (float)dt / 1000.0f;
      } else if (g_irR && !g_irL) {
        g_panTgt -= PAN_TURN_LEFT_SIGN * PAN_RATE_DEG_S * (float)dt / 1000.0f;
      }
      if (g_irL && g_irR) {
        g_tiltTgt = TILT_LOOK_DEG;   // 手在正前方，抬头看
      } else {
        g_tiltTgt = TILT_CENTER_DEG;
      }
      g_panTgt = constrain(g_panTgt, (float)PAN_MIN_DEG, (float)PAN_MAX_DEG);

      if (g_irL || g_irR) {
        g_lostAccMs = 0;
      } else {
        g_lostAccMs += dt;
        if (g_lostAccMs > LOST_TIMEOUT_MS) {
          Serial.println("[ROBOT] 手不见了，开始找");
          setState(ST_SEARCH, now);
        }
      }
      break;
    }

    case ST_SEARCH: {
      float t = (now - g_stateSinceMs) / 1000.0f;
      g_panTgt = PAN_CENTER_DEG + SEARCH_SWEEP_DEG *
                 sinf(2.0f * PI * SEARCH_SWEEP_HZ * t);
      g_tiltTgt = TILT_CENTER_DEG;
      if (g_evLong) { g_evLong = false; selftestStart(now); break; }
      if (g_evTap) { g_evTap = false; setState(ST_PET, now); break; }
      if (g_irL || g_irR) {
        setState(ST_TRACK, now);
        break;
      }
      if (now - g_stateSinceMs > SEARCH_TIMEOUT_MS) {
        Serial.println("[ROBOT] 找不到手，回中间待机");
        setState(ST_IDLE, now);
      }
      break;
    }

    case ST_PET: {
      float t = (now - g_stateSinceMs) / 1000.0f;
      g_panTgt = PAN_CENTER_DEG + 11.0f * sinf(t * 15.0f) * expf(-t * 1.6f);
      g_tiltTgt = TILT_CENTER_DEG + 6.0f * sinf(t * 11.0f) * expf(-t * 1.6f);
      if (now - g_stateSinceMs > PET_DURATION_MS) setState(ST_IDLE, now);
      break;
    }

    case ST_SLEEP: {
      g_panTgt = PAN_CENTER_DEG;
      g_tiltTgt = TILT_CENTER_DEG + 12;
      if (g_evLong) { g_evLong = false; selftestStart(now); break; }
      if (g_evTap || g_irL || g_irR) {
        g_evTap = false;
        g_lastActiveMs = now;
        setState(ST_IDLE, now);
      }
      break;
    }

    case ST_SELFTEST: {
      selftestTick(now);
      break;
    }
  }

  servoStep(dt);

  if (now - g_lastOledMs >= OLED_UPDATE_MS) {
    g_lastOledMs = now;
    drawScreen(now);
  }
}

// ---------------------------------------------------------------------------
// 屏幕绘制
// ---------------------------------------------------------------------------
static void drawSelftest(uint32_t now) {
  oled.clear();
  oled.rect(0, 0, 128, 64, true);
  oled.text8(8, 3, "MODULE TEST", 1);

  char line1[24] = "";
  char line2[24] = "";

  switch (g_stStep) {
    case 0:
      oled.fillRect(10, 16, 30, 16, true);
      oled.fillCircle(70, 24, 9, true);
      oled.rect(90, 16, 26, 16, true);
      oled.text8(10, 40, "OLED  I2C", 1);
      break;
    case 1:
      snprintf(line1, sizeof(line1), "IR L:%d  R:%d", g_irL ? 1 : 0, g_irR ? 1 : 0);
      oled.text8(8, 18, line1, 1);
      oled.text8(8, 32, (g_irL || g_irR) ? "HAND SEEN" : "WAVE HAND", 1);
      break;
    case 2:
      snprintf(line1, sizeof(line1), "PAN  %3d", (int)(g_panCur + 0.5f));
      snprintf(line2, sizeof(line2), "TILT %3d", (int)(g_tiltCur + 0.5f));
      oled.text8(8, 18, line1, 1);
      oled.text8(8, 32, line2, 1);
      oled.text8(8, 46, "SERVO", 1);
      break;
    case 3:
      snprintf(line1, sizeof(line1), "TOUCH %d", g_touchHeld ? 1 : 0);
      oled.text8(8, 28, line1, 2);
      oled.text8(8, 48, "TAP PAD", 1);
      break;
    default:
      oled.text8(28, 26, "ALL OK", 2);
      oled.text8(8, 48, "BACK TO FOLLOW", 1);
      break;
  }
}

static void drawFace(uint32_t now) {
  uint8_t expr = F_NORMAL;
  int8_t lookX = 0;

  switch (g_state) {
    case ST_IDLE:
      expr = F_NORMAL;
      lookX = (int8_t)lroundf(1.3f * sinf((float)now * 0.0009f));
      break;
    case ST_TRACK:
      expr = F_NORMAL;
      if (g_irL && !g_irR) lookX = -1;
      else if (g_irR && !g_irL) lookX = 1;
      else lookX = 0;
      break;
    case ST_SEARCH:
      expr = F_SEARCH;
      lookX = (int8_t)lroundf(1.6f * sinf((float)now * 0.0045f));
      break;
    case ST_PET:
      expr = F_LOVE;
      break;
    case ST_SLEEP:
      expr = F_SLEEP;
      break;
    default:
      expr = F_NORMAL;
      break;
  }

  // 眨眼调度
  if (expr == F_NORMAL && (int32_t)(now - g_nextBlinkMs) >= 0) {
    g_blinkStartMs = now;
    g_blinkCount = (g_blinkCount + 1) % 5;
    uint32_t r = random(1800, 5200);
    if (g_blinkCount == 3) r = 700;  // 偶尔连眨
    g_nextBlinkMs = now + r;
  }
  bool blink = (expr == F_NORMAL) && (now - g_blinkStartMs < 130);

  oled.clear();
  const int16_t cy = 32, lx = 40, rx = 88;

  switch (expr) {
    case F_NORMAL:
      if (blink) {
        eyeBlink(lx, cy);
        eyeBlink(rx, cy);
      } else {
        eyeOpen(lx, cy, lookX);
        eyeOpen(rx, cy, lookX);
      }
      break;
    case F_HAPPY:
      eyeHappy(lx, cy);
      eyeHappy(rx, cy);
      break;
    case F_LOVE:
      eyeLove(lx, cy);
      eyeLove(rx, cy);
      break;
    case F_DIZZY:
      eyeDizzy(lx, cy);
      eyeDizzy(rx, cy);
      break;
    case F_SEARCH:
      eyeOpen(lx, cy, lookX);
      eyeOpen(rx, cy, lookX);
      oled.text8(56, 0, "?", 1);
      break;
    case F_SLEEP:
      oled.thickLine(lx - 14, cy, lx + 14, cy, 5, true);
      oled.thickLine(rx - 14, cy, rx + 14, cy, 5, true);
      oled.text8(104, 14, "Z", 1);
      oled.text8(114, 4, "Z", 1);
      break;
  }

  // 睡眠时下面写 ZZZ，跟随/待机不写字，保持干净
}

static void drawScreen(uint32_t now) {
  if (!oledOk) return;
  if (g_state == ST_SELFTEST) {
    drawSelftest(now);
  } else {
    drawFace(now);
  }
  oled.flush();
}

// ---------------------------------------------------------------------------
// 串口调试命令
// ---------------------------------------------------------------------------
static char g_serialBuf[40];
static uint8_t g_serialLen = 0;

static void printHelp() {
  Serial.println();
  Serial.println("========== 小纸壳机器人 串口命令 ==========");
  Serial.println(" h / ?   显示本帮助");
  Serial.println(" p       打印引脚定义 + 当前状态（对线用）");
  Serial.println(" t       进入模块自检（也可以长按触摸 1.5 秒）");
  Serial.println(" c       舵机行程扫描（校准用，5 秒）");
  Serial.println(" s       停止自检，回到跟随模式");
  Serial.println("==========================================");
}

static const char* stateName() {
  switch (g_state) {
    case ST_IDLE: return "IDLE(待机)";
    case ST_TRACK: return "TRACK(跟随手)";
    case ST_SEARCH: return "SEARCH(找手)";
    case ST_PET: return "PET(卖萌)";
    case ST_SLEEP: return "SLEEP(睡觉)";
    case ST_SELFTEST: return "SELFTEST(自检)";
  }
  return "?";
}

static void printPins() {
  Serial.println();
  Serial.println("---------- 引脚定义（照接线图） ----------");
  Serial.printf(" 水平舵机信号  GPIO%d\n", PIN_SERVO_PAN);
  Serial.printf(" 俯仰舵机信号  GPIO%d\n", PIN_SERVO_TILT);
  Serial.printf(" OLED SCL      GPIO%d\n", PIN_I2C_SCL);
  Serial.printf(" OLED SDA      GPIO%d\n", PIN_I2C_SDA);
  Serial.printf(" 触摸 TTP223   GPIO%d\n", PIN_TOUCH);
  Serial.printf(" 左红外 OUT    GPIO%d\n", PIN_IR_LEFT);
  Serial.printf(" 右红外 OUT    GPIO%d\n", PIN_IR_RIGHT);
  Serial.println("------------------------------------------");
  Serial.printf(" 状态: %s   PAN=%.1f TILT=%.1f  IR(L=%d,R=%d) TOUCH=%d\n",
                stateName(), g_panCur, g_tiltCur, g_irL ? 1 : 0, g_irR ? 1 : 0,
                g_touchHeld ? 1 : 0);
  Serial.printf(" OLED=%s\n", oledOk ? "OK" : "FAIL");
}

static void servoScan() {
  Serial.println("[CAL] 舵机行程扫描：先水平，再俯仰");
  for (int i = 0; i <= 100; i++) {
    float a = PAN_MIN_DEG + (PAN_MAX_DEG - PAN_MIN_DEG) * i / 100.0f;
    servoWrite(a, TILT_CENTER_DEG);
    delay(18);
  }
  for (int i = 0; i <= 100; i++) {
    float a = PAN_MAX_DEG - (PAN_MAX_DEG - PAN_MIN_DEG) * i / 100.0f;
    servoWrite(a, TILT_CENTER_DEG);
    delay(18);
  }
  for (int i = 0; i <= 100; i++) {
    float a = TILT_MIN_DEG + (TILT_MAX_DEG - TILT_MIN_DEG) * i / 100.0f;
    servoWrite(PAN_CENTER_DEG, a);
    delay(18);
  }
  for (int i = 0; i <= 100; i++) {
    float a = TILT_MAX_DEG - (TILT_MAX_DEG - TILT_MIN_DEG) * i / 100.0f;
    servoWrite(PAN_CENTER_DEG, a);
    delay(18);
  }
  g_panTgt = g_panCur = PAN_CENTER_DEG;
  g_tiltTgt = g_tiltCur = TILT_CENTER_DEG;
  servoWrite(g_panCur, g_tiltCur);
  Serial.println("[CAL] 扫描完成，回中");
}

static void handleCommand(const char* cmd) {
  if (!cmd[0]) return;
  char c = cmd[0];
  if (c == 'h' || c == 'H' || c == '?') {
    printHelp();
  } else if (c == 'p' || c == 'P') {
    printPins();
  } else if (c == 't' || c == 'T') {
    if (g_state != ST_SELFTEST) selftestStart(millis());
  } else if (c == 's' || c == 'S') {
    if (g_state == ST_SELFTEST) {
      setState(ST_IDLE, millis());
      Serial.println("[SELFTEST] 已手动停止，回到跟随模式");
    }
  } else if (c == 'c' || c == 'C') {
    servoScan();
  } else if (c == 'r' || c == 'R') {
    Serial.println("[SYS] 重启...");
    delay(100);
    ESP.restart();
  } else {
    Serial.printf("[SYS] 未知命令 '%c'，输入 h 看帮助\n", c);
  }
}

static void serialTask() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (g_serialLen > 0) {
        g_serialBuf[g_serialLen] = 0;
        handleCommand(g_serialBuf);
        g_serialLen = 0;
      }
    } else if (g_serialLen < sizeof(g_serialBuf) - 1) {
      g_serialBuf[g_serialLen++] = c;
    }
  }
}

// ---------------------------------------------------------------------------
// setup / loop
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(150);
  randomSeed(micros());

  Serial.println();
  Serial.println("==================================================");
  Serial.println(" 小纸壳机器人 · 手跟随固件  ESP32-C3 SuperMini");
  Serial.println(" 接线：按接线图（h 查看命令，p 查看引脚）");
  Serial.println("==================================================");

  pinMode(PIN_IR_LEFT, INPUT);
  pinMode(PIN_IR_RIGHT, INPUT);
  pinMode(PIN_TOUCH, INPUT);

  servoInit();
  g_panCur = PAN_CENTER_DEG;
  g_tiltCur = TILT_CENTER_DEG;
  servoWrite(g_panCur, g_tiltCur);
  delay(150);

  oledOk = oled.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Serial.printf("[OLED] %s\n", oledOk ? "初始化成功 (SSD1306)" : "未找到，检查 SCL/SDA/供电");

  // 开机画面
  if (oledOk) {
    oled.clear();
    oled.text8(16, 8, "HELLO!", 2);
    eyeOpen(40, 44, 0);
    eyeOpen(88, 44, 0);
    oled.flush();
  }
  delay(300);
  if (oledOk) {
    oled.clear();
    oled.text8(20, 24, "ESP32-C3", 2);
    oled.text8(28, 46, "ROBOT", 1);
    oled.flush();
  }
  delay(500);

  g_lastActiveMs = millis();
  g_lastCtrlMs = millis();
  g_lastOledMs = 0;
  g_nextBlinkMs = millis() + 1200;
  setState(ST_IDLE, millis());
  Serial.println("[SYS] 启动完成，开始跟随模式（手放到红外前试试）");
  printHelp();
}

void loop() {
  uint32_t now = millis();

  // 串口命令（不阻塞）
  serialTask();

  // 10ms 控制节拍
  if (now - g_lastCtrlMs >= CTRL_TICK_MS) {
    robotTick(now);
  }
}
