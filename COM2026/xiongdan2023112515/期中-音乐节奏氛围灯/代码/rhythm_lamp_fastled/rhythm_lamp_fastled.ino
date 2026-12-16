/*
 * 律动流光 · 桌面音乐节奏氛围灯
 * 主控：ESP32-S2 Mini
 * 外设：LM393 声音模块 / WS2812B 灯带(10灯) / 轻触按键 x2
 *
 * Arduino IDE 设置：
 *   开发板       = LOLIN S2 Mini（没有就选 ESP32S2 Dev Module）
 *   USB CDC On Boot = Enabled   ← 不开串口会是空的
 *   依赖库       = FastLED
 */

#include <FastLED.h>
#include <Preferences.h>
#include <math.h>

// ================= 可调参数 =================
#define LED_PIN        4     // 灯带 DIN
#define NUM_LEDS       10    // 实际灯珠数，改这里
#define BTN_MODE_PIN   2     // 按键A：切模式
#define BTN_COLOR_PIN  3     // 按键B：切颜色 / 切亮度
#define SOUND_PIN      1     // 声音模块 AO，S2 的 ADC1_CH0

const uint8_t  BRIGHT_TABLE[5] = {15, 40, 80, 120, 150}; // 5 档总亮度
const uint16_t DEBOUNCE_MS     = 50;   // 裸开关抖动大，50ms
const uint16_t LONG_MS         = 600;  // 长按判定
// ===========================================

CRGB leds[NUM_LEDS];
Preferences prefs;

// 7 种颜色：红 橙 暖黄 绿 青蓝 紫 白
const CRGB PALETTE[] = {
  CRGB(255,   0,   0),
  CRGB(255, 110,   0),
  CRGB(255, 210,   0),
  CRGB(  0, 255,  80),
  CRGB(  0, 170, 255),
  CRGB(120,   0, 255),
  CRGB(255, 255, 255)
};
const uint8_t PAL_N = sizeof(PALETTE) / sizeof(CRGB);

uint8_t mode     = 0;   // 0呼吸 1律动 2常亮 3红光警示
uint8_t colorIdx = 0;
uint8_t brightLv = 3;
bool    lampOn   = true;

// ---------- 按键状态机 ----------
struct Btn {
  uint8_t  pin;
  bool     lastRead;
  bool     stable;
  uint32_t lastChange;
  uint32_t pressStart;
  bool     longFired;
};

Btn btnMode  = {BTN_MODE_PIN,  HIGH, HIGH, 0, 0, false};
Btn btnColor = {BTN_COLOR_PIN, HIGH, HIGH, 0, 0, false};

// 返回 0=无事件  1=短按  2=长按（按住超过 LONG_MS 只触发一次）
uint8_t btnEvent(Btn &b) {
  bool r = digitalRead(b.pin);
  uint32_t now = millis();

  if (r != b.lastRead) {          // 电平变了，重新计时
    b.lastRead = r;
    b.lastChange = now;
  }

  if (now - b.lastChange >= DEBOUNCE_MS && r != b.stable) {
    b.stable = r;
    if (b.stable == LOW) {        // 按下
      b.pressStart = now;
      b.longFired = false;
    } else {                      // 松开
      return b.longFired ? 0 : 1;
    }
  }

  if (b.stable == LOW && !b.longFired && now - b.pressStart >= LONG_MS) {
    b.longFired = true;
    return 2;
  }
  return 0;
}

// ---------- 灯光效果 ----------
void effBreath() {
  float t = (millis() % 3200) / 3200.0f;        // 3.2 秒一个循环
  uint8_t v = (uint8_t)(127.5f * (1.0f - cosf(2 * PI * t))); // 0~255
  v = 15 + (uint16_t)v * 240 / 255;             // 留 15 的底，不灭
  CRGB c = PALETTE[colorIdx];
  c.nscale8_video(v);
  fill_solid(leds, NUM_LEDS, c);
}

void effStatic() {
  fill_solid(leds, NUM_LEDS, PALETTE[colorIdx]);
}

// 模式 3：红光警示，整条灯带红色常亮，不随颜色键改变
void effAlert() {
  fill_solid(leds, NUM_LEDS, CRGB(255, 0, 0));
}

void effRhythm() {
  static float baseline = 1650.0f;  // 3.3V 供电时静态偏置大约在这
  static float peak     = 200.0f;
  static float level    = 0.0f;

  int raw = analogRead(SOUND_PIN);

  // 1. 慢速跟踪直流偏置，把 1.6V 左右的底噪扣掉
  baseline = baseline * 0.995f + (float)raw * 0.005f;

  // 2. 取交流幅度
  float dev = fabsf((float)raw - baseline);

  // 3. 自适应峰值：现场声音大就自动抬高，避免一直顶满
  peak = peak * 0.9995f;
  if (dev > peak) peak = dev;
  if (peak < 80)  peak = 80;

  // 4. 峰值保持 + 快速衰减，做出“咚”的节奏感
  level = level * 0.82f;
  if (dev > level) level = dev;

  uint8_t v = (uint8_t)constrain(level / peak * 255.0f, 0, 255);
  v = 20 + (uint16_t)v * 235 / 255;

  CRGB c = PALETTE[colorIdx];
  c.nscale8_video(v);
  fill_solid(leds, NUM_LEDS, c);
}

// ---------- 状态记忆 ----------
void saveState() {
  prefs.begin("lamp", false);
  prefs.putUChar("mode",   mode);
  prefs.putUChar("color",  colorIdx);
  prefs.putUChar("bright", brightLv);
  prefs.end();
}

// ---------- 初始化 ----------
void setup() {
  Serial.begin(115200);

  pinMode(BTN_MODE_PIN,  INPUT_PULLUP);
  pinMode(BTN_COLOR_PIN, INPUT_PULLUP);

  // S2 的 ADC 默认是 13 位(0~8191)，这里强制改成 12 位(0~4095)
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);   // 量程约 0~3.3V

  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(0);
  FastLED.clear(true);

  prefs.begin("lamp", false);
  mode     = prefs.getUChar("mode",   0) % 4;
  colorIdx = prefs.getUChar("color",  0) % PAL_N;
  uint8_t b = prefs.getUChar("bright", 3);
  brightLv = (b > 4) ? 4 : b;
  prefs.end();

  // 软启动：从 0 渐亮
  uint8_t target = BRIGHT_TABLE[brightLv];
  for (int i = 0; i <= target; i += 2) {
    FastLED.setBrightness(i);
    fill_solid(leds, NUM_LEDS, PALETTE[colorIdx]);
    FastLED.show();
    delay(6);
  }
  FastLED.setBrightness(target);

  Serial.println("Ready");
}

// ---------- 主循环 ----------
void loop() {
  // 按键A：短按切模式，长按开关灯
  uint8_t e1 = btnEvent(btnMode);
  if (e1 == 1) {
    mode = (mode + 1) % 4;
    saveState();
    Serial.print("mode = "); Serial.println(mode);
  } else if (e1 == 2) {
    lampOn = !lampOn;
    Serial.print("lamp = "); Serial.println(lampOn ? "on" : "off");
  }

  // 按键B：短按切颜色，长按切亮度
  uint8_t e2 = btnEvent(btnColor);
  if (e2 == 1) {
    colorIdx = (colorIdx + 1) % PAL_N;
    saveState();
    Serial.print("color = "); Serial.println(colorIdx);
  } else if (e2 == 2) {
    brightLv = (brightLv + 1) % 5;
    FastLED.setBrightness(BRIGHT_TABLE[brightLv]);
    saveState();
    Serial.print("bright = "); Serial.println(BRIGHT_TABLE[brightLv]);
  }

  if (!lampOn) {
    FastLED.clear(true);
    delay(10);
    return;
  }

  switch (mode) {
    case 0: effBreath();  break;
    case 1: effRhythm();  break;
    case 2: effStatic();  break;
    case 3: effAlert();   break;
  }
  FastLED.show();
  delay(10);
}
