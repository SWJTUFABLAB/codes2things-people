# 心率灯 heart_lamp

用 MAX30102 血氧心率传感器采集指脉，WS2812 灯带随心跳发光，每跳一次换一种颜色。
作品名《掌心的彩虹》。开发过程见 [`log/log.html`](log/log.html)。

## 目录

```
heart_lamp/
├── max30102_ws2812_heart_s2/     ← 最终版（LOLIN ESP32-S2 Mini，彩虹轮换）
└── max30102_ws2812_heart/        ← 早期版（Arduino UNO，单色渐变）
```

## 最终版：ESP32-S2 Mini

**硬件**

| 器件 | 型号 |
| --- | --- |
| 主控 | LOLIN ESP32-S2 Mini |
| 心率传感器 | MAX30102 心率血氧模块（HW-605） |
| 灯 | WS2812B 环形 RGB 灯（8 颗） |
| 结构 | 3D 打印手掌模型（环形灯粘于掌心） |

**接线**

| 信号 | 接 S2 Mini |
| --- | --- |
| SDA | GPIO33 |
| SCL | GPIO35 |
| 灯环 DIN | GPIO2 |
| 传感器 VIN | 3V3 |
| 灯环 VCC | 5V |
| GND | GND（共地） |

**烧录**

- 开发板选 **LOLIN S2 Mini**（`esp32:esp32:lolin_s2_mini`）
- 需要库：**Adafruit NeoPixel**
- 代码直接用 Wire 读 MAX30102 寄存器，**不依赖** MAX30105 库

**效果**

- 每检测到一次脉搏 → 灯环闪亮 → 约 300ms 缓缓熄灭
- 每跳一次换一种颜色：红 → 橙 → 黄 → 绿 → 蓝 → 紫 → 循环

## 早期版：Arduino UNO

| 器件 | 接线 |
| --- | --- |
| 传感器 | VIN→5V，GND→GND，SDA→A4，SCL→A5 |
| 灯环 | VCC→5V，GND→GND，DIN→A3 |

- 开发板选 Arduino UNO，用本地 MAX30105 / heartRate 库
- 灯效：`S_AND_X==1` 时亮度累加、`==2` 时递减（紫色渐变，视觉上偏像闪烁）
- 已废弃：作业要求平台为 ESP32 系列，UNO 不合规

## 踩过的坑

1. **串口监视器开着就上传不上去**
   串口是独占设备，Arduino IDE 的串口监视器会一直占着端口，上传会卡在「正在上传」。
   顺序必须是：关监视器 → 上传 → 再开监视器。

2. **拔插 USB 后程序卡死、串口只打印第一行**
   I2C 总线死锁：从机在传输中途被复位，会一直拉低 SDA 等时钟，`Wire` 永远等总线空闲。
   解决：手动补 9 个 SCL 时钟 + 一个 STOP 条件，或重新烧录一次。

3. **换 USB 口后端口号会变**
   每次插拔后要在 Arduino IDE 里重新选端口，旧端口号会报 `does not exist`。

4. **WS2812 数据线电平临界**
   ESP32 的 IO 是 3.3V，WS2812B 高电平阈值约 3.5V，可能不稳。
   灯环 VCC 改接 3V3，或加电平转换模块。

## 文件说明

| 文件 | 作用 |
| --- | --- |
| `max30102_ws2812_heart_s2/max30102_ws2812_heart_s2.ino` | 最终版主程序 |
| `max30102_ws2812_heart/max30102_ws2812_heart.ino` | 早期 UNO 版主程序 |
| `max30102_ws2812_heart/heartRate.cpp/.h` | 早期心跳检测算法 |
| `max30102_ws2812_heart/MAX30105.cpp/.h` | 早期传感器驱动（本地拷贝） |
| `flash.ps1` | 早期 UNO 版的一键编译 + 烧录脚本 |
