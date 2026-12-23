/*
 * display.cpp - TFT 状态显示实现（ESP32-S2 版）
 *
 * 未启用任何驱动时所有函数安全空转，不影响主程序运行。
 */

#include "display.h"
#include "peripherals.h"

#if defined(USE_TFT_ESPI)
  #include <TFT_eSPI.h>
  TFT_eSPI tft = TFT_eSPI();
  #define COL_BLACK   TFT_BLACK
  #define COL_WHITE   TFT_WHITE
  #define COL_GREEN   TFT_GREEN
  #define COL_RED     TFT_RED
  #define COL_BLUE    TFT_BLUE
  #define COL_YELLOW  TFT_YELLOW
  #define COL_GRAY    TFT_DARKGREY
#elif defined(USE_ST7735)
  #include <Adafruit_GFX.h>
  #include <Adafruit_ST7735.h>
  Adafruit_ST7735 tft = Adafruit_ST7735(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
  #define COL_BLACK   0x0000
  #define COL_WHITE   0xFFFF
  #define COL_GREEN   0x07E0
  #define COL_RED     0xF800
  #define COL_BLUE    0x001F
  #define COL_YELLOW  0xFFE0
  #define COL_GRAY    0x7BEF
#elif defined(USE_ILI9341)
  #include <Adafruit_GFX.h>
  #include <Adafruit_ILI9341.h>
  Adafruit_ILI9341 tft = Adafruit_ILI9341(PIN_TFT_CS, PIN_TFT_DC);
  #define COL_BLACK   0x0000
  #define COL_WHITE   0xFFFF
  #define COL_GREEN   0x07E0
  #define COL_RED     0xF800
  #define COL_BLUE    0x001F
  #define COL_YELLOW  0xFFE0
  #define COL_GRAY    0x7BEF
#endif

Display::Display(Axis& x, Axis& y, Axis& z, Axis& theta, Cutting& cutter)
    : _x(x), _y(y), _z(z), _theta(theta), _cutter(cutter),
      _initialized(false), _lastUpdate(0) {}

bool Display::init() {
#if defined(USE_TFT_ESPI) || defined(USE_ST7735) || defined(USE_ILI9341)
    // 硬件复位（仅当 RST 分配了有效 GPIO；-1 表示接 3.3V，不做软件复位）
    #if defined(PIN_TFT_RST) && (PIN_TFT_RST >= 0)
    pinMode(PIN_TFT_RST, OUTPUT);
    digitalWrite(PIN_TFT_RST, LOW);
    delay(20);
    digitalWrite(PIN_TFT_RST, HIGH);
    delay(20);
    #endif

    tft.init();
    tft.setRotation(0);
    tft.fillScreen(COL_BLACK);
    tft.setTextColor(COL_WHITE);
    tft.setTextSize(1);

    tft.setCursor(10, 40);
    tft.print(F("Wafer Scriber"));
    tft.setCursor(25, 60);
    tft.print(F("v2.0 ESP32-S2"));
    delay(1000);

    _initialized = true;
    return true;
#else
    Serial.println(F("[DISPLAY] 未启用屏幕驱动，TFT 关闭"));
    Serial.println(F("[DISPLAY] 如需启用，在 display.h 定义 USE_TFT_ESPI / USE_ST7735 / USE_ILI9341"));
    return false;
#endif
}

void Display::update() {
    if (!_initialized) return;
    if (millis() - _lastUpdate < 200) return;
    _lastUpdate = millis();
    refreshNow();
}

void Display::refreshNow() {
#if defined(USE_TFT_ESPI) || defined(USE_ST7735) || defined(USE_ILI9341)
    _drawStatus();
    _drawPosition();
    _drawLimitState();
#endif
}

void Display::_drawStatus() {
#if defined(USE_TFT_ESPI) || defined(USE_ST7735) || defined(USE_ILI9341)
    tft.fillRect(0, 0, TFT_WIDTH, 12, COL_BLUE);
    tft.setTextColor(COL_WHITE);
    tft.setCursor(2, 2);
    tft.print(F("READY"));
    tft.setCursor(70, 2);
    tft.print(millis() / 1000);
    tft.print('s');
#endif
}

void Display::_drawPosition() {
#if defined(USE_TFT_ESPI) || defined(USE_ST7735) || defined(USE_ILI9341)
    tft.setTextColor(COL_GREEN);
    tft.setCursor(2, 14); tft.print(F("X "));
    tft.setCursor(22, 14); tft.print(_x.getCurrentMM(), 1); tft.print(F("mm"));
    tft.setCursor(2, 26); tft.print(F("Y "));
    tft.setCursor(22, 26); tft.print(_y.getCurrentMM(), 1); tft.print(F("mm"));
    tft.setCursor(2, 38); tft.print(F("Z "));
    tft.setCursor(22, 38); tft.print(_z.getCurrentMM(), 2); tft.print(F("mm"));
    tft.setCursor(2, 50); tft.print(F("A "));
    tft.setCursor(22, 50); tft.print(_theta.getCurrentAngle(), 1); tft.print(F("deg"));
#endif
}

void Display::_drawLimitState() {
#if defined(USE_TFT_ESPI) || defined(USE_ST7735) || defined(USE_ILI9341)
    tft.setTextColor(COL_WHITE);
    tft.setCursor(72, 14); tft.print(F("Lim:"));
    tft.setCursor(72, 26);
    tft.setTextColor(_x.isLimitPressed() ? COL_RED : COL_GRAY); tft.print("X ");
    tft.setTextColor(_y.isLimitPressed() ? COL_RED : COL_GRAY); tft.print("Y ");
    tft.setTextColor(_z.isLimitPressed() ? COL_RED : COL_GRAY); tft.print("Z ");
    tft.setTextColor(_theta.isLimitPressed() ? COL_RED : COL_GRAY); tft.print("A");
#endif
}

Display::MenuAction Display::showMenu() {
    return MENU_NONE;
}
