# ESP32-S3 宠物自动补水器固件说明（方案 B · 实拍硬件定制版）

主程序文件：[pet_water_dispenser.ino](./pet_water_dispenser.ino)

本固件面向实拍全套硬件：**合宙 `CORE-ESP32S3-A10`（`LUATOS.COM/T/ESP32S3`）+ 双 `HW-803` 继电器 + 绿色水位检测模块 + `HC-SR04` 超声波 + 红色浊度模块 + 蓝色 `TDS BOARD V1.0` + 红绿 LED + 双 `KCD1` 船型开关**，**零第三方库依赖**，Arduino IDE 直接编译烧录。

---

## 1. Arduino IDE 烧录设置（合宙 `CORE-ESP32S3-A10` 必看）

实拍主控板载 **`CH343`** USB 转串口芯片、**`PSRAM` 焊盘空焊**；正面右侧 1 位黑色拨码开关是 **`USB / CH343` 模式切换开关**（不是电源开关！上方印 `USB`/开关本体 `ON` 侧，下方印 `CH343`/开关本体 `1` 侧，出厂实拍已在 `CH343` 侧）：

1. 开发板选择：`ESP32S3 Dev Module`
2. **`PSRAM`：`Disabled`**（⚠️ 必选！实拍主板未焊接 PSRAM，开启会导致反复重启）
3. **推荐串口模式（与出厂实拍拨码一致）**：
   - 保持拨码开关拨在 **`CH343`（`1` 侧，勿拨向 `ON/USB`）**，电脑安装 `CH343SER` 串口驱动；
   - **`USB CDC On Boot`：`Disabled`**，端口选择 `CH343` 对应的 COM 口，串口监视器波特率 **`115200`**。
4. **免驱备选模式**：若将拨码开关拨向 **`USB`（`ON` 侧）** 走 ESP32-S3 原生 USB，则须把 **`USB CDC On Boot` 改为 `Enabled`**，否则串口无输出。

---

## 2. 真实丝印引脚与默认开关宏总览（与 `docs/wiring_and_assembly.md` 100% 一致）

> ⚠️ **绿色水位检测模块重大防呆纠偏**：实拍模块背面丝印清清楚楚标着 **`+` = 棕色线（接 `3V3`）**、**`-` = 黄色线（接 `GND`）**、**`O` = 黑色线（接 `G4` 信号输入）**！**严禁把黑线当 GND 接！**

| 实拍主板丝印 | 固件引脚宏 | 对应模块与实拍丝印 | 默认启用宏 | 说明 |
|---|---|---|---|---|
| **`G1`** *(ADC1_CH0)* | `PIN_TURBIDITY` | 红色浊度模块 `OUT` | `ENABLE_TURBIDITY = 1` | `3V3` 供电，已开启模拟 ADC 浊度监测（未接时改 `0`） |
| **`G2`** *(ADC1_CH1)* | `PIN_TDS` | 蓝色 `TDS BOARD V1.0` `AO` | `ENABLE_TDS = 0` | `LMV324A` 接 `3V3`（0~2.3V），焊好排针后改为 `1` |
| **`G4`** *(ADC1_CH3)* | `PIN_BASIN_SENSOR` | 绿色水位模块 **`O`（黑线！）** | `ENABLE_BASIN_SENSOR = 1` | NPN 开漏输出配 `INPUT_PULLUP`（`HIGH`=缺水 / `LOW`=有水；`+`棕 `3V3`，`-`黄 `GND`） |
| **`G6`** | `PIN_RELAY_PUMP` | `HW-803 #1` 补水泵 `IN` | 常驻必接 | H 档 `HIGH`=抽水 / `LOW`=停泵，上电先置 `LOW` |
| **`G7`** | `PIN_RELAY_AUX` | `HW-803 #2` 预留继电器 `IN` | `ENABLE_RELAY2 = 0` | H 档，上电无论是否启用均先置 `LOW` |
| **`G8`** | `PIN_ULTRA_TRIG` | `HC-SR04` `Trig` | `ENABLE_ULTRASONIC = 1` | 10µs 触发脉冲，已开启（`ULTRASONIC_NO_ECHO_AS_FAULT = 0` 防首调误锁） |
| **`G9`** | `PIN_ULTRA_ECHO` | `HC-SR04` `Echo` | `ENABLE_ULTRASONIC = 1` | 纯 `INPUT`，5V 供电必经外部分压 ≤3.3V（未接分压时请改 `0`） |
| **`G12`** | `PIN_PAUSE_SWITCH` | `KCD1 #2` 船型开关（可选） | `ENABLE_PAUSE_SWITCH = 0` | `INPUT_PULLUP` 接 `G12` 与 `GND`，闭合 `LOW`=暂停 |
| **`G13`** | `PIN_LED_GREEN` | 绿色 LED 正极（串限流电阻） | `ENABLE_LEDS = 1` | 待机/冷却常亮、补水慢闪 |
| **`G14`** | `PIN_LED_RED` | 红色 LED 正极（串限流电阻） | `ENABLE_LEDS = 1` | 水质超标常亮、水箱空/超时严重故障快闪 |

*(避开：`G0` Boot、`G3` Strapping、`G10(A)`/`G11(B)` 板载 LED、`PWB`/`RST`；`KCD1 #1` 纯硬件串接在 12V 水泵正极作总断电开关。)*

---

## 3. 红绿 LED 状态速查表

| 系统状态 | 绿色 LED (`G13`) | 红色 LED (`G14`) |
|---|---|---|
| 上电自检 (`BOOT_SAFE`, 1s) | 常亮 | 常亮（确认双灯接线正常） |
| 正常待机 (`IDLE`) / 冷却 (`COOLDOWN`) | 常亮 | 水质正常灭 / 水质超标**常亮** |
| 正在补水 (`PUMPING`) | **慢闪** (1Hz) | 水质正常灭 / 水质超标**常亮** |
| 储水箱空箱 (`FAULT_TANK_EMPTY`) / 超时锁死 (`FAULT_TIMEOUT`) | 灭 | **快闪** (~3Hz 严重报警) |
| 串口自测 (`MANUAL_TEST`) / KCD1 暂停 (`PAUSED`) | 与红灯**交替慢闪** | 与绿灯**交替慢闪** |

---

## 4. 串口交互自测与传感器标定流程（115200 波特率）

按 `docs/wiring_diagram.html` 完整接线后（首次通电建议先断开 12V 电源只插 USB 干测），可按顺序验证全套逻辑：

1. `help`：查看全部串口指令。
2. `status`：实时打印状态机、双继电器、绿色水位引脚 `HIGH(1)/LOW(0)`、超声波距离 `cm`、浊度 `ADC/V`、TDS `V/ppm`。
3. `led test`：依次点亮绿灯 → 红灯 → 双亮，2 秒后自动恢复。
4. `pulse 2000`：点动吸合 `HW-803 #1` 两秒后自动断开（从自动态发起时，结束后**自动恢复 `IDLE`**，可直接继续下一步）。
5. `pump on` / `pump off`：手动吸合/断开 `HW-803 #1`（会停留在手动自测态，测完请发 **`mode auto`** 恢复自动监控）。
6. `sim basin low` → 2 秒防抖后自动吸合抽水：
   - 发 `sim basin ok`：1 秒防抖 + 1.5 秒补水余量后停泵，进入 30 秒冷却；
   - 或等待 15 秒不恢复：触发防溢出超时锁死（红灯快闪），**请先发 `sim basin ok` 或 `sim clear`，再发 `reset` 解锁**（避免 2 秒后再次进入模拟抽水）。
7. `sim tank empty` → 触发超声波防干烧锁死（红灯快闪）；发 `sim tank ok` 等待 5 秒自动恢复（或 `sim clear` + `reset`）。
8. `sim water dirty` → 3 秒防抖后触发水质超标（红灯常亮）；发 `sim water ok` 或 `sim clear` 恢复。
9. 若已接上 `HW-803 #2` 并将 `ENABLE_RELAY2` 改为 `1`：可用 `pulse2 2000`、`relay2 on` / `relay2 off` 测试第 2 路继电器。

---

## 5. 接上实拍传感器后的 3 项快速标定

1. **绿色水位模块 (`G4`)**：装在水盆低水位线，不接 12V，分别在干/湿状态下串口输入 `status` 看 `引脚=HIGH(1)/LOW(0)`。实测本批绿色模块为 **NPN 开漏输出**，固件已适配 `BASIN_DRY_DIGITAL_LEVEL = HIGH` + `BASIN_SENSOR_NPN_OPEN_DRAIN = 1`（空杯/缺水=`HIGH`、有水/手按=`LOW`）；若更换为其他推挽反相模块，可按实测调整这两个宏。
2. **`HC-SR04` 超声波 (`G8/G9`)**：已默认 `ENABLE_ULTRASONIC = 1`（确认 5V 供电与 **`Echo` 外部分压电阻进 `G9`** 已接牢）；架在储水箱盖子上朝下对准水面，串口输入 `status` 看空箱与有水时的 `距离=xx.x cm`，微调 `TANK_EMPTY_DIST_CM`（默认 `18.0f`）和 `TANK_OK_DIST_CM`（默认 `15.0f`）。确认回波稳定后可将 `ULTRASONIC_NO_ECHO_AS_FAULT` 从 `0` 改为 `1` 启用探头断线保护。
3. **浊度 (`G1`) & 可选 TDS (`G2`)**：红色浊度已默认 `ENABLE_TURBIDITY = 1`（若后续焊好 TDS 排针再将 `ENABLE_TDS` 改为 `1`），用清水与浑水各发一次 `status` 读出 `ADC`，微调 `TURBIDITY_DIRTY_ADC` / `TURBIDITY_CLEAN_ADC`（以及可选 `TDS_WARN_HIGH_PPM` / `TDS_RECOVER_LOW_PPM`）。
