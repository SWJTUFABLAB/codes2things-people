/*
 * display.h - TFT 状态显示（ESP32-S2 版）
 *
 * ESP32-S2 有 4 MB Flash / 320 KB SRAM，可放心启用 TFT 界面。
 * 默认不启用；需要时取消下方一行的注释并安装对应库：
 *   - TFT_eSPI（推荐，ESP32 原生支持，速度快）
 *   - 或 Adafruit_ST7735 / Adafruit_ILI9341 + Adafruit_GFX
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include "config.h"
#include "axis.h"
#include "cutting.h"

// 启用开关（按需取消注释）
// #define USE_TFT_ESPI
// #define USE_ST7735
// #define USE_ILI9341

#define TFT_WIDTH   128
#define TFT_HEIGHT  160

class Display {
public:
    Display(Axis& x, Axis& y, Axis& z, Axis& theta, Cutting& cutter);

    bool init();
    void update();
    void refreshNow();

    enum MenuAction { MENU_NONE, MENU_HOME, MENU_CUT, MENU_STOP };
    MenuAction showMenu();

private:
    Axis& _x;
    Axis& _y;
    Axis& _z;
    Axis& _theta;
    Cutting& _cutter;

    bool _initialized;
    unsigned long _lastUpdate;

    void _drawStatus();
    void _drawPosition();
    void _drawLimitState();
};

#endif // DISPLAY_H
