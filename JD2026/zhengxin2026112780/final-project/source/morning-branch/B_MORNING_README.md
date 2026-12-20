# B 端：OLED 128×64 线框立方体（ESP32‑S2 Mini + Arduino IDE）

这是项目里 **B 的部分**：在 0.96 寸 SSD1306 OLED 上画透明线框立方体，并接收 **A 的实际串口数据** 让它同步转动、缩放。

> 屏幕接线和驱动沿用你本机已有的 OLED 草图：`Adafruit_SSD1306` + `Adafruit_GFX`，I²C `SDA=GPIO33`、`SCL=GPIO35`、地址 `0x3C`。B 端不需要 MPU6050，也不需要 EC11。

## 1. 这次按 A 的真实代码改了什么

对照了 A 的实际文件 [`MPU6050_Attitude.ino`](C:/Users/zheng/Downloads/MPU6050_Attitude.ino)。它**不是**上一轮假设的 `pitch=..., roll=...`，而是：

```text
Serial，115200 baud，8N1，约 50 Hz，每行 5 列 CSV：
t_ms,roll,pitch,yaw,zoom
123456,12.34,-5.67,0.12,1.00

启动时还会打印中文日志、I²C 扫描、校准信息；
可能还会出现 #ENC 开头的诊断行；正式数据前会有一行表头。
```

| CSV 列 | 含义 | 单位 / 范围 |
|---|---|---|
| `t_ms` | A 开机后的毫秒数 | 无符号整数 |
| `roll` | 绕 X 轴横滚角，**第 2 列** | 度 |
| `pitch` | 绕 Y 轴俯仰角，**第 3 列** | 度 |
| `yaw` | 绕 Z 轴相对偏航角 | 度，约 −180°…+180° |
| `zoom` | A 的 EC11 编码器控制的缩放倍数 | 0.2…5.0 |

所以 B 的最终版现在：

- 只接受**数字开头、逗号分隔的 5 列数字行**，自动跳过 A 的中文日志、表头、空行和 `#ENC` 行。
- **列序严格按 `roll, pitch, yaw, zoom`** 解析，不再按字母顺序猜；屏幕上仍按 `P`（pitch）、`R`（roll）、`Y`（yaw）、`Z`（zoom）显示，方便核对。
- 把 **4 个量都用上**：`yaw` 绕 Z 轴转，`roll` 绕 X 轴转，`pitch` 绕 Y 轴转，`zoom` 缩放盒子。
- 同时支持两路输入：`GPIO18` 的硬件 UART1，以及 B 自己的 USB 串口（用于电脑转发，见第 4 节）。

上一轮我在 `C:\期末项目` 里生成的 A 端文件已经删除：`A_MPU6050_Final/`、`A_MPU6050_RawTest/`、旧 `README.md`、旧 `docs/wiring.png`、旧 `docs/wiring.svg`、旧 `tools/verify_filter.py`。`C:\Users\zheng\Downloads\MPU6050_Attitude.ino` 是 A 的原始文件，没有改动。

## 2. 交付物

| 文件 | 用途 |
|---|---|
| [B_OLED_Hello.ino](B_OLED_Hello/B_OLED_Hello.ino) | 第 1 步：点亮屏幕，显示 `Hello B!`、一行状态字和一条水平线 |
| [B_Cube_Static.ino](B_Cube_Static/B_Cube_Static.ino) | 第 2 步：固定 `pitch=+28°、roll=+22°` 画静止线框立方体，先确认 8 个顶点、12 条边 |
| [B_Cube_Final.ino](B_Cube_Final/B_Cube_Final.ino) | 最终版：解析 A 的 CSV，用 roll / pitch / yaw / zoom 驱动立方体；无 A 时自动 DEMO 自检 |
| [docs/wiring_b.png](docs/wiring_b.png)（[SVG 源](docs/wiring_b.svg)） | B 端接线速查图 |
| [tools/verify_b_logic.py](tools/verify_b_logic.py) | 电脑端自检：CSV 接受/忽略规则、8 顶点 12 边、旋转/投影视窗范围 |
| [tools/render_oled_preview.py](tools/render_oled_preview.py) | 生成像素级模拟预览图和 DEMO 动图（不是实物拍摄） |
| [tools/bridge_serial.ps1](tools/bridge_serial.ps1) | 备选接法：两块板都只插电脑时，把 A 的 CSV 从 A 的 COM 口转发到 B 的 COM 口 |

## 3. 接线：B 端只有 5 根线

![B 端接线速查图](docs/wiring_b.png)

### OLED 的 4 根线（先单独接好）

| OLED 引脚 | 接 ESP32‑S2 Mini | 说明 |
|---|---|---|
| `VCC` | `3.3V` / `3V3` | 用 3.3V；不要接 5V 或 VBUS |
| `GND` | `GND` | 公共地 |
| `SDA` | `GPIO33`（丝印 `33`） | I²C 数据 |
| `SCL` | `GPIO35`（丝印 `35`） | I²C 时钟 |

这和你本机 `Documents\Arduino\oled`、`sketch_dec13b` 里能用的 OLED 设置一致：Adafruit SSD1306、128×64、地址 `0x3C`、`Wire.begin(33, 35)`。如果实物屏幕背面/资料标明是 `0x3D`，或串口扫描只找到 `0x3D`，把三份草图顶部的 `OLED_I2C_ADDR` 改为 `0x3D`。若扫描没有任何设备，先检查这 4 根线是否虚接/接反。

### 接 A 的数据：优先硬件 UART

A 的 `MPU6050_Attitude.ino` 只把 CSV 打到它自己的 `Serial`，没有额外镜像口。因此要让 B 直接收，A 的 `Serial` 必须从**硬件 UART 的 TX 引脚**出来：

| A 板（运行 MPU6050_Attitude.ino） | 接到 B 的 ESP32‑S2 Mini | 说明 |
|---|---|---|
| `TX`（**UART0 GPIO43**，丝印可能是 `TX`/`TXD`/`43`） | `GPIO18`（B 的 UART1 **RX**） | 单向：A 发 → B 收 |
| `GND` | `GND` | **必须共地**，两块板都要接 |

前提核对：

- A 的草图注明开发板是 `ESP32S2 Dev Module`。在这个板型下，`USB CDC On Boot = Disabled`（默认）时 `Serial` 走 UART0，TX 是 GPIO43；这正是 A 草图里用的 `Serial.printf(...)` 输出口。A 使用的 MPU6050 引脚是 GPIO8/9、编码器是 GPIO16/17/18，GPIO43 没有冲突。
- 如果 A 那边把 `USB CDC On Boot` 改成了 `Enabled`，或者 A 实际用的是一块没有引出 GPIO43 的板子（例如只插 USB‑C 的 S2 Mini），A 的 CSV 只会出现在 USB 上，GPIO43 不会输出——这时**不要接 A 的 TX43 给 B**，改用下面的“电脑转发”或让 A 把同样的 CSV 镜像到某个空闲 GPIO 的硬件 UART TX（避开 A 已用的 8/9、16/17/18，3.3V 逻辑，共地，B 仍接 GPIO18）。
- 两块板都是 3.3V 逻辑，不需要电平转换；不要把 5V 接到 B 的 GPIO18。不要把 A 的 RX 接到 B 的 TX（本方案 B 不向 A 发数据）。如果 A 和 B 用两个独立电源，必须额外接 GND；如果都由同一台电脑 USB 供电，地通常已连通，仍建议接 GND。

### 备选：两块板都只插 USB，用电脑转发 A 的 CSV

B 的最终版也监听自己的 USB 串口。不需要改 A 的草图，也不需要焊 UART：

1. A、B 分别用 USB 线接电脑，记住设备管理器里的两个 COM 口（例如 A=`COM5`，B=`COM7`）。
2. 关闭占用这两个口的 Arduino 串口监视器及其他串口工具。
3. 在 PowerShell 运行：

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File "C:\期末项目\tools\bridge_serial.ps1" -FromCom COM5 -ToCom COM7
   ```

   把 `COM5` 换成 A 的端口、`COM7` 换成 B 的端口。脚本只把以数字开头、正好 5 列数字的 CSV 行转发给 B，A 的中文日志/表头不会发给 B。按 `Ctrl+C` 停止。两块板保持 115200 波特率。
4. 脚本打开 B 的 USB 口时 B 可能重启，这是 S2 Mini 原生 USB 的正常现象；等它启动，A 校准结束开始输出 CSV 后，B 会在 1.2 秒内从 `DEMO` 自动切到实心点 `A OK`。

说明：这个转发脚本依赖 Windows 的 .NET SerialPort；本机只做了语法和 CSV 过滤规则的检查，**没有在真实双板上运行过**。如果你的 A 是 `ESP32S2 Dev Module` 且能引出 GPIO43，优先用上面的硬件 UART 接法，步骤更少。

## 4. Arduino IDE 上传

本机已装 `esp32:esp32 3.3.2-cn`，也已装 `Adafruit SSD1306 2.5.18`、`Adafruit GFX Library 2.0.0`、`Adafruit BusIO 1.17.4`，不需要再装库。步骤与普通 Arduino 草图相同：

1. 用能传数据的 USB‑C 线接 B 的 S2 Mini（只做 B 单独测试时先不用接 A）。
2. 打开对应 `.ino`，`工具 → 开发板 → esp32 → LOLIN S2 Mini`；`USB CDC On Boot → Enabled`（默认）；端口选 B 的 COM 口。
3. 如果上传失败：按住板上的 `0` 键 → 点一下 `RST` → 松开 `0` → 点上传 → 上传完成后点一下 `RST`。
4. 打开串口监视器，波特率 **115200**。若打开时板子重启，等它重新启动即可。
5. 按第 5 节顺序：先 Hello，再 Static，最后 Final。

> 如果 B 在跑 Final 时同时开着串口监视器，而电脑上的桥接脚本也要写 B 的 COM 口，串口监视器会占用端口，必须先关掉监视器再运行桥接脚本。用硬件 UART 直连时，B 的串口监视器只用于看日志，可以一直开着。

## 5. 三步验收（按顺序做）

### 第 1 步：B_OLED_Hello.ino

串口监视器应该出现类似：

```text
BOOT: B side step 1 | OLED Hello + line
I2C scan: device found at 0x3C
STATUS: OLED init OK at 0x3C. You should see Hello B! and a horizontal line.
```

屏幕应显示大号 `Hello B!`、小字 `OLED 128x64 OK` 和一条两端带点的水平线（效果见第 3 步四画面总览的第 1 格）。看到这些就说明 OLED 供电、I²C 接线、地址和库都正常。

### 第 2 步：B_Cube_Static.ino

不接 A 的数据，只画固定角度 `pitch=+28°、roll=+22°` 的线框盒子。屏幕应出现一个斜着的透明立方体：8 个角点、12 条边都可见。可以先数角上的亮方点（应为 8 个），确认没有缺边、没有一条直线穿出屏幕。此时屏幕不动是正常的。

### 第 3 步：B_Cube_Final.ino

**先单独上电（不接 A）**：屏幕先短暂显示 `WAIT`，约 0.6 秒后变为**空心点 + `DEMO`**，盒子开始平滑地摆动、旋转，右侧 `P/R/Y/Z` 数字跟随变化，`Z` 在 1.00 附近摆动。这是固件内置的合成演示，**不是 A 的数据**，专门用来确认 B 的显示、数学和刷新都正常。

![OLED 四画面模拟预览：Hello、静态盒子、A OK 实时、DEMO 自检](docs/oled_preview.png)

![DEMO 合成摆动循环预览（模拟动画）](docs/oled_demo.gif)

> 以上 PNG/GIF 是用和固件相同的顶点、旋转/投影参数、演示公式与 Adafruit 5×7 点阵字体在电脑上画的**模拟预览**，不是实物拍摄，也不是实测录屏；实物屏是单色发光，亮度/视角会不同。

**再接上 A 的数据**（硬件 UART 或电脑转发二选一）：

- 当 B 收到第一条合法 CSV 行后，下一帧就切换到**实心点 + `A OK`**，右侧 P/R/Y/Z 变为 A 的实时数值；B 的串口监视器会打印：

  ```text
  MODE: A OK (LIVE) | UART1 GPIO18 | roll=+12.34 pitch=-5.67 yaw=+0.12 zoom=1.00
  ```

  （经 USB 转发时这行格式一样，只是数据从 USB CDC 进来。）
- 倾斜 A 的 MPU6050：`roll` 变时盒子绕 X 轴转，`pitch` 变时绕 Y 轴转；转动 A 的板子改变 `yaw`，盒子会绕 Z 轴转；旋转 A 的 EC11 编码器改变 `zoom`，`Z` 数值变化，盒子随之缩小/放大。
- A 重启、拔线或停止输出超过 **1.2 秒**：B 自动回到空心点 `DEMO`（如果 `DEMO_IF_NO_ANGLE` 仍为 true）。A 再开始发有效 CSV 时自动切回 `A OK`。不想自动演示就把 `DEMO_IF_NO_ANGLE` 改为 `false`，断线时会显示空心点 `NO A` 并保持最后的数值。
- 正常联调时状态应是**实心点 + `A OK`**；屏幕显示 `DEMO` 时无论盒子怎么动，都不是 A 的数据。

### 用一行具体数据核对列序（避免 roll / pitch 读反）

假设 A 输出：

```text
123456,10.00,30.10,-25.40,1.21
```

按 A 的表头 `t_ms,roll,pitch,yaw,zoom` 对应：`roll=10.00`、`pitch=30.10`、`yaw=-25.40`、`zoom=1.21`。B 屏幕上应显示：

```text
P +30.1
R +10.0
Y -25.4
Z  1.21
```

也就是预览图第 3 格（预览里展示的是这组示例数据）。如果你发现 `pitch` 被读成了 `roll`，说明某处按 `pitch,roll` 的顺序解析了；本固件已按 A 的列序处理，不要自行交换 `sscanf` 的变量顺序。

## 6. A 的哪些值会变成什么画面

| A 的 CSV 值 | B 的用途 | 说明 |
|---|---|---|
| `roll` | 绕 **X** 轴旋转，屏幕 `R` | 度；右手定则 |
| `pitch` | 绕 **Y** 轴旋转，屏幕 `P` | 度；右手定则 |
| `yaw` | 绕 **Z** 轴旋转，屏幕 `Y` | 度；A 的陀螺 Z 积分，相对值 |
| `zoom` | 透视缩放，屏幕 `Z` | 0.2…5.0；A 的默认值是 1.00 |

**旋转顺序**：`Ry(pitch) · Rx(roll) · Rz(yaw) · v`。对每个立方体顶点 `v=(x,y,z)`，依次：

1. 绕 Z 轴转 `yaw`：`x1 = x·cos(yaw) - y·sin(yaw)`，`y1 = x·sin(yaw) + y·cos(yaw)`，`z1 = z`；
2. 绕 X 轴转 `roll`：`y2 = y1·cos(roll) - z1·sin(roll)`，`z2 = y1·sin(roll) + z1·cos(roll)`，`x2 = x1`；
3. 绕 Y 轴转 `pitch`：`x3 = x2·cos(pitch) + z2·sin(pitch)`，`z3 = -x2·sin(pitch) + z2·cos(pitch)`，`y3 = y2`；
4. 透视投影：`scale = 焦距 / (5.0 - z3)`，`屏幕X = 40 + x3·scale`，`屏幕Y = 33 - y3·scale`。

所有旋转正方向与 A 的公式一致（roll 用 gx，pitch 用 gy，yaw 用 gz，右手正方向）。如果实物装的方向和你想要的视觉相反，可把 `B_Cube_Final.ino` 顶部的 `ROLL_SIGN` / `PITCH_SIGN` / `YAW_SIGN` 单独改成 `-1.0f`，不用动 A。

**zoom 的屏幕映射**：显示焦距 `= min(58 × zoom^0.42, 80)` 像素。`zoom=1.00` 时焦距 58（默认大小）；`zoom` 越大力学盒越大，但焦距上限 80——经计算这个上限能保证任意姿态下 8 个投影点都留在左侧 82×64 的 3D 视窗内，不会压到右侧数字栏。A 的 zoom 到约 2.15 后焦距封顶（例如继续拧到 5.0，屏幕 `Z` 仍显示 A 发来的 `5.00`，但盒子不再继续放大）。这是为了 128×64 的观感做的显示端适配，不改变 A 的数据。

**8 个顶点与 12 条边**：顶点是 `(±1, ±1, ±1)` 的全部 8 种组合；边为 `(0,1)(1,2)(2,3)(3,0)`、`(4,5)(5,6)(6,7)(7,4)`、`(0,4)(1,5)(2,6)(3,7)`。12 条边全部绘制、不做遮挡剔除，所以是透明线框；每个顶点另外画一个 2×2 小方点。

**刷新与平滑**：A 每约 20 ms 给一行数据（50 Hz）；B 目标约每 25 ms 重画一帧（约 40 FPS），并用时间常数约 45 ms 的一阶平滑跟随目标值。显示角用 `wrap180` 取最短方向，所以 roll/yaw 越过 ±180° 时不会反向大绕一圈。OLED 全屏 1024 字节的数据通过 400 kHz I²C 写入需要一定时间，实际帧率以板子上运行为准（未上板实测，不承诺精确的 FPS）。

## 7. 常见问题

| 现象 | 先查什么 |
|---|---|
| 上传后串口报 `no OLED ACK at 0x3C` | 检查 OLED `VCC→3V3`、`GND→GND`、`SDA→33`、`SCL→35` 是否接反/虚接；看 `B_OLED_Hello` 的 I²C 扫描是否找到 `0x3C` 或 `0x3D`。若只找到 `0x3D`，把 `OLED_I2C_ADDR` 改成 `0x3D`。 |
| 屏幕全黑但串口说 init OK | 确认模块是 SSD1306 128×64 且 4 针 I²C；有的 1.3 寸模块是 SH1106，不兼容 Adafruit SSD1306 的寻址，需换库/驱动。确认 `VCC` 是 3.3V 且模块没有接触不良；按一下 `RST` 看是否只是启动画面被覆盖。 |
| 屏幕有画面，但一直显示 `DEMO`，接 A 也不变 `A OK` | 说明 B 没收到合法 CSV。先看 A 的串口监视器有没有 115200 下约 50 Hz 的 `t_ms,roll,pitch,yaw,zoom` 数字行；直接接线时检查 A 的 TX 是否真的从 GPIO43 出来（`USB CDC On Boot` 是否被启用）、是否接到 B 的 GPIO18、是否共地；用桥接时检查 COM 口选反没有、是否有别的程序占用端口。 |
| B 收到日志但解析不出数据 | B 只接受**一条完整数字行**，五列用英文逗号 `,` 分隔。若 A 的串口输出被改成别的格式（例如 `pitch=...` 或分号分隔），要按实际格式改 `handleCsvLine()`；目前按 A 的 `%.2f` 五列 CSV 处理。不要发送带空格或中文标点的表头数据行。 |
| 屏幕短暂 `WAIT` 后变 `DEMO`，想完全关闭演示 | 把 `B_Cube_Final.ino` 顶部 `DEMO_IF_NO_ANGLE` 改成 `false` 并重新上传。A 断线时则显示 `NO A` 并保持最后数值。 |
| 某个轴转的方向反了 | 按第 6 节调整 `PITCH_SIGN` / `ROLL_SIGN` / `YAW_SIGN` 为 `-1.0f`；同时确认 A 的传感器安装/接线和串口数值符合 A 的坐标定义。 |
| 拧编码器到很大时盒子不再变大 | 正常：`zoom` 约超过 2.15 后显示焦距封顶 80，防止盒子冲出 80×64 的 3D 视窗；右侧 `Z` 仍反映 A 发来的真实值。 |
| 用桥接脚本报错打不开串口 | 关闭占用 A/B COM 口的 Arduino 串口监视器等程序；确认 `-FromCom` 是 A、`-ToCom` 是 B；不要拿同一个 COM 口同时当两者。桥接脚本需要在 Windows 上运行。 |

## 8. 已经验证了什么 / 还没验证什么

**已验证（电脑端）**

- 三份草图都用本机 `arduino-cli 1.6.0` + `esp32:esp32 3.3.2-cn` 的 `esp32:esp32:lolin_s2_mini` 目标**编译链接通过**，项目 `.ino` 自身 0 警告：
  - `B_OLED_Hello.ino`：Flash 327,758 字节（25%），全局变量 36,176 字节（11%）
  - `B_Cube_Static.ino`：Flash 326,986 字节（24%），全局变量 36,176 字节（11%）
  - `B_Cube_Final.ino`：Flash 366,090 字节（27%），全局变量 36,448 字节（11%）
- [tools/verify_b_logic.py](tools/verify_b_logic.py) 全部通过：16 个 CSV 接收/忽略用例；8 个唯一顶点、12 条唯一边、每个顶点度数为 3、边长为 2、图连通；`yaw→roll→pitch` 投影在 6 万组随机姿态 × 不同 zoom 下全部留在左侧 82×64 视窗内；焦距随 zoom 单调并在 80 封顶。
- `tools/render_oled_preview.py` 使用和固件相同的顶点、投影常量、演示公式和 Adafruit 5×7 点阵字库生成 PNG/GIF 预览；GIF 96 帧、12 fps、8 秒循环。`tools/bridge_serial.ps1` 已做 PowerShell 语法解析及 CSV 过滤正则测试。

**尚未验证，需要上板**

- 本机目前只枚举到 `COM1`，没有 ESP32 开发板，所以**没有烧录、没有在真实 SSD1306 上显示、没有测实际 OLED 刷新耗时，也没有实际接收 A 的串口/运行桥接脚本**。三份草图属于“已编译、逻辑自检通过”的状态，不是实测完成报告。
- A 的实际 CSV 来自 A 的板子和 MPU6050；B 只按 A 的草图文本来适配，没有拿到 A 的硬件串口实测波形。A 的板型/`USB CDC On Boot` 和实际 TX 引脚需要按第 3 节确认。

### 上板时最值得先确认的三件事

1. B 单独上电跑 `B_Cube_Final`，能先看到 `DEMO` 并顺滑转动——说明屏幕、3D 数学和刷新都没问题。
2. 打开 A 的串口监视器 115200，确认能看到 `t_ms,roll,pitch,yaw,zoom` 的数据行，而不仅是中文日志。
3. 接通 A 后 B 的指示必须从空心点 `DEMO` 变成**实心点 `A OK`**，数值与 A 的 `roll/pitch/yaw/zoom` 对应；若仍是 `DEMO`，先查物理链路/COM 口而不是改旋转公式。
