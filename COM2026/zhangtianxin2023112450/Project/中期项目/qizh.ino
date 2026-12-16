/*
 * 律动流光 · 桌面音乐节奏氛围灯
 * 主控：ESP32-S2 Mini
 * 外设：LM393 声音模块 / WS2812B 灯带(10灯) / 轻触按键 x2
 *
 * Arduino IDE 设置：
 *   开发板       = LOLIN S2 Mini（没有就选 ESP32S2 Dev Module）
 *   USB CDC On Boot = Enabled
 *   依赖库       = Adafruit NeoPixel
 */

#include <Adafruit_NeoPixel.h>
#include <Preferences.h>
#include <math.h>

// ================= 可调参数 =================
#define LED_PIN        4
#define NUM_LEDS       10
#define BTN_MODE_PIN   2
#define BTN_COLOR_PIN  3
#define SOUND_PIN      1

const uint8_t  BRIGHT_TABLE[5] = {15, 40, 80, 120, 150};
const uint16_t DEBOUNCE_MS     = 50;
const uint16_t LONG_MS         = 600;
// ===========================================

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
Preferences prefs;

// 7 种颜色：红 橙 暖黄 绿 青蓝 紫 白
const uint32_t PALETTE[] = {
  strip.Color(255,   0,   0),
  strip.Color(255, 110,   0),
  strip.Color(255, 210,   0),
  strip.Color(  0, 255,  80),
  strip.Color(  0, 170, 255),
  strip.Color(120,   0, 255),
  strip.Color(255, 255, 255)
};
const uint8_t PAL_N = sizeof(PALETTE) / sizeof(PALETTE[0]);

uint8_t mode     = 0;    // 0呼吸 1律动 2常亮 3彩虹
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

uint8_t btnEvent(Btn &b) {
  bool r = digitalRead(b.pin);
  uint32_t now = millis();

  if (r != b.lastRead) {
    b.lastRead = r;
    b.lastChange = now;
  }

  if (now - b.lastChange >= DEBOUNCE_MS && r != b.stable) {
    b.stable = r;
    if (b.stable == LOW) {
      b.pressStart = now;
      b.longFired = false;
    } else {
      return b.longFired ? 0 : 1;
    }
  }

  if (b.stable == LOW && !b.longFired && now - b.pressStart >= LONG_MS) {
    b.longFired = true;
    return 2;
  }
  return 0;
}

// 按比例缩放颜色亮度
uint32_t scaleColor(uint32_t color, uint8_t v) {
  uint8_t r = (uint8_t)(((color >> 16) & 0xFF) * v / 255);
  uint8_t g = (uint8_t)(((color >> 8)  & 0xFF) * v / 255);
  uint8_t b = (uint8_t)((color & 0xFF) * v / 255);
  return strip.Color(r, g, b);
}

// ---------- 灯光效果 ----------
void effBreath() {
  float t = (millis() % 3200) / 3200.0f;
  uint8_t v = (uint8_t)(127.5f * (1.0f - cosf(2 * PI * t)));
  v = 15 + (uint16_t)v * 240 / 255;
  uint32_t c = scaleColor(PALETTE[colorIdx], v);
  strip.fill(c);
}

void effStatic() {
  strip.fill(PALETTE[colorIdx]);
}

void effRainbow() {
  static uint8_t hue = 0;
  static uint32_t last = 0;
  if (millis() - last >= 20) {
    last = millis();
    hue++;
  }
  for (int i = 0; i < NUM_LEDS; i++) {
    uint32_t c = strip.ColorHSV(hue + i * 8, 255, 255);
    strip.setPixelColor(i, c);
  }
}

void effRhythm() {
  static float baseline = 1650.0f;
  static float peak     = 200.0f;
  static float level    = 0.0f;

  int raw = analogRead(SOUND_PIN);
  baseline = baseline * 0.995f + (float)raw * 0.005f;
  float dev = fabsf((float)raw - baseline);

  peak = peak * 0.9995f;
  if (dev > peak) peak = dev;
  if (peak < 80)  peak = 80;

  level = level * 0.82f;
  if (dev > level) level = dev;

  uint8_t v = (uint8_t)constrain(level / peak * 255.0f, 0, 255);
  v = 20 + (uint16_t)v * 235 / 255;

  uint32_t c = scaleColor(PALETTE[colorIdx], v);
  strip.fill(c);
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

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  strip.begin();
  strip.setBrightness(0);
  strip.clear();
  strip.show();

  prefs.begin("lamp", false);
  mode     = prefs.getUChar("mode",   0) % 4;
  colorIdx = prefs.getUChar("color",  0) % PAL_N;
  uint8_t b = prefs.getUChar("bright", 3);
  brightLv = (b > 4) ? 4 : b;
  prefs.end();

  // 软启动渐亮
  uint8_t target = BRIGHT_TABLE[brightLv];
  for (int i = 0; i <= target; i += 2) {
    strip.setBrightness(i);
    strip.fill(PALETTE[colorIdx]);
    strip.show();
    delay(6);
  }
  strip.setBrightness(target);

  Serial.println("Ready");
}

// ---------- 主循环 ----------
void loop() {
  uint8_t e1 = btnEvent(btnMode);
  if (e1 == 1) {
    mode = (mode + 1) % 4;
    saveState();
    Serial.print("mode = "); Serial.println(mode);
  } else if (e1 == 2) {
    lampOn = !lampOn;
    Serial.print("lamp = "); Serial.println(lampOn ? "on" : "off");
  }

  uint8_t e2 = btnEvent(btnColor);
  if (e2 == 1) {
    colorIdx = (colorIdx + 1) % PAL_N;
    saveState();
    Serial.print("color = "); Serial.println(colorIdx);
  } else if (e2 == 2) {
    brightLv = (brightLv + 1) % 5;
    strip.setBrightness(BRIGHT_TABLE[brightLv]);
    saveState();
    Serial.print("bright = "); Serial.println(BRIGHT_TABLE[brightLv]);
  }

  if (!lampOn) {
    strip.clear();
    strip.show();
    delay(10);
    return;
  }

  switch (mode) {
    case 0: effBreath();  break;
    case 1: effRhythm();  break;
    case 2: effStatic();  break;
    case 3: effRainbow(); break;
  }
  strip.show();
  delay(10);
}
