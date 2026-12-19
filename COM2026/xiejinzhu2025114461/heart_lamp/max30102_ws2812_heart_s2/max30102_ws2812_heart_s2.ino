/*
 * 中期项目：心率驱动的呼吸灯（彩虹轮换版）
 * 主控：LOLIN ESP32-S2 Mini
 * 传感器：MAX30102 心率/血氧模块（I2C，4 根线）
 * 灯：WS2812B 环形 RGB 灯（8 颗）
 * 效果：每感到一次脉搏 -> 灯环亮一下再缓缓熄灭
 *      每跳一次换一个颜色：红 -> 橙 -> 黄 -> 绿 -> 蓝 -> 紫 -> 循环
 * 需要装的库：Adafruit NeoPixel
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

// 彩虹轮换：6 种颜色，每跳一次换一个
const byte RAINBOW[6][3] = {
  {255,   0,   0},   // 红
  {255, 128,   0},   // 橙
  {255, 255,   0},   // 黄
  {  0, 255,   0},   // 绿
  {  0,   0, 255},   // 蓝
  {160,   0, 255}    // 紫
};
int colorIndex = 0;

const int  IR_MIN       = 20000;   // IR 低于此值 = 没放手指
const int  BEAT_RISE    = 8000;    // 比平均值高出多少算一次脉搏
const int  BEAT_GAP_MS  = 350;     // 两次心跳最小间隔
const int  FADE_STEP    = 6;       // 每轮亮度下降多少

const int W = 20;
long buf[W];
int bi = 0;
bool bufFull = false;
unsigned long lastBeat = 0;
unsigned long lastReport = 0;
int flash = 0;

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
  ring.setBrightness(160);
  ring.clear();
  ring.show();

  byte id = maxPartID();
  Serial.print("MAX30102 Part ID = 0x");
  Serial.println(id, HEX);

  maxWrite(0x09, 0x03);   // 开红光+红外 LED
  maxWrite(0x0A, 0x2F);   // LED 电流
  maxWrite(0x08, 0x4F);   // FIFO：平均 4 次
  maxWrite(0x0D, 0x03);   // 连续采样模式

  Serial.println("就绪，把手指轻轻按在传感器窗口上。每跳一次换一个颜色。");
}

void loop() {
  long ir = readIR();
  unsigned long now = millis();

  buf[bi] = ir;
  bi = (bi + 1) % W;
  if (!bufFull && bi == 0) bufFull = true;

  if (bufFull && ir > IR_MIN) {
    long sum = 0;
    for (int i = 0; i < W; i++) sum += buf[i];
    long avg = sum / W;
    if (ir > avg + BEAT_RISE && now - lastBeat > BEAT_GAP_MS) {
      lastBeat = now;
      flash = 255;                          // 检测到一次心跳 -> 灯亮起
      colorIndex = (colorIndex + 1) % 6;    // 换下一个颜色
      Serial.println("检测到一次心跳");
    }
  }

  if (flash > 0) flash -= FADE_STEP;   // 缓缓熄灭
  byte r = (byte)((int)RAINBOW[colorIndex][0] * flash / 255);
  byte g = (byte)((int)RAINBOW[colorIndex][1] * flash / 255);
  byte b = (byte)((int)RAINBOW[colorIndex][2] * flash / 255);
  for (int i = 0; i < NUM_LEDS; i++) {
    ring.setPixelColor(i, ring.Color(r, g, b));
  }
  ring.show();

  delay(8);
}
