/*
 * ============================================================
 *  中期项目：心率感应的呼吸灯（6 色经典彩虹 · 平滑呼吸版）
 *  主控：LOLIN ESP32-S2 Mini（紫色小板，ESP32-S2 芯片）
 *  传感器：MAX30102 心率/血氧模块（I2C，4 根线）
 *  灯：WS2812B 环形 RGB 灯（8 颗）
 *
 *  效果：手指轻放传感器上 -> 灯环亮起，按最经典的 6 色彩虹
 *        （红->橙->黄->绿->蓝->紫）一种一种慢慢换，
 *        每换一种颜色前先平滑地暗下去、再平滑地亮起来（呼吸感）。
 *        换色发生在亮度最暗的那一刻，几乎看不到跳变，流畅自然。
 *        手指拿开 -> 熄灭。
 *
 *  本版改动：颜色减到最少够用的 6 色经典彩虹；换色藏在最暗处，
 *            既保留彩虹色又不晃眼、不突兀。
 *  注意：手指要"轻轻搭"在传感器上，不要用力压。
 * ============================================================
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_NeoPixel.h>

#define PIN_SDA    33       // 传感器 SDA -> GPIO33
#define PIN_SCL    35       // 传感器 SCL -> GPIO35
#define PIN_LED    2        // 灯环 DIN  -> GPIO2
#define NUM_LEDS   8
#define MAX_ADDR   0x57

Adafruit_NeoPixel ring(NUM_LEDS, PIN_LED, NEO_GRB + NEO_KHZ800);

// ---------- 经典 6 色彩虹，一种一种换 ----------
const byte RAINBOW[6][3] = {
  {255,   0,   0},   // 红
  {255, 128,   0},   // 橙
  {255, 255,   0},   // 黄
  {  0, 255,   0},   // 绿
  {  0,   0, 255},   // 蓝
  {160,   0, 255}    // 紫
};
const int COLOR_COUNT = 6;

// ---------- 可调参数 ----------
const int   IR_MIN        = 8000;    // 有手指门槛
const unsigned long BREATH_MS = 2000; // 每种颜色"亮-暗"一次的时长，越大越慢越柔
const int   MAX_BRIGHT    = 200;     // 呼吸最亮时的亮度

// ---------- 内部变量 ----------
unsigned long breathStart = 0;      // 当前这次呼吸开始的时间
int colorIndex = 0;                  // 当前颜色
bool fingerOn = false;
unsigned long lastReport = 0;

void maxWrite(byte reg, byte val) {
  Wire.beginTransmission(MAX_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

byte maxPartID() {
  Wire.beginTransmission(MAX_ADDR);
  Wire.write(0xFF);
  Wire.endTransmission(false);
  Wire.requestFrom(MAX_ADDR, (uint8_t)1);
  return Wire.available() ? Wire.read() : 0;
}

long readIR() {
  Wire.beginTransmission(MAX_ADDR);
  Wire.write(0x07);                 // FIFO_DATA
  Wire.endTransmission(false);
  Wire.requestFrom(MAX_ADDR, (uint8_t)6);
  if (Wire.available() < 6) return 0;
  Wire.read(); Wire.read(); Wire.read();   // 丢掉 RED 三字节
  long ir = ((long)Wire.read() << 16) | ((long)Wire.read() << 8) | Wire.read();
  return ir & 0x3FFFF;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  ring.begin();
  ring.setBrightness(255);
  ring.clear();
  ring.show();

  byte id = maxPartID();
  Serial.print("MAX30102 Part ID = 0x");
  Serial.println(id, HEX);

  maxWrite(0x09, 0x03);   // 开红光+红外 LED
  maxWrite(0x0A, 0x0F);   // 红光 LED 电流
  maxWrite(0x0C, 0x0F);   // 红外 LED 电流调足
  maxWrite(0x08, 0x4F);   // FIFO：平均 4 次
  maxWrite(0x0D, 0x03);   // 连续采样模式

  Serial.println("6 色经典彩虹呼吸版就绪，手指轻放在传感器窗口上。");
}

void loop() {
  long ir = readIR();
  unsigned long now = millis();
  bool nowOn = (ir > IR_MIN);

  // 手指刚放上去：从第一种颜色(红)开始新一轮
  if (nowOn && !fingerOn) {
    breathStart = now;
    colorIndex = 0;
    Serial.println("手指放上，6 色彩虹开始呼吸");
  }
  fingerOn = nowOn;

  byte r = 0, g = 0, b = 0;
  if (fingerOn) {
    unsigned long elapsed = now - breathStart;
    // 每过 BREATH_MS 换一种颜色；换色正好发生在呼吸最暗的边界
    int nextColor = (int)(elapsed / BREATH_MS) % COLOR_COUNT;
    if (nextColor != colorIndex) {
      colorIndex = nextColor;
      Serial.print("换成颜色：");
      Serial.println(colorIndex);
    }
    // 余弦曲线：0 -> 最亮 -> 0，平滑呼吸
    float phase = (float)(elapsed % BREATH_MS) / (float)BREATH_MS;
    float level = 0.5 - 0.5 * cos(2.0 * 3.14159265 * phase);
    int bright = (int)(level * MAX_BRIGHT);
    r = (byte)((int)RAINBOW[colorIndex][0] * bright / 255);
    g = (byte)((int)RAINBOW[colorIndex][1] * bright / 255);
    b = (byte)((int)RAINBOW[colorIndex][2] * bright / 255);
  }
  for (int i = 0; i < NUM_LEDS; i++) {
    ring.setPixelColor(i, ring.Color(r, g, b));
  }
  ring.show();

  if (now - lastReport > 3000) {
    lastReport = now;
    Serial.print("IR=");
    Serial.println(ir);
  }

  delay(10);
}
