# 任务 4 · 全部程序（S2 Mini · 23:50 版）

> ⚠️ **12/20 00:03 的 `最终接线方案.md` 已改为：TFT CS9/DC10/SDA11/SCL12；继电器低电平触发(L)；无 FG。**
> 本目录程序按 16:57 的 03/04 写（TFT 9/10/12/11、高电平蜂鸣器、FG 闭环），**与最终接线不匹配，先不要烧 03/04/06**。
> 电源/开关接线请看 `docs/最终接线_电源与开关_乐高图纸.md`；程序按最终方案更新后会另发。

> 2026-12-19 23:50 · 依据 `总执行路线图.md`（15:45）、`03_tft_test.ino`、`04_ui_test(1).ino`、`接线总表(1).md`（16:16）
> 主控：**ESP32-S2 Mini（LOLIN S2 Mini）**；1.8" ST7735 160×128 横屏；
> **5 个轻触键（不再是摇杆）**；电位器调速；B3040M；FG 测速；急停 NC 硬切 + 分压检测。

---

## 0. 先看：最终引脚（以 `03_tft_test` / `04_ui_test` 为准）

| 功能 | S2 Mini GPIO | 说明 |
|---|---:|---|
| TFT SCK/SCL | **9** | 必须显式 `SPI.begin(9, -1, 10, -1)` |
| TFT MOSI/SDA | **10** | 同上 |
| TFT CS | **12** | — |
| TFT DC/RS | **11** | — |
| TFT RST | EN | 接板子 EN；代码 `-1` |
| TFT BL | 3.3V | 常亮 |
| 上 键 | 1 | 另一脚公共 GND；INPUT_PULLUP，按下 LOW |
| 下 键 | 2 | 同上 |
| 左 键 | 3 | 同上 |
| 右 键 | 17 | 同上 |
| OK 键 | 18 | 同上（= START/STOP/确认） |
| 电位器 | 4 | 两端 3.3V/GND；中间滑臂→4 |
| 主轴 PWM | 5 | B3040M 蓝线，LEDC 20 kHz |
| 主轴 DIR | 6 | B3040M 黄线 |
| 主轴 FG | 7 | B3040M 绿线，INPUT_PULLUP |
| 蜂鸣器 | 21 | 高电平响（继电器/ S8050 均可） |
| 急停分压检测 | 14 | 电机 12V 节点(急停后)→100k→GPIO14→33k→GND；按下=0V |

**别混淆**：`S2Mini_简版_电源与信号接线.md` 12:58 的屏幕是 SCK12/MOSI11/CS10/DC9、还有摇杆；
15:45 之后的 `03_tft_test` / `04_ui_test` 已经改成 **SCK9/MOSI10/CS12/DC11 + 5 键**。本目录按最新版。

---

## 1. 六个程序怎么用

| 程序 | 用途 | 用法/判据 |
|---|---|---|
| `01_blink_s2mini` | 确认能烧录/运行 | LED（GPIO15）闪，串口 115200 有字 |
| `02_input_test` | 5 键 + 电位器 | 按每键串口打印；电位器 0–4095、0–100% |
| `03_tft_test` | 点屏 | 出现 SpinCoat 标题、彩条、run 数字 |
| `04_ui_test` | 屏 + 5 键 + 电位器联动 | 5 个方块变绿；底部百分比 0–100% |
| `05_motor_test` | PWM + DIR + FG + 急停 | 串口命令 P/D/S/Z；验证电机和 FG |
| `06_system` | **最终整机程序** | 5 键 + 电位器 + TFT + 电机 + 急停 + 蜂鸣器 |

**烧录**：

- Arduino IDE：开发板选 **LOLIN S2 Mini**；端口选 S2 Mini 的 COM；115200。
- 或本包脚本（绕开中文用户名路径）：
  ```bat
  tools\flash_task4.bat 01_blink_s2mini COM5
  tools\flash_task4.bat 03_tft_test COM5
  tools\flash_task4.bat 04_ui_test COM5
  tools\flash_task4.bat 05_motor_test COM5
  tools\flash_task4.bat 06_system COM5
  ```
  其中 `COM5` 换成你的实际 COM 口。S2 Mini 用原生 USB，CDC 默认已开。

---

## 2. 这次修了队友 03/04 程序里的两个坑

### 2.1 TFT 的 SPI 必须显式指定引脚

`LOLIN S2 Mini` 的默认 SPI 是 **SCK=7 / MOSI=11 / MISO=9 / SS=12**（`pins_arduino.h`）。
而 `03_tft_test` 画的屏幕接线是 **SCK=9 / MOSI=10 / CS=12 / DC=11**。
如果只调用 `tft.initR()`，库会用默认 SPI（MOSI=11 同时又是 DC=11），屏幕不会正常显示。

所以本目录的 `03_tft_test`、`04_ui_test`、`06_system` 都在 TFT 初始化前加了：

```cpp
SPI.begin(9, -1, 10, -1);
```

### 2.2 S2 的 ADC 默认 13 位

`02_input_test` 和 `04_ui_test` 都加了：

```cpp
analogReadResolution(12);
```

否则电位器读数 0–8191，百分比就会显示 200%。本包已修正并限制 0–100%。

---

## 3. 急停分压检测（06_system / 05_motor_test）

`总执行路线图` 第 4 阶段要求 `#define HAS_ESTOP 1`，屏上显示急停状态、松开不自动恢复。

**推荐接法**：

```
电机 12V 节点（急停 NC 之后）── 100kΩ ──┬── GPIO14
                                         └── 33kΩ ── GND
```

- 未按急停：12V 经 100k/33k → GPIO14 约 **2.98V**（HIGH）
- 按下急停：电机节点 0V → GPIO14 **0V**（LOW）
- `06_system` 检测到 LOW：立即电机 PWM=0、进入 ESTOP、蜂鸣、屏幕显示 `ESTOP`。
- 松开急停后：状态保持 `ESTOP REL`，**不会自动恢复**；必须按 **OK**（START）才重新启动。
- **XL1509 的输入必须在急停之前取电**（A 案）。否则急停按下 S2 Mini 直接掉电，GPIO14 检测和屏显示都做不了。
  - `接线总表(1).md` 的电源树 §2/§3 是 A 案，优先按它；
  - `总执行路线图` 2.3 写的“XL1509 输入接 X2”与 A 案冲突，请和电控确认，**最终要让控制侧在急停前取电**。
- 如果现在还没接 100k/33k 分压：把 `05_motor_test.ino` 和 `06_system/config.h` 的 `HAS_ESTOP` 改成 **0**。否则 GPIO14 悬空可能误报 E-STOP。
- 急停的 NC 仍然直接串在电机 12V 上，是**硬件断电**；GPIO14 只是软件显示，不能代替 NC。

---

## 4. `06_system` 怎么操作

**上电**：TFT 第 1 页（运行页）显示：实际 rpm、目标 rpm、状态、模式、时间、P1/P2、POT。

- **OK**：启动 / 停止。
- **左/右**：第 1 页 → 第 2 页（设置页）。
- **第 2 页**：上/下选 P1、P2、T1、T2、MODE；左/右调值；**OK 返回**。
  - MODE = MANUAL：START 后用电位器实时调速（0–1500 rpm）。
  - MODE = AUTO：START 后 500 rpm×5 s → 1200 rpm×15 s → DONE。
- **急停**：按了立即停；屏幕 ESTOP；松开显示 ESTOP REL；再按 **OK** 才重新启动。
- **蜂鸣器**：启动 1 短、换段 2 短、完成 3 短、急停 6 短。
- **串口 115200**：`s` 启动、`x` 停止、`m` 切 MANUAL/AUTO、`l` 状态、`h` 帮助；
  10 Hz 日志 `LOG,ms,state,mode,target,rpm,fg,duty,pot,estop`。

### 默认模式

`DEFAULT_AUTO_MODE 0` = MANUAL。这样符合路线图“按 START → 电机转；调电位器 → 转速跟随”。
如果要直接演示两段速，在第 2 页把 MODE 切到 AUTO，或改 `config.h` 的 `DEFAULT_AUTO_MODE 1`。

### 电机起转

B3040M 500 rpm 只需约 13.5% 占空比，低于死区。`06_system` 的 `MotorController` 已做：
**40% 占空比 300 ms 起步**，再在约 0.5–1 s 收到目标。不要改成从 0 爬。

---

## 5. `05_motor_test` 串口命令

| 命令 | 作用 |
|---|---|
| `P 0~1023` | PWM 占空比（`P204`≈20%，`P512`≈50%，`P1023`=100%） |
| `D 0` / `D 1` | 方向 |
| `S` | 停电机 + 清急停锁存 |
| `Z` | `fgTotal` 清零（标 FG_PPR） |
| `?` | 帮助 |

- FG_PPR 标定：`P 0` 停 → `Z` → 手转 10 圈 → `fgTotal` 增量 ÷ 10 = **FG_PPR**。
- 把结果填进 `06_system/config.h` 的 `FG_PPR`（默认 1）。
- `05_motor_test` 的 `HAS_ESTOP` 默认 1；没接分压就改 0。

---

## 6. 上电/测试顺序（路线图阶段 1→6）

1. 只插 USB：烧 `01_blink` → LED 闪。
2. 烧 `02_input`：5 键逐个正常，电位器 0–4095。
3. 烧 `03_tft_test`：看彩条/run；颜色或偏移不对改 `INITR_*TAB`。
4. 烧 `04_ui_test`：5 键变绿，百分比 0–100%。
5. 烧 `05_motor_test`：先只接电机 12V（限流 4A），`P204`/`P512` 看转，`D` 换向，FG 有读数。
6. 烧 `06_system`：先 MANUAL 试 OK/电位器/STOP；再 AUTO 试两段速；最后接分压试急停。
7. 急停未接分压时 `HAS_ESTOP=0`；接好分压后改回 1 再烧。

**安全**：USB 与 XL1509 5V **不要同时接 S2 Mini 的 5V**；先 USB 烧录，烧完拔 USB 再接 5V。
12V 不经过面包板；急停 NC 只串电机 +12V。

---

## 7. 仍需你现场确认的两件事

1. **TFT 实际接的是 9/10/12/11 还是 12:58 的 12/11/10/9**。本程序按 03/04 最新版 9/10/12/11；如果线还是旧的，改 `06_system/config.h` 的 `PIN_TFT_*` 及 `ui.cpp` 的 `SPI.begin(...)` 两处即可。  
2. **急停分压是否已接**：没接把 `HAS_ESTOP` 改 0；接好后改 1，并保证 XL1509 在急停前取电（A 案）。

> 目前六套程序已在 `esp32:esp32:lolin_s2_mini` 下编译通过；硬件实测需要你上板后确认。

## 8. 本机编译结果（已实际编译）

| 程序 | Flash | RAM |
|---|---:|---:|
| `01_blink_s2mini` | 303,506 B | 38,120 B |
| `02_input_test` | 313,654 B | 38,280 B |
| `03_tft_test` | 347,446 B | 39,728 B |
| `04_ui_test` | 356,670 B | 39,880 B |
| `05_motor_test` | 315,362 B | 38,936 B |
| `06_system` | 374,266 B | 40,760 B |

构建环境：Arduino ESP32 core 3.3.3-cn，FQBN `esp32:esp32:lolin_s2_mini`。

> 这份代码基于 23:xx 的最新 03/04 程序；如果你们后来又把 TFT/按键接线改了，请把新的引脚发我，或者改 `06_system/config.h` 的 PIN_*。目前没有可用 COM 口，所以还**没有上板实测**。
