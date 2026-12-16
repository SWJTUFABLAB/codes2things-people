# ShyLamp 胆小台灯 · ESP32-C3 SuperMini 烧录设置

> 本文只覆盖 **当前 `ShyLamp.ino`（无第三方库简化版）** 在 ESP32-C3 SuperMini 上的板卡设置。
> 工程内原有的《编译烧录说明.md》对应的是另一个带 VL53L1X 测距与姿态标定的固件版本，两者不要混用。

## 1. Arduino IDE 板卡设置

| 项目 | 设置 |
|---|---|
| IDE | Arduino IDE 2.x（1.8.19 亦可） |
| 开发板支持包 | 文件 → 首选项 → 附加开发板管理器网址填 `https://espressif.github.io/arduino-esp32/package_esp32_index.json`，再到开发板管理器安装 **esp32 by Espressif Systems** |
| 开发板 | 工具 → 开发板 → esp32 → **ESP32C3 Dev Module**（IDE 里没有 "SuperMini" 选项，选这个即可） |
| **USB CDC On Boot** | **Enabled**（★ 最关键的一项，不设串口监视器无任何输出） |
| Flash Size | 4MB (32Mb) |
| Flash Mode | QIO 80MHz（个别国产模组需改 DIO 才有串口输出） |
| Partition Scheme | Default 4MB with spiffs |
| Upload Speed | 921600（失败降到 115200） |
| 端口 | 插上后出现的 COM 口；无端口先装 CH340/CH343 驱动 |

## 2. 依赖库

**无。** 代码直接操作 LEDC 外设产生舵机 PWM，不需要 `ESP32Servo` / `Servo`。
`Serial`、`Wire`、`Preferences` 均为 esp32 核心自带。

## 3. 引脚接线

| 信号 | GPIO | 说明 |
|---|---|---|
| 舵机信号线 | **GPIO4** | 普通 IO，最稳 |
| 触发输入 | **GPIO5** | 内部上拉，**低电平触发**，对地导通即触发 |
| 台灯 LED | **GPIO8** | 复用板载蓝色 LED，低电平点亮；外接 LED 请把代码里 `LED_ACTIVE_LOW` 改成 `false` |
| 舵机电源 | **5V** | ★ 见下方第 5 节，不要从 3V3 取电 |
| 共地 | **GND** | 舵机电源负极必须与开发板 GND 连通 |

### 引脚红线
- **GPIO20 / GPIO21 = UART0 RX/TX**：SuperMini 靠这两个脚接 CH340 下载和串口输出，一旦被占用，烧录和串口监视器同时失效。
- **GPIO18 / GPIO19 = USB D-/D+**：板上未引出，不要用。
- **GPIO11~17**：SuperMini 未引出。
- **GPIO2 / 8 / 9 是 strapping 脚**（影响启动模式）。GPIO8 因板载 LED 已带上拉，正常启动无碍；GPIO9 接板载 BOOT 键，别外接会把它拉低的电路。
- 剩余可用：**GPIO3 / 6 / 7 / 10**。

## 4. 与原版 ESP32 代码的差异（已改好，无需手动动）

| 项 | 原版 ESP32 | C3 SuperMini | 不改会怎样 |
|---|---|---|---|
| 触发脚 | GPIO15 | GPIO5 | C3 无 GPIO15，编译不报错但永远触发不了 |
| LED 脚 | GPIO2 | GPIO8 | GPIO2 是 strapping 脚，且不是板载 LED |
| PWM 分辨率 | 16 bit | **14 bit** | C3 上限 14，`ledcAttach()` 返回 false，舵机完全不动 |
| `ledcWrite()` 首参 | 通道号 | 3.x 核心为**引脚号** | 传通道号 0 会把 PWM 打到 GPIO0，舵机没信号 |

代码已用 `ESP_ARDUINO_VERSION_MAJOR` 做条件编译，核心 2.x 和 3.x 都能编过。

**另需注意**：ESP32-C3 **没有电容触摸外设**，`touchRead()` 不可用。触发源只能用数字电平类器件（红外避障模块、PIR、按键、光敏比较器）。若原方案打算用触摸感应，C3 上必须换硬件方案。

## 5. 供电（最容易翻车的一点）

C3 SuperMini 板载 LDO 规格很小，**舵机堵转电流会把它拉挂**，典型症状是开发板反复重启或 USB 掉线。

- 舵机由 **独立 5V/2A 以上电源**供电，**不要**从板上 3V3 或 5V 引脚取电。
- 舵机电源正负极靠近舵机处并联 **1000µF 电解电容**（注意极性）。
- 独立电源的 **GND 必须与开发板 GND 共地**。

## 6. 首次烧录若连不上

SuperMini 偶尔需要手动进下载模式：

1. 按住 **BOOT**（GPIO9 那个键）不松；
2. 短按一下 **RST**（部分批次无 RST 键，则重新插拔 USB）；
3. 松开 BOOT，再点 IDE 的上传。

上传完成后按一下 RST 或重新插拔，串口监视器（115200，Both NL & CR）应出现：

```
[ShyLamp] 胆小台灯启动中... (ESP32-C3 SuperMini)
[ShyLamp] arduino-esp32 核心 3.x.x
[ShyLamp] 引脚 SERVO=GPIO4 TRIGGER=GPIO5 LED=GPIO8 PWM=50Hz/14bit
[ShyLamp] 就绪，等待触发...
```

若打印 `!! LEDC 初始化失败`，且板载灯快闪 10 次，说明 PWM 配置没生效——确认 `PWM_RES` 是 14、`SERVO_PIN` 没落在禁用脚上。

## 7. 常见故障

| 现象 | 排查 |
|---|---|
| 串口一片空白 | **USB CDC On Boot 未设 Enabled**（最常见）；或 Flash Mode 改 DIO 试；或驱动未装 |
| 舵机嗡嗡响、发抖、不动 | 供电不足，见第 5 节；或舵机三根线接错（棕=GND、红=5V、橙=信号） |
| 舵机角度偏差大 | 调整 `SERVO_MIN_US` / `SERVO_MAX_US`，多数舵机实际行程是 544~2400us |
| 一碰就狂触发 | 触发源是开漏输出时加 10k 上拉；或把 `COOL_DOWN` 从 1500 调大 |
| 上电不启动、灯乱闪 | 外接电路拉低了 GPIO2/8/9，检查是否有器件挂在 strapping 脚上 |
| 编译报 `ledcSetup` 未声明 | 装的是核心 3.x，代码已自动走 `ledcAttach` 分支，检查是否误改了条件编译 |
