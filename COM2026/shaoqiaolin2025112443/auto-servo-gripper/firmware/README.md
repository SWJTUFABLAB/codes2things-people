# 固件

- 主程序：`src/catch/catch.ino`
- 依赖库：`libraries/ESP32Servo`（3.2.1，随仓库附带）

## 编译与上传

1. Arduino IDE 安装 ESP32 开发板支持，板子选 **LOLIN S2 Mini**。
2. 把 `libraries/ESP32Servo` 复制到 Arduino 的 libraries 目录（Windows 一般是 `文档/Arduino/libraries`），重启 IDE。
3. 打开 `src/catch/catch.ino`，选好端口上传。

## 接线

| 舵机线 | 接到 |
| --- | --- |
| 信号（橙） | GPIO 18 |
| 电源（红） | 5V |
| 地（棕） | GND |

板子用 USB 数据线连电脑供电，串口波特率 9600。

## 行为

上电后舵机先转到夹紧角度（0°），保持 5000 ms 后转到松开角度（90°），停 500 ms 再夹紧，循环执行。角度常量在文件开头：`GRIP_CLOSE = 0`、`GRIP_OPEN = 90`；脉宽按这个 SG90 调成 500–2400 µs。
