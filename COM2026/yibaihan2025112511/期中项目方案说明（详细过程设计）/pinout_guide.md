# ESP32-S2 Mini 引脚详解

> 针对 **LOLIN / WEMOS S2 Mini**（也常写作 ESP32-S2Mini、S2 Mini）这块 34.3 × 25.4 mm 的 D1 mini 形态开发板。资料来源：Wemos 官方引脚图/原理图、Espressif ESP32-S2 数据手册与 ESP-IDF 文档（链接见文末）。

---

## 1. 板子概况

| 项目 | 参数 |
|---|---|
| 主控 | ESP32-S2FN4R2（单核 Xtensa LX7 @ 240 MHz） |
| Flash | 4 MB（片内封装，占用 GPIO26–32） |
| PSRAM | 标称 2 MB（片内 QSPI）；部分批次可能无 PSRAM，以启动时打印为准 |
| 无线 | 2.4 GHz Wi-Fi b/g/n；**没有蓝牙**（S2 本身不带 BT） |
| USB | 原生 USB Type-C，走 USB-OTG 的 CDC；**没有 USB-UART 桥芯片** |
| UART0 | TX=GPIO43、RX=GPIO44，**未引出** |
| 板载 LED | 接 **GPIO15**，高电平点亮（IO15 → 2 kΩ → LED → GND） |
| 按键 | BOOT = GPIO0（按下接地），RESET = EN（CHIP_PU） |
| 供电 | 板载 3.3 V LDO（ME6211C33）；`VBUS` = USB 5 V |
| 排针 | 两侧各 2×8，共 32 焊盘，其中 **27 个是用户 GPIO** |
| 逻辑电平 | **3.3 V**，所有 GPIO 均不耐 5 V |
| 尺寸 | 34.3 × 25.4 mm，2.54 mm 间距，可插 D1 mini 扩展板（注意扩展板必须是 3.3 V 逻辑） |

---

## 2. 物理引脚排布（USB-C 朝上，元件面视角）

板子每条长边有内外两排焊盘。下表从 USB 端开始往下数，共 8 行：

| 行 | 左外排 | 左内排 | 右内排 | 右外排 |
|---|---|---|---|---|
| 1 | VBUS（USB 5V） | GPIO15（板载 LED） | GPIO14 | 3V3 |
| 2 | GND | GND | GPIO13 | GPIO12 |
| 3 | GPIO16 | GPIO17 | GPIO10 | GPIO11 |
| 4 | GPIO18 | GPIO21 | GPIO8 | GPIO9 |
| 5 | GPIO33 | GPIO34 | GPIO6 | GPIO7 |
| 6 | GPIO35 | GPIO36 | GPIO4 | GPIO5 |
| 7 | GPIO37 | GPIO38 | GPIO2 | GPIO3 |
| 8 | GPIO39 | GPIO40 | GPIO1 | EN（复位） |

- **BOOT 按键**在顶部、GPIO15 与 GPIO14 之间，按下把 GPIO0 接地。
- **板载 LED** 在 USB 口旁边，丝印 "15"，由 GPIO15 驱动。
- **PCB 天线**在板子下半部中间，附近尽量不要布置大面积金属。

配套的位置示意图见同目录 `pinout.svg`（彩色标注安全/受限/禁用引脚）。

---

## 3. 27 个用户 GPIO 能力总表

说明：ADC1 可与 Wi-Fi 同时使用；**ADC2 在 Wi-Fi 开启时读数不可用**（芯片级限制）。触摸通道 T1–T14 对应 GPIO1–GPIO14（T0 为内部降噪保留，T14 可作防水屏蔽）。RTC GPIO 可在深度睡眠中保持状态或唤醒。

| GPIO | 板上位置 | ADC | DAC | 触摸 | RTC | 关键复用 / 注意 | 建议 |
|---|---|---|---|---|---|---|---|
| 1 | 右内 8 | ADC1_CH0 | — | T1 | 有 | 普通 GPIO，ADC1 | ★ 推荐 |
| 2 | 右内 7 | ADC1_CH1 | — | T2 | 有 | 普通 GPIO，ADC1 | ★ 推荐 |
| 3 | 右外 7 | ADC1_CH2 | — | T3 | 有 | 普通 GPIO，ADC1 | ★ 推荐 |
| 4 | 右内 6 | ADC1_CH3 | — | T4 | 有 | 普通 GPIO，ADC1 | ★ 推荐 |
| 5 | 右外 6 | ADC1_CH4 | — | T5 | 有 | 普通 GPIO，ADC1 | ★ 推荐 |
| 6 | 右内 5 | ADC1_CH5 | — | T6 | 有 | 普通 GPIO，ADC1 | ★ 推荐 |
| 7 | 右外 5 | ADC1_CH6 | — | T7 | 有 | 普通 GPIO，ADC1 | ★ 推荐 |
| 8 | 右内 4 | ADC1_CH7 | — | T8 | 有 | 普通 GPIO，ADC1 | ★ 推荐 |
| 9 | 右外 4 | ADC1_CH8 | — | T9 | 有 | FSPI_HD 复用；未接 SPI 从机时可随便用 | ○ 注意 |
| 10 | 右内 3 | ADC1_CH9 | — | T10 | 有 | FSPI_CS 复用 | ○ 注意 |
| 11 | 右外 3 | ADC2_CH0 | — | T11 | 有 | FSPI_D；ADC2 与 Wi-Fi 冲突 | ○ 注意 |
| 12 | 右外 2 | ADC2_CH1 | — | T12 | 有 | FSPI_CLK；ADC2 与 Wi-Fi 冲突 | ○ 注意 |
| 13 | 右内 2 | ADC2_CH2 | — | T13 | 有 | FSPI_Q；ADC2 与 Wi-Fi 冲突 | ○ 注意 |
| 14 | 右内 1 | ADC2_CH3 | — | T14 | 有 | FSPI_WP；触摸屏蔽通道默认用 T14 | ○ 注意 |
| 15 | 左内 1 | ADC2_CH4 | — | — | 有 | **板载 LED**；复用 XTAL_32K_P（未焊外部 32k 晶振） | ○ 注意 |
| 16 | 左外 3 | ADC2_CH5 | — | — | 有 | 复用 XTAL_32K_N（未焊外部 32k 晶振） | ○ 注意 |
| 17 | 左内 3 | ADC2_CH6 | **DAC1** | — | 有 | 8-bit DAC，可做简易音频/模拟输出 | ○ 注意 |
| 18 | 左外 4 | ADC2_CH7 | **DAC2** | — | 有 | 8-bit DAC；ADC2 与 Wi-Fi 冲突 | ○ 注意 |
| 19 | 未引出 | ADC2_CH8 | — | — | 有 | **USB D−**，绝对不要挪用 | ✕ 禁用 |
| 20 | 未引出 | ADC2_CH9 | — | — | 有 | **USB D+**，绝对不要挪用 | ✕ 禁用 |
| 21 | 左内 4 | — | — | — | 有 | 纯数字 GPIO，可深度睡眠唤醒 | ★ 推荐 |
| 26–32 | 未引出 | — | — | — | — | 内部 Flash / PSRAM 占用 | ✕ 禁用 |
| 33 | 左外 5 | — | — | — | — | SPI 扩展脚；本板 PSRAM 为 QSPI，故空闲 | ★ 推荐 |
| 34 | 左内 5 | — | — | — | — | 同上 | ★ 推荐 |
| 35 | 左外 6 | — | — | — | — | 同上 | ★ 推荐 |
| 36 | 左内 6 | — | — | — | — | 同上 | ★ 推荐 |
| 37 | 左外 7 | — | — | — | — | 同上（octal PSRAM 变体会占用） | ★ 推荐 |
| 38 | 左内 7 | — | — | — | — | 同上 | ★ 推荐 |
| 39 | 左外 8 | — | — | — | — | JTAG MTCK，作 GPIO 会失去 JTAG 时钟 | ○ 注意 |
| 40 | 左内 8 | — | — | — | — | JTAG MTDO | ○ 注意 |
| 43 / 44 | 未引出 | — | — | — | — | UART0 TX / RX（ROM 日志走这里） | ✕ 禁用 |
| 45 | 未引出 | — | — | — | — | Strapping：Flash 电压选择 | ✕ 禁用 |
| 46 | 未引出 | — | — | — | — | Strapping：启动模式 + ROM 日志，仅输入、固定下拉 | ✕ 禁用 |

> 表内 ADC/DAC/触摸/RTC 是芯片级能力；ESP32-S2 通过 GPIO 矩阵可以把大多数外设信号路由到任意 GPIO，所以表中是"原生映射"，不是唯一选择。

---

## 4. 电源与系统引脚

| 焊盘 | 说明 |
|---|---|
| **VBUS** | USB Type-C 的 5 V 电源。接 USB 时可为 5 V 外设（如舵机）供电；**不接 USB 时无输出**。 |
| **3V3** | 板载 LDO 输出的 3.3 V。给芯片和小功率传感器供电；驱动能力有限，舵机/大电流负载请用 VBUS 并独立供电。 |
| **GND** | 地，板上共有 2 个 GND 焊盘；所有外设必须与板子共地。 |
| **EN** | CHIP_PU 复位脚，低电平复位，板上 RESET 按键接到它。 |
| **BOOT** | 内部连 GPIO0，按下接地，用于进入下载模式。 |

### 启动模式（Strapping 引脚）

| 引脚 | 上电默认值 | 决定什么 | 板上状态 |
|---|---|---|---|
| GPIO0 | 弱上拉（高） | **启动模式**：高 = 从 Flash 启动；低 = 下载模式 | 接 BOOT 按键，按下接地 |
| GPIO45 | 弱下拉（低） | Flash 电压：低 = 3.3 V，高 = 1.8 V | 未引出，保持默认 |
| GPIO46 | 弱下拉（低），仅输入 | 启动模式 + ROM 日志输出 | 未引出，保持默认 |

正常启动条件：GPIO0 = 高；下载模式：GPIO0 = 低且 GPIO46 = 低。

**这块板没有自动下载电路**（没有把 DTR/RTS 接到 EN/IO0）。用 Arduino IDE 烧录时如果失败：按住 BOOT → 点按 RESET → 松开 BOOT，让 ROM 以 CDC 设备枚举后再上传。

---

## 5. 实战建议与常见坑

1. **做普通数字 I/O 优先选 GPIO1–8、21、33–38**：没有启动/USB/Flash 复用，最省心。
2. **需要模拟输入且同时开 Wi-Fi → 只能用 ADC1（GPIO1–10）**；ADC2（GPIO11–20）在 Wi-Fi 开启期间读数无效。
3. **需要模拟输出 → GPIO17/18 是 8-bit DAC**，直接 `dacWrite()` 即可；当数字口用也完全没问题（本项目就是这样用它们驱动 LED）。
4. **触摸按键 → GPIO1–14 分别对应 T1–T14**；T0 是内部降噪保留，T14 默认可作防水屏蔽通道。
5. **GPIO15 板载 LED**：拿它当输入或外接东西时会受 LED 影响；本项目刻意避开，用了 17/18。
6. **GPIO19/20、26–32、43–46 不要碰**：分别被 USB、Flash/PSRAM、UART0/启动配置占用，且大多没引出。
7. **3.3 V 逻辑**：不要直接接 5 V 传感器输出；LED 要串限流电阻。
8. **GPIO33–37 与 PSRAM**：本板标称 QSPI PSRAM，所以这 8 个脚空闲；如果你换到 octal PSRAM 版本，33–37 会被占用。
9. **ADC2 与 Wi-Fi 冲突是芯片限制**，不是接线错误；遇到读数异常先关 Wi-Fi 验证。
10. **串口监视器**：S2 只有 USB CDC，没有硬件串口桥；Arduino IDE 里把 `USB CDC On Boot` 设为 Enabled，端口才会出现。

### 本项目（密码锁）的引脚选择复盘

| 用途 | GPIO | 理由 |
|---|---|---|
| 键盘行 R1–R4 | 1, 2, 3, 4 | ADC1 区，普通数字输出，最安全 |
| 键盘列 C1–C4 | 5, 6, 7, 8 | 同上，配内部上拉即可 |
| 绿灯 | 17 | 输出口；DAC1 脚当数字用无副作用 |
| 红灯 | 18 | 输出口；DAC2 脚当数字用无副作用 |
| 蜂鸣器 | 21 | 纯数字 GPIO，带 RTC 功能 |
| 舵机（可选） | 33 | 空闲 SPI 扩展脚，避开 Flash 区 |

---

## 6. 参考资料

- Wemos 官方 S2 Mini 引脚图与原理图：<https://www.wemos.cc/en/latest/s2/s2_mini.html>
- Espressif ESP32-S2 GPIO & RTC GPIO：<https://docs.espressif.com/projects/esp-idf/zh_CN/v5.0.1/esp32s2/api-reference/peripherals/gpio.html>
- Espressif ESP32-S2 DAC：<https://docs.espressif.com/projects/esp-idf/zh_CN/latest/esp32s2/api-reference/peripherals/dac.html>
- Espressif ESP32-S2 触摸元件：<https://docs.espressif.com/projects/esp-idf/zh_CN/v5.2.2/esp32s2/api-reference/peripherals/touch_element.html>
- 板级硬件整理（物理排布、Caveats）：<https://github.com/Mi-Bee-Studio/esp32-s2-mini/blob/main/README.zh.md>
