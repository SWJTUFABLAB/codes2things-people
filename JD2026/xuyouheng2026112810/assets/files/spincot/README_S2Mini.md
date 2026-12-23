# SpinCoat Mini · S2 Mini 简版开工包（2026-12-19 13:00 版）

> ⚠️ **已被 12/19 晚最新版取代：硬件改为 5 键 + TFT SCK9/MOSI10/CS12/DC11 + 急停分压 GPIO14。**
> 最新全部程序在 `firmware/Task4_Programs/`（见 `README_Task4_Programs.md`）。本文件里的摇杆、TFT 12/11/10/9、无急停检测的 `SpinCoatMini_S2` 已停用。

> **硬件已改为 ESP32-S2 Mini（Wemos/Lolin S2 Mini）+ 1.8" TFT 128×160。**
> 旧的 S3 DevKit / 2.4" TFT / N20 / 限位 / 急停 NO 方案已作废；旧 `README.md`、旧任务 2/4 文档里的引脚表不要再用。
> 依据：`docs/S2Mini_简版_电源与信号接线.md`（12/19 12:58 最新版）。

---

## 0. 你现在先做这 3 件（13:15 前）

1. **确认板子**：找出 S2 Mini、USB-C **数据线**、1.8" TFT 128×160。
2. **只插 USB**（不要插 12V/5V），运行：
   ```text
   tools\check_ports.bat
   ```
   把整段输出发我；如果认不到，按一下板子 RST 再试。
3. **烧屏幕测试**（屏幕还没接可以不接，先确认能烧）：
   ```text
   tools\flash_s2_tft.bat COMx
   ```
   默认 `TFT_DRIVER=1`（ST7735 BLACKTAB）；白屏就依次改 2/3/4。详细见 `docs/S2Mini_现场任务卡.md`。

> S2 Mini 用 **原生 USB**，CDC 默认已开；板子型号在 Arduino IDE 里选 **LOLIN S2 Mini**。
> 不要用旧的 `flash_test.bat` / `flash_main.bat`（那是 S3 的）。

---

## 1. 新版本到底改了什么（先记这 7 条）

1. **主控**：ESP32-S3 → **ESP32-S2 Mini**。
2. **显示**：2.4" 240×320 → **1.8" 128×160**；RST 接板子 **EN**，BL 接 **3.3V 常亮**。
3. **去掉** N20、AT8236、两个滴胶臂限位；**不再有自动摆臂/滴胶**。
4. **去掉** 急停 NO→GPIO17 和软件 FAULT；急停只保留 **NC 微动硬切 B3040M +12V**。
5. **去掉 1117**：S2 Mini 板载 3.3V 给 TFT/摇杆/电位器/编码器；**5V 进 S2 Mini 的 5V 脚**。
6. **TFT 1.8"** 驱动 IC 未知：默认按 **ST7735 BLACKTAB** 写，用 `TFTTest_S2` 试。
7. **编码器可选**；主用 B3040M **FG（GPIO7）** 测速，`FG_PPR` 必须手转标定。

> **急停按下后**：电机 12V 断，S2 Mini/TFT 仍亮；因为软件没有NO检测，所以 **TFT 不显示 E-STOP/FAULT**。松开急停后 PWM 仍在，电机会恢复转（先确认这是你们想要的“松开恢复”）。
> **USB 与 5V 不要同时接**；烧录时只插 USB，烧完拔 USB 再接 12V/5V。

---

## 2. S2 Mini 引脚（最新）

| 功能 | GPIO | 功能 | GPIO |
|---|---:|---|---:|
| TFT SCK/SCL | 12 | TFT MOSI/SDA | 11 |
| TFT CS | 10 | TFT DC/RS | 9 |
| TFT RST | **EN** | TFT BL | **3.3V** |
| 摇杆 X | 1 | 摇杆 Y | 2 |
| 摇杆 SW | 3 | 电位器 | 4 |
| B3040M PWM | 5 | B3040M DIR | 6 |
| B3040M FG | 7 | START | 8 |
| STOP | 13 | 蜂鸣器 | 21 |
| 编码器 A（可选） | 17 | 编码器 B（可选） | 18 |
| 急停 NC | 不接 GPIO | 急停 NO | 不接 |

**不要接**：GPIO0（BOOT）、19/20（USB）、33–37（PSRAM）、43/44（UART0）、45/46（strapping）、15/16（可能板载 LED）。

**开关统一接法**：GPIO ── 按钮/摇杆SW ── GND，`INPUT_PULLUP`，按下 LOW。
**蜂鸣器**：GPIO21 → 1kΩ → S8050 基极；发射极 GND；集电极接 5V 蜂鸣器 −；蜂鸣器 + 接 5V。

---

## 3. 烧录脚本

| 脚本 | 用途 |
|---|---|
| `tools\flash_s2_tft.bat` | 烧 `TFTTest_S2`（先测屏幕） |
| `tools\flash_s2_test.bat` | 烧 `HardwareTest_S2`（测输入/测速/电机开环） |
| `tools\flash_s2_main.bat` | 烧 `SpinCoatMini_S2`（正式固件） |
| `tools\set_tft_driver_s2.bat 2 COM5` | 一键把 TFT_DRIVER 改成 2 并烧 `TFTTest_S2`（同时改主固件 config） |
| `tools\check_ports.bat` | 查串口/VID/PID，给出该用哪个脚本 |

用法：

```bat
tools\flash_s2_test.bat COM5
tools\flash_s2_tft.bat COM5 -Monitor
```

- 认不到 COM 口：按住 BOOT → 点 RST → 松开 BOOT；再运行 `check_ports.bat`。
- 记得在 IDE 里选 **LOLIN S2 Mini**（如果手动烧）。
- 本包已经用 `esp32:esp32:lolin_s2_mini` 编译通过：
  - 主固件 `372,902 B`（ST7735）；ST7789 版 `372,602 B`
  - `HardwareTest_S2` `325,090 B`
  - `TFTTest_S2` `346,630 B`

---

## 4. 固件行为（S2 Mini 简版）

```
IDLE --START(AUTO)--> SPIN1 500rpm×5s --> SPIN2 1200rpm×15s --> DONE
IDLE --START(MANUAL)--> MANUAL（电位器直接调速）--> STOP -> IDLE
```

- **AUTO**：无摆臂/滴胶，直接两段速；START 从 DONE 可按一次重新开始。
- **MANUAL**：走摇杆 SW（USB 烧录后接好摇杆）或串口 `m` 切换；START 后用电位器调。
- **4C 起步**：电机从 0 起转时先给 40% 占空比 300 ms，再在 0.5–1 s 收到目标（代码里 `MOTOR_KICK_*`）。
- **页面**（1.8" 160×128）：
  - 第 1 页：实际 rpm、目标 rpm、状态、时间、P1/P2、POT；左/右翻页，SW 切 AUTO/MANUAL。
  - 第 2 页：调 P1/P2/T1/T2；SW 换项，上/下调整；左/右翻页。
- **串口 115200**：`s` 启动、`x`/`r` 停止、`m` 切模式、`l` 打印状态、`h` 帮助。
- **10 Hz 日志**：`LOG,ms,state,mode,target,rpm,fg,duty,pot`
- **急停**：只有 NC 硬切电机；软件不知道，所以屏幕不会变 FAULT；松开后电机可能恢复。不要依赖软件急停。

---

## 5. 文件导航

| 文件 | 用途 |
|---|---|
| `firmware/SpinCoatMini_S2/` | 正式固件（S2 Mini + 1.8" TFT） |
| `firmware/HardwareTest_S2/` | 硬件自检（串口看输入/测速/开环 PWM） |
| `firmware/TFTTest_S2/` | 屏幕单独测试（ST7735 三种 tab / ST7789） |
| `docs/S2Mini_现场任务卡.md` | **你现在照着做的逐小时任务清单（最详细）** |
| `docs/S2Mini_任务2_4_速查.md` | 任务 2/4 的部件作用、引脚、状态机、接线顺序、验收 |
| `docs/S2Mini_简版_电源与信号接线.md` | 组里最新版连线原文 |
| `docs/S2Mini_验收记录.md` | 现场测试记录表 |
| `docs/S2Mini_接线记录.csv` | 新版权威逐根接线记录（带 BOM，Excel 直接开） |
| `docs/个人HTML_Log_S2Mini_模板.html` | 个人 HTML Log（S2 Mini 版），替换 `[填]`/照片即可 |
| `docs/COM口与驱动排查.md` | 认不到板子时看 |
| `tools/check_ports.bat` | 串口诊断 |
| `tools/flash_s2_*.bat` | S2 Mini 烧录脚本 |

---

## 6. 现在最重要的一句话

**先用 USB 把 S2 Mini 认到 COM 口，烧 `TFTTest_S2` / `HardwareTest_S2`；不要先接 12V 和电机。**
你跑 `check_ports.bat` 后把输出发我，我按你的 COM 口和 TFT 驱动继续带你。
