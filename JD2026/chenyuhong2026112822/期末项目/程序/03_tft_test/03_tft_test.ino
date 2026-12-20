// 03_tft_test.ino
// 1.8" ST7735 (128x160) 点屏测试 · S2 Mini
//
// 重要：LOLIN S2 Mini 的默认 SPI 是 SCK=7 / MOSI=11 / MISO=9 / SS=12；
// 本项目的屏幕接的是 SCK=9 / MOSI=10 / CS=12 / DC=11，
// 所以必须显式调用 SPI.begin(9, -1, 10, -1)，否则默认 SPI 会和 DC/MOSI 冲突。
//
// 接线（屏脚 -> S2 Mini）：
//   GND -> GND
//   VCC -> 3V3
//   SCL/SCK -> GPIO 9
//   SDA/MOSI -> GPIO 10
//   RES/RST -> EN       （代码里填 -1，靠上电复位）
//   DC/RS -> GPIO 11
//   CS -> GPIO 12
//   BL/LED -> 3V3       （背光常亮）
//
// 库：Adafruit ST7735 and ST7789 Library + Adafruit GFX Library
// 颜色/偏移不对：把 initR 的参数依次换成 GREENTAB / REDTAB / BLACKTAB。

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

uint32_t lastTick = 0;
int counter = 0;

void setup() {
  Serial.begin(115200);
  delay(800);
  Serial.println("TFT test start");

  // 必须用自己的 SCK/MOSI 启动 SPI，再让库初始化。
  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, -1);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(3);          // 3 = 横屏 160x128（与 04_ui_test 一致）
  tft.fillScreen(ST7735_BLACK);

  tft.fillRect(0, 0, 160, 22, ST7735_BLUE);
  tft.setCursor(6, 5);
  tft.setTextColor(ST7735_WHITE);
  tft.setTextSize(2);
  tft.print("SpinCoat");

  const uint16_t colors[8] = {
    ST7735_RED, ST7735_GREEN, ST7735_BLUE, ST7735_YELLOW,
    ST7735_MAGENTA, ST7735_CYAN, ST7735_WHITE, ST7735_BLACK
  };
  for (int i = 0; i < 8; i++) {
    tft.fillRect(i * 20, 24, 20, 16, colors[i]);
  }

  tft.setTextSize(1);
  tft.setTextColor(ST7735_WHITE);
  tft.setCursor(4, 50);
  tft.print("SPI OK  CS=12 DC=11");
  tft.setCursor(4, 64);
  tft.print("SCK=9 MOSI=10");

  Serial.println("init done");
}

void loop() {
  if (millis() - lastTick > 500) {
    lastTick = millis();
    counter++;

    tft.fillRect(4, 84, 150, 20, ST7735_BLACK);
    tft.setTextSize(2);
    tft.setTextColor(ST7735_YELLOW);
    tft.setCursor(4, 86);
    tft.print("run ");
    tft.print(counter);
  }
}
