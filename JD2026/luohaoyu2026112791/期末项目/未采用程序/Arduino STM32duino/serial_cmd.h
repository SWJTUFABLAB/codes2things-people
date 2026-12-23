/*
 * serial_cmd.h - 串口命令解析
 * 
 * 通过 USB-TTL (PA9/PA10) 接收 ASCII 命令
 * 支持手动调试、参数查看、状态查询
 * 
 * 波特率 115200
 * 
 * 命令格式：
 *   G-code 风格简化：G0 X10 Y20
 *   单行命令以 \n 结尾
 * 
 * 可用命令：
 *   G0 X<n>        快速移动 X 到 n mm（需回零）
 *   G0 Y<n>        快速移动 Y
 *   G0 Z<n>        快速移动 Z
 *   G0 A<n>        转动 θ 到 n°
 *   G1 X<n>        进给移动（切割速度）
 *   H              回零
 *   M3             开主轴使能
 *   M5             关主轴使能
 *   M8             开水泵
 *   M9             关水泵
 *   S?             查询状态
 *   JOG X+/-       手动点动
 *   Q              急停
 */

#ifndef SERIAL_CMD_H
#define SERIAL_CMD_H

#include <Arduino.h>
#include "config.h"
#include "axis.h"
#include "cutting.h"
#include "peripherals.h"

class SerialCmd {
public:
    SerialCmd(Axis& x, Axis& y, Axis& z, Axis& theta, 
              Cutting& cutting, Peripherals& periph);
    
    void init();
    void poll();          // 在 loop() 中调用
    void processLine();   // 处理一行完整命令

private:
    Axis& _x;
    Axis& _y;
    Axis& _z;
    Axis& _theta;
    Cutting& _cutting;
    Peripherals& _periph;
    
    char _line[64];       // 单行缓冲
    int _lineIdx;
    
    // 命令处理函数
    void cmdG0(bool fast);    // G0 = 快速, G1 = 进给
    void cmdHome();
    void cmdSpindle(bool on);
    void cmdPump(bool on);
    void cmdStatus();
    void cmdJog();
    void cmdEStop();
    void cmdHelp();
    
    // 辅助：从命令中提取轴参数
    // 例如 "G0 X10 Y20" → 解析 X=10, Y=20
    float parseAxisParam(char axisLetter, float defaultValue);
};

#endif // SERIAL_CMD_H
