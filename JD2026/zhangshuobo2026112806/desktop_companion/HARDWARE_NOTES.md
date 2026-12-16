# 桌面伴侣项目 · 硬件与环境备忘

> 记录时间：2026-12-08
> 用途：桌面伴侣（Desk Companion）项目的硬件基线。以后不管过多久、换不换会话，照这份文档就能直接接着写代码。

---

## 1. 硬件清单（已验证可用）

| 部件 | 型号 | 关键信息 |
|---|---|---|
| 主控 | **WEMOS LOLIN S2 Mini V1.0.0** | ESP32-S2FN4R2，4MB Flash + 2MB PSRAM，单核 240MHz，原生 USB-CDC（无 CH340），板载蓝灯 GPIO15 |
| 屏幕 | **1.5" IPS LCD，ST7789** | 240×240，8 针 SPI，丝印顺序：`BLK CS DC RES SDA SCL VCC GND` |

---

## 2. 接线表（已实测）

| 屏幕引脚 | 接到 S2 Mini | 线色（实物） |
|---|---|---|
| BLK（背光） | 3V3 | — |
| CS | GPIO34 | 黑 |
| DC | GPIO38 | 红 |
| RES | GPIO37 | 灰 |
| SDA（MOSI） | GPIO35 | 紫 |
| SCL（SCK） | GPIO36 | 蓝 |
| VCC | 3V3 | — |
| GND | GND | — |

⚠️ 屏幕**只能用 3.3V**，不要接 5V。

---

## 3. 软件配置（TFT_eSPI）

库位置：`C:\Users\27893\Documents\Arduino\libraries\TFT_eSPI\User_Setup.h`
原始版本备份：同目录 `User_Setup.h.bak`

关键配置段（直接可用）：

```c
#define ST7789_DRIVER      // 驱动
#define TFT_WIDTH  240
#define TFT_HEIGHT 240

// ★ 关键：MISO 必须指到一个空闲脚，不能留空、不能删
#define TFT_MISO 33
#define TFT_MOSI 35
#define TFT_SCLK 36
#define TFT_CS   34
#define TFT_DC   38
#define TFT_RST  37

#define SPI_FREQUENCY  27000000   // 实测 27MHz 稳定；不稳可降到 10000000
```

### 3.1 踩过的最大坑（务必记住）

TFT_eSPI 在 **ESP32-S2 / C3** 上，如果用户没定义 `TFT_MISO`，会在 `Processors/TFT_eSPI_ESP32.h` 里自动：

```c
#define TFT_MISO TFT_MOSI    // 结果：MISO 和 MOSI 都等于 GPIO35
```

导致 `SPI.begin(36, 35, 35, 34)`——同一个 GPIO 既当输入又当输出，S2 上会把这个脚的矩阵输出顶掉，**MOSI 一个字节都发不出去，屏幕永远白屏（背光亮、无图像）**。

表现特征：程序正常跑、串口日志正常、`tft.init()` 正常返回、背光常亮、屏幕纯白。
解法就是上面那行 `#define TFT_MISO 33`（33 是空闲脚，什么都不接）。

排查过程中走弯路的教训：
- 不要先怀疑 SDA/SCL 接反——软件对调验证过，无效；
- 不要先怀疑 CS/DC 接反——同样验证过，无效；
- 真正的判据是：**程序在跑 + init 返回 + 白屏 = 数据线没输出**。

---

## 4. 编译 / 烧录（命令行方式）

工具链：
- arduino-cli：`C:\Users\27893\AppData\Local\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe`
- ESP32 核心：3.3.10-cn
- esptool：`C:\Users\27893\AppData\Local\Arduino15\packages\esp32\tools\esptool_py\5.3.0-cn\esptool.exe`

FQBN（**必须带 CDCOnBoot=cdc**，否则串口会消失）：

```
esp32:esp32:esp32s2:CDCOnBoot=cdc
```

命令：

```powershell
# 编译（build 目录放工作区内，避免沙箱拦截）
arduino-cli compile --fqbn "esp32:esp32:esp32s2:CDCOnBoot=cdc" --build-path ".\build" .\sketch_dir

# 烧录（COM 口每次复位会变，先确认）
arduino-cli upload -p COM6 --fqbn "esp32:esp32:esp32s2:CDCOnBoot=cdc" --input-dir ".\build" .\sketch_dir
```

Arduino IDE 里的等价设置：
- Board: **ESP32S2 Dev Module**
- **USB CDC On Boot: Enabled**
- Flash Size: 4MB，PSRAM: QSPI PSRAM，Upload Speed: 921600

### 4.1 串口小知识

- 原生 USB 板子每次复位会重新枚举端口，**COM 号会变**（COM6 / COM7 都出现过），烧录前先 `[System.IO.Ports.SerialPort]::GetPortNames()`。
- 用 PowerShell 读串口时**必须 `DtrEnable = $true`**，否则收不到数据。
- `Hard resetting via RTS pin` 对 S2 原生 USB 不一定生效，必要时手动按 RST。
- Arduino IDE 打开串口监视器会独占端口，arduino-cli 就烧不进去。

---

## 5. 现有代码资产（工作区内）

| 文件 | 用途 |
|---|---|
| `tft_face_test/tft_face_test.ino` | 自检画面：六色条 + 苦力怕 + 文字（当前烧录版本） |
| `tft_solid/tft_solid.ino` | 基础测试：红绿蓝闪屏 + 引脚信息 |
| `s2_diag/s2_diag.ino` | 诊断 v1：蓝灯心跳 + 串口分步打印 |
| `s2_diag2/s2_diag2.ino` | 诊断 v2：循环打印编译期配置（排白屏时用的） |
| `tft_face_test/preview.png` | 自检画面的预览图 |

已验证可用的最小骨架：

```cpp
#include <TFT_eSPI.h>
TFT_eSPI tft = TFT_eSPI();

void setup() {
  Serial.begin(115200);
  tft.init();
  tft.setRotation(1);        // 横屏
  tft.fillScreen(TFT_BLACK);
}
void loop() {}
```

---

## 6. 桌面伴侣 · 待定方向

还没定，候选：
- 时钟 / 天气（WiFi + 网络对时，NTP + 心知天气 API）
- 桌面小宠物（动画帧 + 表情状态机）
- 电脑状态副屏（CPU/内存/温度，通过 USB 串口或 WiFi 从 PC 推送）
- 配合 PCL / Minecraft 的游戏状态显示（服务器在线人数、启动器状态）

### 资源评估
- Flash 剩余约 **1.2MB** 给程序，PSRAM 2MB 可放图片帧
- 240×240 RGB565 全屏 = 115KB，27MHz SPI 下一帧约 34ms，动画够用
- 注意：全屏刷新用 `tft.pushImage()` 比 `fillRect` 快得多；动画建议局部刷新

## 7. 下次开工检查清单

1. 板子插上，确认 COM 口（可能变了）
2. 确认 `User_Setup.h` 里 `TFT_MISO 33` 还在
3. 编译 FQBN 带 `CDCOnBoot=cdc`
4. 串口读数据记得 `DtrEnable = true`

---

## 8. v2 变更记录（2026-12-13）

### 8.1 引脚调整

| 功能 | 引脚 | 说明 |
|---|---|---|
| 屏幕 | 35/36/34/38/37 | 不变 |
| 背光 BLK | **GPIO5** | 高电平点亮，可 PWM 调光；上电必须 `pinMode(OUTPUT)+HIGH` |
| DHT11 DATA | **GPIO4** | 3.3V 供电 |
| PIR OUT | **GPIO6** | 3.3V 供电，上电预热 30~60 秒 |

### 8.2 新增能力

- **手机配网**：无 WiFi 时开热点 `DeskMate`，浏览器访问 `192.168.4.1` 填 SSID/密码，存 NVS
- **NTP 对时**：`ntp.aliyun.com / ntp.tencent.com / pool.ntp.org`，时区 +8
- **心跳日志**：每 5 秒 `[beat] wifi= time= dht= T= H= pir=`

### 8.3 两个坑

1. **TFT_eSPI 自带字体只有 ASCII**，中文（“未对时/室温”）不会显示，界面文字必须用英文。
2. **开 WiFi 后 DHT11 读数不稳**：软件模拟时序被中断打断。解决：读取期间 `noInterrupts()`、连续失败 5 次才清空显示、`WiFi.setSleep(false)`。

### 8.4 当前程序

`desktop_companion/companion_v2/companion_v2.ino`（信息卡 + 配网 + 对时，已验证可用）

---

## 9. v3：自动亮度 + PIR 换页（2026-12-13 晚）

### 9.1 状态机

| 模式 | 触发条件 | 背光 PWM | 页面 |
|---|---|---|---|
| ACTIVE | PIR 检测到人 | 255 (100%) | 信息页：时间+日期+温湿度 |
| IDLE | 无人 10 秒 | 115 (45%) | 时钟页：时间+日期 |
| SLEEP | 无人 5 分钟 | 30 (12%) | 时钟页 |

- 背光走 `ledcAttach(PIN_BL, 5000, 8)`，`ledcWrite()` 调占空比
- 亮度变化是渐变的（每 25ms 走一步），不闪
- 心跳日志新增 `mode=` 和 `bri=`

### 9.2 踩过的坑

- **`char *` 拼周几会输出整个字符串**：`"SUN MON ..." + wday*4` 只是移动指针，`%s` 会一直打到结尾。必须取 3 个字符拼进缓冲区（已封装成 `formatDate()`）。
- **烧录偶发卡在 `Connecting...`**：重试一次即可，S2 原生 USB 常见。

### 9.3 当前程序

`desktop_companion/companion_v3/companion_v3.ino`（推荐版本，已验证）

---

## 10. v4：天气（2026-12-13 晚）

### 10.1 数据源

- **Open-Meteo**，免费、无需 API key
- 请求：`http://api.open-meteo.com/v1/forecast?latitude=30.75&longitude=103.97&current=temperature_2m,weather_code`
- 坐标按成都（西南交大犀浦）写死，换城市改 `WEATHER_LAT/WEATHER_LON`
- 刷新：正常 30 分钟一次；失败每分钟重试

### 10.2 坑

- **解析必须从 `"current":` 之后开始找**：响应里前面的 `current_units` 段也有 `temperature_2m` 键，值是 `"°C"` 字符串，`atof` 会读成 0。
- **开机第一次拉取可能因 DNS 未就绪失败**：加失败重试即可，不影响使用。

### 10.3 调试命令

串口（115200）发送字符 `w`，设备立刻重新拉一次天气并打印 `[wcmd] ok=1 temp=8.1 code=3`。

### 10.4 天气代码映射

`0 CLEAR / 1-2 PARTLY / 3 CLOUDY / 45-48 FOG / 51-57 DRIZZLE / 61-67 RAIN / 71-77 SNOW / 80-82 SHOWERS / 85-86 SNOW / 95+ STORM`

### 10.5 当前程序

`desktop_companion/companion_v4/companion_v4.ino`（最终版：信息卡+配网+对时+自动亮度+天气）
