/*
 * display.cpp - TFT 显示实现
 * 
 * 说明：
 *   - 实际使用前需安装 Adafruit_GFX 和对应驱动库
 *   - 屏幕初始化失败时所有函数静默返回，不影响主程序
 *   - 这样即使没插屏幕也能正常运行
 */

#include "display.h"

// 条件编译：只有定义了驱动才引入库
#if defined(USE_ST7735)
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
Adafruit_ST7735 tft = Adafruit_ST7735(PIN_TFT_CS, PIN_TFT_DC, -1);  // RST 接 3.3V
#elif defined(USE_ILI9341)
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
Adafruit_ILI9341 tft = Adafruit_ILI9341(PIN_TFT_CS, PIN_TFT_DC);
#endif

// 颜色定义（RGB565）
#define COL_BLACK       0x0000
#define COL_WHITE       0xFFFF
#define COL_GREEN       0x07E0
#define COL_RED         0xF800
#define COL_BLUE        0x001F
#define COL_YELLOW      0xFFE0
#define COL_GRAY        0x7BEF

Display::Display(Axis& x, Axis& y, Axis& z, Axis& theta, Cutting& cutter)
    : _x(x), _y(y), _z(z), _theta(theta), _cutter(cutter),
      _initialized(false), _lastUpdate(0) {}

bool Display::init() {
#if defined(USE_ST7735) || defined(USE_ILI9341)
    // 如果 RST 引脚配置了，先复位屏幕
    #ifdef PIN_TFT_RST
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
    
    _initialized = true;
    
    // 开机画面
    tft.setCursor(10, 40);
    tft.print(F("Wafer Scriber"));
    tft.setCursor(25, 60);
    tft.print(F("v1.0"));
    delay(1000);
    
    return true;
#else
    // 未配置驱动，不启用
    Serial.println(F("[DISPLAY] 未配置屏幕驱动，TFT 禁用"));
    Serial.println(F("[DISPLAY] 如需启用，在 display.h 中定义 USE_ST7735 或 USE_ILI9341"));
    return false;
#endif
}

void Display::update() {
    if (!_initialized) return;
    
    // 每 200ms 刷新一次（避免刷新太快卡顿）
    if (millis() - _lastUpdate < 200) return;
    _lastUpdate = millis();
    
    refreshNow();
}

void Display::refreshNow() {
#if defined(USE_ST7735) || defined(USE_ILI9341)
    _drawStatus();
    _drawPosition();
    _drawLimitState();
    _drawPeriphState();
#endif
}

void Display::_drawStatus() {
    tft.fillRect(0, 0, TFT_WIDTH, 12, COL_BLUE);
    tft.setTextColor(COL_WHITE);
    tft.setCursor(2, 2);
    tft.print(F("READY"));
    tft.setCursor(60, 2);
    tft.print(millis() / 1000);
    tft.print('s');
}

void Display::_drawPosition() {
    tft.setTextColor(COL_GREEN);
    tft.setCursor(2, 14);
    tft.print(F("X "));
    tft.setCursor(20, 14);
    tft.print(_x.getCurrentMM(), 1);
    tft.print(F("mm"));
    
    tft.setCursor(2, 26);
    tft.print(F("Y "));
    tft.setCursor(20, 26);
    tft.print(_y.getCurrentMM(), 1);
    tft.print(F("mm"));
    
    tft.setCursor(2, 38);
    tft.print(F("Z "));
    tft.setCursor(20, 38);
    tft.print(_z.getCurrentMM(), 2);
    tft.print(F("mm"));
    
    tft.setCursor(2, 50);
    tft.print(F("A "));
    tft.setCursor(20, 50);
    tft.print(_theta.getCurrentAngle(), 1);
    tft.print(F("deg"));
}

void Display::_drawLimitState() {
    tft.setCursor(70, 14);
    tft.print(F("Lim:"));
    
    tft.setTextColor(_x.isLimitPressed() ? COL_RED : COL_GRAY);
    tft.setCursor(70, 26);
    tft.print("X");
    tft.setTextColor(_y.isLimitPressed() ? COL_RED : COL_GRAY);
    tft.print("Y");
    tft.setTextColor(_z.isLimitPressed() ? COL_RED : COL_GRAY);
    tft.print("Z");
    tft.setTextColor(_theta.isLimitPressed() ? COL_RED : COL_GRAY);
    tft.print("A");
}

void Display::_drawPeriphState() {
    tft.setTextColor(COL_YELLOW);
    tft.setCursor(2, 140);
    tft.print(F("Pump:"));
    tft.print(F("off"));
}

Display::MenuAction Display::showMenu() {
#if defined(USE_ST7735) || defined(USE_ILI9341)
    // 简单静态菜单，摇杆控制选择
    tft.fillScreen(COL_BLACK);
    tft.setTextColor(COL_WHITE);
    tft.setCursor(10, 10);
    tft.print(F("[1] Home    [2] Jog"));
    tft.setCursor(10, 25);
    tft.print(F("[3] Start Cut [4] Stop"));
    
    // 等待摇杆按钮
    // 这里简化：实际需要结合 joystick 模块
    return MENU_NONE;
#else
    return MENU_NONE;
#endif
}
