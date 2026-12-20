/*
 * ============================================================
 *  中期项目：心率驱动的呼吸灯 —— 备用版
 *  适用：如果你的心率传感器是 3 根线的模拟脉搏传感器
 *        （VCC / GND / OUT，OUT 输出模拟电压）
 *
 *  主控：LOLIN ESP32-S2 Mini
 *  灯：WS2812B 环形 RGB 灯（8 颗）
 *
 *  和 MAX30102 版的区别：这个传感器不用 I2C，直接用模拟口读电压。
 *  需要装的库：Adafruit NeoPixel
 * ============================================================
 */

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define PIN_SENSOR 1        // 传感器 OUT -> GPIO1（模拟输入 ADC）
#define PIN_LED    2        // 灯环 DIN  -> GPIO2
#define NUM_LEDS   8

Adafruit_NeoPixel ring(NUM_LEDS, PIN_LED, NEO_GRB + NEO_KHZ800);

// ---------- 可调参数 ----------
const int THRESHOLD     = 1900;   // 脉搏波峰阈值（0~4095），串口看波形后调整
const int BEAT_GAP_MS   = 350;    // 两次心跳最小间隔
const int FADE_STEP     = 6;

unsigned long lastBeat = 0;
int flash = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SENSOR, INPUT);

  ring.begin();
  ring.setBrightness(160);
  ring.clear();
  ring.show();

  Serial.println("模拟脉搏传感器就绪。把手指放到传感器上，打开串口监视器看数值。");
}

void loop() {
  int value = analogRead(PIN_SENSOR);
  unsigned long now = millis();

  // 每秒打印一次数值，方便你调 THRESHOLD 阈值
  static unsigned long lastPrint = 0;
  if (now - lastPrint > 1000) {
    lastPrint = now;
    Serial.print("传感器读数 = ");
    Serial.println(value);
  }

  // 读数超过阈值 = 一次脉搏跳动
  if (value > THRESHOLD && now - lastBeat > BEAT_GAP_MS) {
    lastBeat = now;
    flash = 255;
    Serial.println("检测到一次心跳");
  }

  if (flash > 0) flash -= FADE_STEP;
  for (int i = 0; i < NUM_LEDS; i++) {
    ring.setPixelColor(i, ring.Color(flash, flash / 6, flash / 12));
  }
  ring.show();

  delay(8);
}
