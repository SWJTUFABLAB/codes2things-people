// 04_ui_test.ino
// SpinCoat Mini · 屏幕 + 5 键 + 电位器 联合测试（S2 Mini 修正版）
//
// 屏幕 1.8" ST7735，横屏 160x128：
//   CS=12, DC=11, RST=-1(接EN), SCK=9, MOSI=10, BL=3V3
// 5 键：上 1 / 下 2 / 左 3 / 右 17 / OK 18（另一脚公共 GND）
// 电位器：滑臂 4，两端 3V3 / GND
//
// 关键修正：
//   1) LOLIN S2 Mini 默认 SPI 是 SCK=7/MOSI=11，与这里 DC=11 冲突；
//      必须显式 SPI.begin(9, -1, 10, -1)。
//   2) S2 的 ADC 默认 13 位；这里 analogReadResolution(12) 固定 0~4095。
//   3) 百分比限制 0~100%，避免之前的 200% 问题。

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

#define TFT_SCK 9
#define TFT_MISO -1
#define TFT_MOSI 10
#define TFT_CS 12
#define TFT_DC 11
#define TFT_RST -1

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

const int KEY_PIN[5] = {1, 2, 3, 17, 18};
const char* KEY_NM[5] = {"U", "D", "L", "R", "OK"};
const int POT_PIN = 4;

bool lastKey[5] = {false, false, false, false, false};
int lastPot = -1;

void drawKey(int i, bool on) {
  const int x = 3 + i * 31, y = 26, w = 28, h = 22;

  tft.fillRect(x, y, w, h, on ? ST7735_GREEN : ST7735_BLACK);
  tft.drawRect(x, y, w, h, ST7735_WHITE);

  tft.setTextColor(on ? ST7735_BLACK : ST7735_WHITE);
  tft.setTextSize(1);
  tft.setCursor(x + (i == 4 ? 4 : 9), y + 7);
  tft.print(KEY_NM[i]);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  analogReadResolution(12);
  analogSetPinAttenuation(POT_PIN, ADC_11db);

  for (int i = 0; i < 5; i++) pinMode(KEY_PIN[i], INPUT_PULLUP);

  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, -1);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(3);
  tft.fillScreen(ST7735_BLACK);

  tft.fillRect(0, 0, 160, 20, ST7735_BLUE);
  tft.setCursor(6, 4);
  tft.setTextColor(ST7735_WHITE);
  tft.setTextSize(2);
  tft.print("INPUT");

  for (int i = 0; i < 5; i++) drawKey(i, false);

  tft.setTextSize(1);
  tft.setTextColor(ST7735_WHITE);
  tft.setCursor(4, 56);
  tft.print("POT");
  tft.drawRect(4, 70, 152, 18, ST7735_WHITE);

  Serial.println("UI test ready");
}

void loop() {
  for (int i = 0; i < 5; i++) {
    bool on = (digitalRead(KEY_PIN[i]) == LOW);
    if (on != lastKey[i]) {
      lastKey[i] = on;
      delay(20);
      drawKey(i, on);

      Serial.print(on ? "DOWN " : "UP   ");
      Serial.println(KEY_NM[i]);
    }
  }

  int v = analogRead(POT_PIN);
  if (abs(v - lastPot) > 25) {
    lastPot = v;

    int w = map(v, 0, 4095, 0, 148);
    w = constrain(w, 0, 148);
    tft.fillRect(6, 72, 148, 14, ST7735_BLACK);
    tft.fillRect(6, 72, w, 14, ST7735_CYAN);

    tft.fillRect(4, 96, 152, 14, ST7735_BLACK);
    tft.setTextSize(2);
    tft.setTextColor(ST7735_YELLOW);
    tft.setCursor(4, 96);

    int pct = (int)((long)v * 100 / 4095);
    pct = constrain(pct, 0, 100);
    tft.print(pct);
    tft.print("%");
  }

  delay(5);
}
