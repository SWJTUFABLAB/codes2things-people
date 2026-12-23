/*
 * display.h - TFT 显示屏界面
 * 
 * 使用 ST7735 / ILI9341 驱动（根据实际屏幕型号）
 * 本模块提供最小化状态显示和简单菜单
 * 
 * 依赖：
 *   - Adafruit_GFX 库
 *   - Adafruit_ST7735 或 Adafruit_ILI9341 库
 * 
 * 注意：STM32F103C8T6 的 Flash 只有 64K
 * 如果代码太大，可把屏幕模块移到 C6T6 (128K) 或用 UART 从机
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include "config.h"
#include "axis.h"
#include "cutting.h"

// 屏幕驱动选择（取消注释对应型号）
// #define USE_ST7735
// #define USE_ILI9341

// 屏幕尺寸（ST7735 常见 128x160，ILI9341 常见 240x320）
#define TFT_WIDTH   128
#define TFT_HEIGHT  160

class Display {
public:
    Display(Axis& x, Axis& y, Axis& z, Axis& theta, Cutting& cutter);
    
    // 初始化（返回 false 表示屏幕未连接/初始化失败）
    bool init();
    
    // 主循环中调用，定期刷新
    void update();
    
    // 强制刷新一次
    void refreshNow();
    
    // 显示菜单和处理（返回用户选择的操作）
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
    
    // 内部绘制
    void _drawStatus();
    void _drawPosition();
    void _drawLimitState();
    void _drawPeriphState();
};

#endif // DISPLAY_H
