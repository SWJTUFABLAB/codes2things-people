# CyberAquarium：ESP32-S2 mini 单色电子鱼缸

根据 B 站视频 [BV1S9kvz3Ear](https://www.bilibili.com/video/BV1S9kvz3Ear?t=28.4)
的赛博鱼缸思路，针对你手里的 **ESP32-S2 Mini** 和 **0.96 寸 I2C OLED** 改写。

主程序在 [`CyberAquarium/CyberAquarium.ino`](CyberAquarium/CyberAquarium.ino)。

## 1. 硬件识别

### 显示器

背面丝印是 **GM009605v4.3**，正面四针为 `GND / VDD / SCK / SDA`。这是常见的
**0.96 寸、128×64、SSD1306、I2C 接口的 OLED 模块**，不是视频里的彩色 TFT：

- 分辨率：128×64，单色
- 驱动：SSD1306
- I2C 地址：通常为 `0x3C`（个别模块为 `0x3D`，程序会自动探测）
- 供电：3.3 V
- 板上标的 `SCK` 是 I2C 的时钟线，也就是别的模块上写的 `SCL`

视频里的屏幕（约 00:20 处）是 **1.54 寸、240×240、8 针 SPI 彩色 TFT**，主控是
**ESP32-C3 SuperMini**。两者差异很大：128×64 单色屏无法复刻视频里的彩色、
高分辨率像素画，但可以做一个动作和状态完全对应的“终端风”单色版本。

### 接线判断

对着照片按 ESP32-S2 Mini 官方引脚顺序核对，显示器一端从 PCB 看从左到右是
`GND / VDD / SCK / SDA`，但照片中四根线是接到排线上、从线束看顺序反过来：
白、黑、红、橙。对应关系如下：

| 显示器引脚 | 线色 | S2 Mini 引脚 | 照片位置 |
|---|---|---|---|
| GND | 橙 | GND | 左侧第 2 脚 |
| VDD | 红 | 3V3 | 右侧第 1 脚 |
| SCK / SCL | 黑 | GPIO 33 | 左侧第 5 脚 |
| SDA | 白 | GPIO 35 | 左侧第 6 脚 |

**这个接法是对的**，但要注意它没有用 Arduino 常见的默认 I2C 引脚
（S2 的默认 I2C 不是 33/35），而且 SDA 在 35、SCL 在 33，与某些教程相反。
黑色那根在 ESP 端照片里被白线挡了一部分，实际应插在 GPIO 33；如果它没插牢，
屏幕上不会有任何显示。程序会先探测 `0x3C/0x3D`，若没找到就把两根信号线反过来
再试一次，所以即使黑、白两根在 ESP 端插反，也能工作。

另外，四线屏幕如果有一根松脱，或者只插了三根，同样会不亮。请先保证四根都插好。

## 2. 安装

1. 安装 Arduino IDE 2.x。
2. 在“开发板管理器”安装 **esp32 by Espressif Systems**（本项目已验证
   Arduino-ESP32 **3.3.10**）。
3. 在“库管理器”安装：
   - Adafruit SSD1306
   - Adafruit GFX Library
   - Adafruit BusIO（通常会自动带装）
4. 开发板选择 **LOLIN S2 Mini**。
5. 打开 `CyberAquarium/CyberAquarium.ino` 并上传。
6. 如果 S2 Mini 没有自动进入下载模式：按住板上 `0`（BOOT）键，短按 `RST`，
   松开 `0`，再点上传。

USB CDC 相关选项保持默认的“USB CDC On Boot: Enabled”即可。

## 3. 效果

开机默认自动演示五个状态，循环播放：

1. **IDLE**：两条小鱼巡游，主鱼带着 `o`；
2. **THINK**：主鱼变慢，周围有旋转粒子，显示 `thinking...`；
3. **WAIT**：主鱼停下，显示 `hey?hey?`；
4. **DONE**：主鱼加速穿过屏幕，出现 `✓` 和 `done!`，气泡、水草同步加速；
5. **ERROR**：主鱼头顶 `!`，出现故障扫描线、`oops!!!` 和轻微抖动。

还有水草、气泡、闪光星点；全部用内置 5×7 点阵字体和手绘图标完成，不占用字库
存储空间。`idle` 状态就是普通单色鱼缸，想直接当静态摆件可在文件顶部把
`AUTO_DEMO_AT_BOOT` 改成 `0`。

预览图（由同一套绘制逻辑在 PC 上渲染的示意图，并不是实拍）：

![五状态预览](preview/preview_states.png)

## 4. 控制方式

### 按键

短按 S2 Mini 的 `0`（BOOT）键可切换状态；自动演示模式下按一下会停止自动轮播，
进入手动模式。板载 `GPIO15` LED 会随状态快闪/慢闪/常亮，方便不看屏幕时判断状态。

### 串口

USB 串口波特率 **115200**，一行一条命令：

- `IDLE` `THINK` `WAIT` `DONE` `ERROR`：切换到对应状态；
- `DEMO`：重新开启自动轮播；
- `NEXT`：切到下一个状态并停止自动轮播；
- `HOLD`（或 `STOP`）：停止自动轮播，停在当前状态；
- `STATUS`：打印当前状态。

例如在 Arduino 串口监视器发送 `THINK`，屏幕会立刻切换到思考状态。这样以后
想接 AI 编程工具（Claude Code、Codex 等）的状态钩子时，只要往串口写一行
`THINK` / `DONE`，鱼缸就能像视频里那样跟着任务状态变化。

演示节奏、鱼的数量和速度在文件顶部配置区：

```cpp
#define FISH_N          3
#define FRAME_MS        33
#define I2C_CLOCK_HZ    400000UL
#define SCREEN_ROTATION 0
#define AUTO_DEMO_AT_BOOT 1
```

如果安装后画面上下颠倒，把 `SCREEN_ROTATION` 改为 `2`；如果屏幕偶尔花屏，
把 `I2C_CLOCK_HZ` 降为 `200000UL`。I2C OLED 的刷新率受总线限制，实际大约
20–30 fps；这也是视频里高速粒子需要降分辨率的原因。

## 5. 常见问题

| 现象 | 检查 |
|---|---|
| 完全不亮 | 四根线是否都插好；VDD 必须是 3V3 而不是 5V；屏幕地址是否为 0x3C/0x3D |
| 有背光但没图案 | 通常是 SDA/SCL 接反或没接到 GPIO 35/33；本程序会自动交换再试一次 |
| 画面上下颠倒 | 将 `SCREEN_ROTATION` 改为 `2` |
| 图案偶尔乱码/花屏 | 降低 `I2C_CLOCK_HZ`，检查杜邦线长度，尽量缩短线束 |
| 上传失败/找不到串口 | 按 BOOT+RST 进入下载模式，或换一根支持数据的 USB 线 |

## 6. 和视频的差距与升级方向

- 视频使用 240×240 彩色 SPI TFT，能显示彩色珊瑚、水草高亮和 prism 反射；
  本方案是 128×64 单色 OLED，只能做到动作、气泡、鱼和状态语义的对应。
- 0.96 寸 OLED 亮度远低于视频中的 TFT，如果加“全反射棱镜”/分光棱镜做悬浮
  鱼缸，反射会明显偏暗；建议先用现有屏验证程序，再决定是否换屏。
- 想要真正接近视频，建议换 **1.54 寸 240×240 ST7789/GC9A01 八针 SPI TFT**，
  主控用 ESP32-C3/C3 SuperMini 或更高性能的 S2/S3；接线和代码都需要按 SPI
  重新配置，不能直接套用本工程。

## 7. 开发验证

本工程使用 Arduino-ESP32 3.3.10、Arduino CLI 和 Adafruit GFX 2.0.1 /
Adafruit SSD1306 2.5.18 做过编译链接验证，并通过 esptool 生成了 ESP32-S2
固件镜像。没有连接实物进行通电验证；第一次上电请按上表检查线序，尤其是
GPIO 33/35 两根信号线。