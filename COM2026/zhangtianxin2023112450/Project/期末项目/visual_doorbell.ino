/*
 * 看得见的门铃 —— 期末 Hackathon（单板有线版）
 * 主板：ESP32-S2 Mini（LOLIN S2 Mini）
 * 依赖库：Adafruit NeoPixel（舵机和蜂鸣器不用装库）
 *
 * 接线（与方案 v10 一致）：
 *   WS2812B 灯带 DIN        -> GPIO4（5V 取 VBUS 上红轨）
 *   SG90 舵机 信号（橙线）   -> GPIO5（红 5V、棕 GND）
 *   蜂鸣器（S8050 驱动）     -> GPIO16 经 10kΩ（可多只并联）到 B 极（E->GND，C->蜂鸣器负）
 *   主盒静音键               -> GPIO2（另一脚 GND，按下读低）
 *   门口面板按键（黄芯）     -> GPIO3（另一脚经蓝芯到 GND，按下读低）
 *   LM393 DO（绿芯）         -> GPIO6（+ 接 3V3，G 接 GND，AO 悬空）
 *
 * Arduino IDE 设置：
 *   开发板 = LOLIN S2 Mini，USB CDC On Boot = Enabled，端口 = COM4
 *   只用“上传”（→），不要点“调试”（虫子 / F5），S2 Mini 的 USB 调试会报 OpenOCD 错
 *
 * 运行效果：
 *   开机自检：灯带青蓝 1 s -> 蜂鸣 80 ms -> 舵机举旗一次
 *   事件 1（门口按键）：青蓝闪 5 s + “叮—咚”两声 + 举旗 3 s
 *   事件 2（敲门/拍手）：暖黄闪 5 s + 短促一声 + 举旗 3 s
 *   静音键：短按取消当前提示；长按 3 s 开 / 关免打扰（串口打印状态）
 *
 * 调 LM393 灵敏度：拧模块上的十字旋钮，串口监视器 115200 会打印 DO 电平变化。
 * 如果 DO 方向反了（安静时却一直显示“有声音”）：把 SOUND_ACTIVE_LOW 改成 0。
 * 如果蜂鸣器不响：先烧 buzzer_test 判断是有源还是无源；若是无源，把 BUZZER_PASSIVE 改成 1。
 */

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

// ================= 引脚 =================
#define LED_PIN         4
#define NUM_LEDS        10
#define SERVO_PIN       5
#define BUZZER_PIN      16
#define MUTE_PIN        2
#define DOORBELL_PIN    3
#define SOUND_DO_PIN    6

// ================= 可调参数 =================
#define BRIGHT           80      // 灯带亮度 0~255（一开舵机就复位的话把它调小）
#define ALERT_MS         5000    // 一次提示总时长（想短一点就改这里，比如 3000）
#define FLAG_UP_MS       3000    // 旗子举着的时间
#define FLAG_DELAY_MS    200     // 先亮灯，200 ms 后舵机再动（错开电流）
#define SERVO_REST_DEG   0       // 旗子放下
#define SERVO_UP_DEG     90      // 旗子举起
#define SERVO_STEP_DEG   2       // 舵机每 10 ms 转 2°（90° 约 450 ms）
#define SERVO_STEP_MS    10
#define KNOCK_CONFIRM_MS 5       // DO 连续“有声音”5 ms 就算一次敲门（拍手极短，15 ms 仍会漏；老被噪声误触发就加到 20~60）
#define KNOCK_LOCK_MS    1500    // 触发一次后 1.5 s 内不再触发
#define MUTE_LONG_MS     3000    // 长按多久算长按
#define SOUND_ACTIVE_LOW 1       // LM393 DO 有声音时输出低电平（多数模块如此）
#define BUZZER_PASSIVE   1       // 1 = 无源蜂鸣器（要 tone() 方波才响，现在用回这颗）；0 = 有源蜂鸣器（高电平就响）
#define TONE_BUZZ        4200    // 只发扫频实测最响的 4200 Hz（这只无源蜂鸣器的谐振点），其他音调不用
// ============================================

// 老版本 ESP32 核心（2.x）和新版（3.x 及以上）的 LEDC API 不同，这里做个兼容
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #define ESP32_CORE_3 1
  #define SERVO_CH SERVO_PIN          // 3.x 直接拿引脚号当通道
#else
  #define SERVO_CH 0
#endif

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

uint32_t COLOR_DOORBELL;   // 青蓝
uint32_t COLOR_KNOCK;      // 暖黄
uint32_t COLOR_DND_ON;     // 紫：免打扰开
uint32_t COLOR_DND_OFF;    // 绿：免打扰关

uint32_t lastPixelColor = 0xFFFFFFFF;

// -------------------- 灯带 --------------------
void setStrip(uint32_t color) {
  if (color == lastPixelColor) return;
  lastPixelColor = color;
  if (color == 0) strip.clear();
  else            strip.fill(color);
  strip.show();
}

// -------------------- 舵机（LEDC 直接出 50 Hz PWM） --------------------
void servoInit() {
#ifdef ESP32_CORE_3
  ledcAttach(SERVO_PIN, 50, 14);
#else
  ledcSetup(SERVO_CH, 50, 14);
  ledcAttachPin(SERVO_PIN, SERVO_CH);
#endif
}

void servoWrite(uint8_t deg) {
  if (deg > 180) deg = 180;
  // SG90：0.5 ms ~ 2.5 ms 对应 0° ~ 180°，周期 20 ms，14 bit = 16384
  uint32_t us   = 500UL + (uint32_t)deg * 2000UL / 180UL;
  uint32_t duty = us * 16384UL / 20000UL;
#ifdef ESP32_CORE_3
  ledcWrite(SERVO_PIN, duty);
#else
  ledcWrite(SERVO_CH, duty);
#endif
}

// -------------------- 蜂鸣器（S8050 高电平导通） --------------------
bool buzzerOn = false;

void buzzerApply(bool on, uint16_t freq) {
  if (on == buzzerOn) return;
  buzzerOn = on;
  if (BUZZER_PASSIVE) {
    if (on) tone(BUZZER_PIN, freq);
    else    noTone(BUZZER_PIN);
  } else {
    digitalWrite(BUZZER_PIN, on ? HIGH : LOW);
  }
}

// -------------------- 提示状态机 --------------------
uint8_t  alertType  = 0;      // 0 = 没有提示，1 = 门铃，2 = 敲门
uint32_t alertStart = 0;

bool     dnd         = false; // 免打扰
uint32_t statusUntil = 0;     // 免打扰切换后的闪灯截止时刻
uint32_t statusColor = 0;

uint8_t  servoAngle  = SERVO_REST_DEG;
uint8_t  servoTarget = SERVO_REST_DEG;
uint32_t lastServoStepAt = 0;

void startAlert(uint8_t type, uint32_t now) {
  alertType  = type;
  alertStart = now;
  Serial.print(F("[事件 "));
  Serial.print(type);
  Serial.print(F("] "));
  Serial.println(type == 1 ? F("门口按铃：青蓝灯 + 叮咚两声 + 举旗")
                           : F("敲门：暖黄灯 + 短促一声 + 举旗"));
}

void endAlert() {
  alertType = 0;
  buzzerApply(false, 0);
  setStrip(0);
  servoTarget = SERVO_REST_DEG;
}

void serviceAlert(uint32_t now) {
  if (!alertType) return;
  uint32_t t = now - alertStart;
  if (t >= ALERT_MS) { endAlert(); return; }

  // 蜂鸣器：统一用 4200 Hz（最响），把每声拉长：事件 1 两声各 500 ms（中间停 200 ms），事件 2 一声 300 ms
  bool bz;
  if (alertType == 1) bz = (t < 500) || (t >= 700 && t < 1200);
  else                bz = (t < 300);
  buzzerApply(bz, TONE_BUZZ);

  // 灯带：每 300 ms 闪一下（亮 150 / 灭 150）
  uint32_t color = (alertType == 1) ? COLOR_DOORBELL : COLOR_KNOCK;
  setStrip(((t % 300) < 150) ? color : 0);

  // 舵机：晚 200 ms 再举，举 3 s 后放回
  if (t >= FLAG_DELAY_MS) {
    servoTarget = (t < FLAG_DELAY_MS + FLAG_UP_MS) ? SERVO_UP_DEG : SERVO_REST_DEG;
  }
}

void serviceServo(uint32_t now) {
  if (servoAngle == servoTarget) return;
  if (now - lastServoStepAt < SERVO_STEP_MS) return;
  lastServoStepAt = now;
  if (servoAngle < servoTarget)
    servoAngle = (uint8_t)min((int)servoAngle + SERVO_STEP_DEG, (int)servoTarget);
  else
    servoAngle = (uint8_t)max((int)servoAngle - SERVO_STEP_DEG, (int)servoTarget);
  servoWrite(servoAngle);
}

// -------------------- 按键 --------------------
struct Btn {
  uint8_t  pin;
  bool     raw;       // 上一次原始读数
  bool     stable;    // 消抖后的状态
  uint32_t rawAt;     // 原始读数变化时刻
  uint32_t downAt;
  bool     longSent;
};

Btn btnDoorbell = {DOORBELL_PIN, HIGH, HIGH, 0, 0, false};
Btn btnMute     = {MUTE_PIN,     HIGH, HIGH, 0, 0, false};

uint8_t pollBtn(Btn &b, uint32_t now, uint32_t longMs);   // 先声明，免得 Arduino 自动原型把它放到 struct 前面

// 返回：0 无事件；1 短按（松手时出）；2 长按（到时间立刻出）
uint8_t pollBtn(Btn &b, uint32_t now, uint32_t longMs) {
  bool r = digitalRead(b.pin);
  if (r != b.raw) { b.raw = r; b.rawAt = now; }

  uint8_t ev = 0;
  if (now - b.rawAt >= 20 && r != b.stable) {   // 20 ms 消抖
    b.stable = r;
    if (r == LOW) { b.downAt = now; b.longSent = false; }
    else if (!b.longSent) ev = 1;
  }
  if (longMs && b.stable == LOW && !b.longSent && now - b.downAt >= longMs) {
    b.longSent = true;
    ev = 2;
  }
  return ev;
}

// -------------------- 声音（敲门） --------------------
bool soundActive() {
  bool level = digitalRead(SOUND_DO_PIN);
  return SOUND_ACTIVE_LOW ? (level == LOW) : (level == HIGH);
}

uint32_t soundSinceAt = 0;
bool     soundTiming  = false;
uint32_t lastKnockAt  = 0;
bool     lastDoLevel  = HIGH;

// ================= setup =================
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println(F("=== 看得见的门铃 · 单板有线版 ==="));

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(DOORBELL_PIN, INPUT_PULLUP);
  pinMode(MUTE_PIN, INPUT_PULLUP);
  pinMode(SOUND_DO_PIN, INPUT_PULLUP);

  strip.begin();
  strip.setBrightness(BRIGHT);
  strip.clear();
  strip.show();
  lastPixelColor = 0;

  COLOR_DOORBELL = strip.Color(0, 170, 255);
  COLOR_KNOCK    = strip.Color(255, 150, 20);
  COLOR_DND_ON   = strip.Color(120, 0, 255);
  COLOR_DND_OFF  = strip.Color(0, 255, 80);

  servoInit();
  servoWrite(SERVO_REST_DEG);

  // ---------- 开机自检：灯带 -> 蜂鸣 -> 舵机 ----------
  Serial.println(F("自检：灯带 -> 蜂鸣 -> 舵机"));
  setStrip(COLOR_DOORBELL); delay(1000); setStrip(0);
  buzzerApply(true, TONE_BUZZ); delay(250); buzzerApply(false, TONE_BUZZ); delay(120);
  servoWrite(SERVO_UP_DEG); delay(600);
  servoWrite(SERVO_REST_DEG); delay(600);
  servoAngle = servoTarget = SERVO_REST_DEG;

  lastKnockAt = millis();
  lastDoLevel = digitalRead(SOUND_DO_PIN);
  Serial.print(F("DO 空闲电平 = "));
  Serial.println(lastDoLevel ? F("HIGH") : F("LOW"));
  Serial.println(F("就绪：短按静音键=取消提示，长按 3 秒=切换免打扰"));
}

// ================= loop =================
void loop() {
  uint32_t now = millis();

  serviceAlert(now);
  serviceServo(now);

  // 没在提示时：免打扰切换后闪 0.5 s，其余时间灯带熄灭
  if (!alertType) {
    if ((int32_t)(statusUntil - now) > 0) setStrip(statusColor);
    else                                  setStrip(0);
  }

  // ---- 调试：DO 电平一变就打印，拧 LM393 旋钮时看串口 ----
  bool doLevel = digitalRead(SOUND_DO_PIN);
  if (doLevel != lastDoLevel) {
    lastDoLevel = doLevel;
    Serial.print(F("DO -> "));
    Serial.println(doLevel ? F("HIGH") : F("LOW"));
  }

  // ---- 敲门检测：DO 连续 5 ms 有声音就算，触发后锁 1.5 s ----
  if (!alertType && !dnd) {
    if (soundActive()) {
      if (!soundTiming) { soundTiming = true; soundSinceAt = now; }
      else if (now - soundSinceAt >= KNOCK_CONFIRM_MS && now - lastKnockAt >= KNOCK_LOCK_MS) {
        lastKnockAt = now;
        startAlert(2, now);
      }
    } else {
      soundTiming = false;
    }
  }

  // ---- 静音键：短按取消当前提示，长按 3 s 切免打扰 ----
  uint8_t evMute = pollBtn(btnMute, now, MUTE_LONG_MS);
  if (evMute == 1) {
    if (alertType) {
      Serial.println(F("静音：取消当前提示"));
      endAlert();
    }
  } else if (evMute == 2) {
    dnd = !dnd;
    Serial.print(F("免打扰："));
    Serial.println(dnd ? F("开") : F("关"));
    statusColor = dnd ? COLOR_DND_ON : COLOR_DND_OFF;
    statusUntil = now + 500;
  }

  // ---- 门口按键：事件 1 ----
  if (pollBtn(btnDoorbell, now, 0) == 1) {
    if (dnd)            Serial.println(F("门口按铃（免打扰中，忽略）"));
    else if (alertType) Serial.println(F("门口按铃（正在提示中，忽略）"));
    else                startAlert(1, now);
  }

  delay(5);
}