# DeskMate · ESP32-S2 桌面伴侣

一块 240×240 的小屏幕，放在桌上显示时间、日期、天气和室内温湿度；有人靠近亮起，人走自动变暗。

## 硬件

| 部件 | 型号 |
|---|---|
| 主控 | WEMOS LOLIN S2 Mini V1.0.0（ESP32-S2FN4R2，4MB Flash + 2MB PSRAM） |
| 屏幕 | 1.5" IPS ST7789，240×240，SPI 8 针 |
| 温湿度 | DHT11 |
| 人体感应 | PIR AM312 |
| 电源 | 103450 2000mAh 锂电池 + 5V 充放电模块 + SK09 拨动开关（规划中） |

## 接线

| 功能 | S2 Mini 引脚 |
|---|---|
| 屏幕 SDA (MOSI) | GPIO35 |
| 屏幕 SCL (SCK) | GPIO36 |
| 屏幕 CS | GPIO34 |
| 屏幕 DC | GPIO38 |
| 屏幕 RES | GPIO37 |
| 屏幕 VCC / BLK | 3V3 |
| 背光控制 | GPIO5（PWM） |
| DHT11 DATA | GPIO4 |
| PIR OUT | GPIO6 |

> 屏幕务必 3.3V，不要接 5V。

## 软件

- Arduino core：esp32 3.3.10-cn
- 库：TFT_eSPI 2.5.43（`User_Setup.h` 需要配置，见下）
- 语言：Arduino C++，无第三方传感器库（DHT11 为手写驱动）

### TFT_eSPI 关键配置

```c
#define ST7789_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 240

#define TFT_MISO 33     // ★ 必须指到空闲脚，否则 S2 会把它复用成 MOSI 导致白屏
#define TFT_MOSI 35
#define TFT_SCLK 36
#define TFT_CS   34
#define TFT_DC   38
#define TFT_RST  37
#define SPI_FREQUENCY 27000000
```

## 编译与烧录

```bash
arduino-cli compile --fqbn esp32:esp32:esp32s2:CDCOnBoot=cdc --build-path ./build .
arduino-cli upload  -p COM6 --fqbn esp32:esp32:esp32s2:CDCOnBoot=cdc --input-dir ./build .
```

FQBN 必须带 `CDCOnBoot=cdc`，否则 USB 串口不工作。

## 版本

| 版本 | 内容 |
|---|---|
| v1 | 表情脸 + 温湿度（未使用） |
| a  | 信息卡，纯本地 |
| v2 | 手机配网（热点 DeskMate + 网页）+ NTP 对时 |
| v3 | 自动亮度 + PIR 换页（ACTIVE / IDLE / SLEEP） |
| **v4** | v3 + Open-Meteo 天气（当前版本） |

## 配网

1. 设备开机若连不上已知 WiFi，会开热点 **DeskMate**
2. 手机连接后浏览器打开 **192.168.4.1**
3. 选择 WiFi、输入密码、保存，设备自动重启

## 界面

| 状态 | 触发 | 背光 | 页面 |
|---|---|---|---|
| ACTIVE | 检测到人 | 100% | 时间 + 日期 + 室内温湿度 |
| IDLE | 无人 10 秒 | 45% | 时间 + 日期 + 天气 |
| SLEEP | 无人 5 分钟 | 12% | 时间 + 日期 + 天气 |

## 调试

串口 115200，每 5 秒一行心跳：

```
[beat] mode=0 wifi=1 time=1 dht=ok T=18 H=42 pir=0 bri=255 wx=ok 8.1/3
```

发送字符 `w` 可立刻重新拉取天气。

## 已知问题

- TFT_eSPI 自带字体只支持 ASCII，界面文案必须用英文
- 开 WiFi 后 DHT11 读数会被中断干扰，已在读取期间关中断规避
- 断电重启后时间依赖 NTP，无网络时显示 `--:--`
