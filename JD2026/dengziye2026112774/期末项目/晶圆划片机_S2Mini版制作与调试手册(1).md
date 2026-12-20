# 晶圆划片机 · S2 Mini 主控版制作与调试手册

> 这一版把主控换成 **一块 WEMOS / LOLIN S2 Mini（ESP32-S2）**，不使用 STM32。机械、供电、水路和所有安全底线仍按 [从零开始制作与调试手册](<C:/Users/HJY/Documents/deepseek-harness/default-workspace/晶圆划片机_从零开始制作与调试手册.md>)；这里给出 S2 Mini 的完整引脚表、接线和最小代码。
>
> 先重申：**B3040M 是 12 V 的小功率泵用无刷电机（常见规格 1–20 W、约 3 mm 轴），不是切割主轴。** 现在只做四轴运动 + B3040M 空转 / 驱动板接线演示，**不要装 1.5 mm 切割片切料**。没有 N20 / AT8236，推杆、真空摆臂和自动干燥暂不做。
>
> 参考引脚：官方 WEMOS S2 Mini 页面列出的 27 个可用 GPIO 为 1、2、3、4、5、6、7、8、9、10、11、12、13、14、15、16、17、18、21、33、34、35、36、37、38、39、40；GPIO0 是 BOOT 键，GPIO19/20 是 USB，26–32 及 43/44 不外露，不要当作普通 IO。**以下用 GPIO 编号，不是排针第几脚；请对照 S2 Mini 板面丝印。**

## 1. S2 Mini 引脚分配（单板，核心四轴）

| 功能 | S2 Mini GPIO | 接到 |
|---|---:|---|
| X 步进 STEP / DIR | **1 / 8** | X 轴 DRV8825 的 STEP / DIR |
| Y 步进 STEP / DIR | **2 / 10** | Y 轴 DRV8825 |
| Z 步进 STEP / DIR | **4 / 13** | Z 轴 DRV8825 |
| θ 步进 STEP / DIR | **6 / 14** | θ 轴 DRV8825 |
| 四个 DRV8825 的 EN（并在一起） | **21** | 四块 EN；低电平使能 |
| X 回零限位 | 16 | 开关另一端接 GND，程序 `INPUT_PULLUP` |
| Y 回零限位 | 17 | 同上 |
| Z 上限位 | 18 | 同上 |
| θ 0° 限位 | 33 | 同上 |
| 12 V 水泵继电器 IN | 39 | 经继电器模块输入；驱动板 VCC 用 USB 5 V |
| TFT CS | 34 | TFT 屏的片选 |
| TFT SCK | 36 | SPI 时钟 |
| TFT MOSI（SDI） | 35 | SPI 数据 |
| TFT DC（RS） | 38 | 数据 / 命令选择 |
| TFT RST | 接 3.3 V | 若屏必须单独复位，才改接 GPIO40 |
| TFT LED / BL | 3.3 V 经模块要求限流 | 背光不要直接大电流灌 GPIO |
| 摇杆 X / Y / 按下 | **3 / 5 / 7** | 接模拟输入；摇杆 VCC 接 **3.3 V** |
| 板载 LED | 15 | WEMOS 原版上高电平亮，仅作状态灯 |

- 四轴 + TFT + 摇杆用了 **21 个 GPIO**；再用 GPIO9、11、12 控制 B3040M（见第 3 节），共 **24 个 GPIO**，还余 GPIO37、40。**不要用 GPIO0（BOOT 键）**；GPIO15 是板载 LED；GPIO19/20 被 USB 占用。
- 和 STM32 方案一样：**先只接 4 个回零，不要把 14 个限位都接上**。14 个限位全接 + TFT + 摇杆会超出单块 S2 Mini 的引脚；多出的 10 个限位用另一块 S2 Mini 读，通过 UART 报给主控，或暂时不接。
- S2 Mini 的引脚是 **3.3 V 逻辑，不耐 5 V**。DRV8825 的 STEP / DIR 可以直接用 3.3 V；摇杆、TFT 的逻辑供电都要 3.3 V；步进电机、泵、主电源都必须走自己的 12 V 供电和驱动板，绝不能接 GPIO。

### 1.1 排针到底够不够 + 哪些线要并在一起

**WEMOS / LOLIN S2 Mini 的每一边是两列 × 8 个孔，两边共 32 个焊盘，不是只有 16 个排针孔。** 32 个焊盘中：27 个普通 GPIO，另有 `EN`（芯片复位，**不是** DRV 的使能）、`3V3`、`VBUS`（USB 5 V）、`GND` ×2。下面的方案用了 21 个 GPIO，**够用，但要把两侧内外两列都焊上排针 / 引线**；只焊外圈那一列当然不够。若你的 S2 Mini 真的只有单排 16 脚，拍照核对，它可能不是 WEMOS 这块。

**27 个 GPIO 逐个对账：**

| GPIO | 用途 | GPIO | 用途 |
|---:|---|---:|---|
| 1 | X STEP | 21 | **四块 DRV8825 的 EN 共用** |
| 2 | Y STEP | 33 | θ 0° 限位 |
| 3 | 摇杆 X（ADC） | 34 | TFT CS |
| 4 | Z STEP | 35 | TFT MOSI |
| 5 | 摇杆 Y（ADC） | 36 | TFT SCK |
| 6 | θ STEP | 37 | 备用（TFT MISO 可接） |
| 7 | 摇杆按键 | 38 | TFT DC |
| 8 | X DIR | 39 | 水泵继电器 IN |
| 9 | B3040M 的 PWM（调速） | 40 | 备用 / 可选 FG 输入 |
| 10 | Y DIR | 15 | 板载 LED（不接外部） |
| 11 | B3040M 的 DIR（方向） |  |  |
| 12 | B3040M 的 BRAK（刹车，可选） |  |  |
| 13 | Z DIR |  |  |
| 14 | θ DIR |  |  |
| 16 | X 回零 |  |  |
| 17 | Y 回零 |  |  |
| 18 | Z 上限位 |  |  |

**S2 Mini 上不是 GPIO 的脚：** `EN` 是芯片复位（不要拿它去接 DRV 的 EN）；`3V3` 是板载 3.3 V 输出（只供小电流逻辑）；`GND` 有两个孔；`VBUS` 是 USB 5 V。

**必须并成公共母线的线（用面包板长条电源轨 / 接线端子排分流，别把 8 根线硬塞进一个孔）：**

| 公共线 | 从 S2 Mini 引出 | 要并上去的所有点 |
|---|---|---|
| **GND 公共地** | S2 Mini 的两个 `GND` 都接到 GND 排 | 四块 DRV8825 的两个 GND（共 8 个）；适配器 A2、A3 的负极；4 个回零开关的回线端；继电器模块 GND；TFT / 摇杆 GND；A1 的 B3040M 驱动板 GND；A4 的泵 / XL1509 输入 GND（按你实际接的负载）。**所有电源负极最终都在这个 GND 排上。** |
| **3.3 V 逻辑高电平母线** | S2 Mini 的 `3V3` | 四块 DRV8825 的 `RST`、`SLP`（共 8 个脚）；四块 `MS3`（如果用 1/16）；TFT 的 VCC、摇杆 VCC、TFT 的 LED 限流输入。只供逻辑，**不能用来接电机线圈、水泵或 12 V**。 |
| **四块 DRV8825 的 EN** | S2 Mini 的 **GPIO21** | 四块 DRV8825 的 `EN`，一根线并四路。低电平使能；S2 Mini 自身那个叫 `EN` 的脚是复位，不要搞混。 |
| **VBUS / 5 V（如需要）** | S2 Mini 的 `VBUS`（来自电脑 USB） | 只给 5 V 继电器模块 VCC / 5 V 逻辑用；不要接 12 V，也不要和外部 5 V 电源同时硬并。若继电器是 12 V 线圈，就不要接 VBUS，按继电器铭牌另配。 |

**绝不能并在一起的正极 / 电源：**

- 适配器 **A2 +12 V** → 只接 X、Y 两块 DRV8825 的 VMOT；
- 适配器 **A3 +12 V** → 只接 Z、θ 两块 DRV8825 的 VMOT；
- 适配器 **A1 +12 V** → 只接 B3040M 的霍尔驱动板 DC+；
- 适配器 **A4 +12 V** → 只接 12 V 水泵、可能的 12 V 风扇和 XL1509 输入；
- 四路 12 V 正极**不能互连，也不能并联**；只有它们的负极（GND）在公共地排上相连。把 GND 接公共地之前，先确认四个适配器都是隔离型、输出极性别接反。

> 如果只做最小的“单轴通电测试”，可以先不接 TFT、摇杆、继电器、限位；只接 S2 Mini、X 轴 DRV8825、X 电机和 A2。**这时仍然是 S2 GND—DRV GND—A2 负极—DRV RST/SLP 到 3V3—GPIO1 到 STEP、GPIO8 到 DIR—GPIO21 到 EN。**

## 2. 接线：S2 Mini → DRV8825 → 42 步进

### 2.1 四路对应关系

| 轴 | STEP | DIR | EN | DRV8825 的 VMOT 来自 |
|---|---:|---:|---:|---|
| X | GPIO1 | GPIO8 | GPIO21（四块共用） | 12 V 适配器 A2 |
| Y | GPIO2 | GPIO10 | GPIO21 | A2 |
| Z | GPIO4 | GPIO13 | GPIO21 | 12 V 适配器 A3 |
| θ | GPIO6 | GPIO14 | GPIO21 | A3 |

每块 DRV8825 仍然是：

- `VMOT` 接对应 12 V 适配器的 +12 V，`GND` 接适配器负极并与 S2 Mini GND 共地；
- `RST`、`SLP` 都接 **3.3 V**；
- `EN` 接 GPIO21；
- `STEP`、`DIR` 按上表接 S2 Mini；
- `MS1 / MS2 / MS3` 按模块背面的表接 3.3 V 或 GND。**第一次单轴整步**可全接 GND（悬空也默认全低）；四轴正常后统一设 1/16：**MS1 低、MS2 低、MS3 高（3.3 V）**，并把程序里的细分改成 3200 步/圈；**你照片里的紫色 DRV8825 板上把这三个脚印成 M0 / M1 / M2，分别对应 MS1 / MS2 / MS3；板上没有 MS3 这两个字，M2 就是 MS3。M0 低、M1 低、M2 高 = 1/16；三个都低 = 整步。**
- 输出 `1A / 1B` 接电机第一组线圈，`2A / 2B` 接第二组；有的板标成 `A1 / A2`、`B1 / B2`，同样是“一组线圈接同一对”。
- 用万用表电阻档找线圈：两根之间只有几 Ω 的是一相，另外两根是另一相；不要按线色猜、不要带电拔插。
- `Vref` 先调到约 0.3–0.4 V（常见模块约 0.6–0.8 A）；加散热片。A2、A3 每只带两个驱动，适配器保护就把 Vref 降到 0.2–0.3 V，或一次只动一个轴。

### 2.2 供电总览

```text
24V 方案改为此：4 个 12 V 2 A 适配器分开用
A1（12 V 2 A）→ B3040M 霍尔驱动板 DC+ / DC−（只带 B3040M，不装切割片）
A2（12 V 2 A）→ X、Y 的 DRV8825 VMOT
A3（12 V 2 A）→ Z、θ 的 DRV8825 VMOT
A4（12 V 2 A）→ 12 V 365 水泵（12 V 风扇可并接）
                 └─ XL1509 输入 12 V，空载调到 5.0 V → 微型真空泵 / 5 V 风扇
电脑 USB-C → S2 Mini 的 5 V 供电（同时是下载 / 串口）
所有适配器、S2 Mini、DRV8825、驱动板的 GND 共地
```

- 四只适配器**不能并联**；A2、A3 各带两个步进驱动，不要混接主轴。
- 12 V 不要接 S2 Mini 的 3.3 V；S2 Mini 通过 USB-C 5 V 供电即可。
- 船型开关若额定 ≥2 A，串在 A1 的 +12 V 输出上，作 B3040M 的电源开关；其他适配器要能随手拔掉或接带开关插排。
- 所有接线在断电状态下完成，尤其不要把 12 V 接到板子的 GPIO。

## 3. B3040M 无刷套件的接线（照片同款 014136）

电机铭牌是 **HengDriver B3040M-042，12 V DC**；按公开规格是 1–20 W 小泵电机、轴径约 3 mm。**不要装 1.5 mm 切割片。** 下面仅空转，按你发的“晒邦 SKU:14136”驱动板背面丝印：

- 电机三根粗相线 → 右侧大焊盘 **A、B、C**；
- 12 V 电源正极 → **VCC**，负极 → **GND**（来自 A1；绿色 DC 电源端子通常和 VCC/GND 同一组，用万用表通断确认，接一处即可）；
- 电机五根霍尔细线 → 另一边的 **白色 5 针霍尔插座**，按板边丝印 `5V / HA / HB / HC / GND` 和防呆口对插；你的线束从左往右是灰、绿、黄、白、红，红线通常 5 V、灰线通常 GND，中间三根对应 Hall A/B/C，按原插头方向插到底，不确定就找卖家线序；
- 左侧控制脚 `GND / DIR / BRAK / PWM / FG`：
  - 第一次只接调速电位器（板载旋钮或套件自带的 3 脚电位器，按板子丝印接）；
  - `DIR` 先悬空取默认方向；`BRAK` 悬空不刹车；`FG` 不接；
  - 若要用 S2 Mini 控制，控制 `GND` 必须接 S2 Mini GND；DIR / PWM 只能接 3.3 V 逻辑（或按驱动板说明的 0–5 V 输入），不能接 12 V。

**用 S2 Mini 控制 B3040M 的具体接法（先不装刀片）：**

| 驱动板左侧控制脚 | 接到 S2 Mini |
|---|---|
| GND | S2 Mini 的公共 GND |
| PWM | **GPIO9**（经 LEDC/PWM 输出，占空比从低速开始） |
| DIR | **GPIO11**（3.3 V 逻辑，改变电平换向） |
| BRAK | **GPIO12**（可选，先不接；按你板子的说明确认高低电平是刹车） |
| FG | 先不接；要转速反馈再接 GPIO40，并先确认输出电平不超过 3.3 V（否则要分压） |

```cpp
// ESP32 Arduino：GPIO9 输出 PWM 给 B3040M 驱动板（核心 3.x 的 LEDC 写法）
const int BLD_PWM = 9, BLD_DIR = 11;
void setup() {
  ledcAttach(BLD_PWM, 1000, 8);  // 1 kHz，8 位；先试低占空比
  pinMode(BLD_DIR, OUTPUT);
  digitalWrite(BLD_DIR, HIGH);   // 方向不对改 LOW
  ledcWrite(BLD_PWM, 20);        // 8 位 0–255，20 约 8% 占空比
  // BRAK 先悬空；要遥控刹车时先确认板子对 BRAK 的有效电平
}
void loop() { }
```

  - 旧版 ESP32 Arduino core 2.x 用 `ledcSetup(0,1000,8); ledcAttachPin(9,0); ledcWrite(0,20);`，接线不变。
  - 先断开 PWM 线，确认用自带电位器能低速转；再接 S2 的 PWM，把电位器置于最低/按板子说明。PWM 3.3 V 电平若不能驱动到足够转速，或驱动板输入不是 3.3 V 兼容，就在中间加 NPN 三极管 / 光耦电平转换，别把 5 V 直接灌进 S2 GPIO。
  - 第一次 PWM 给 **最小占空比**，确认方向、电流、适配器不发热后再小幅加；B3040M 仍只是空转演示，不能带切割片。
- **照片里如果细杜邦线插在 A/B/C/VCC/GND 上带电机或电源，请换掉**：这些大焊盘用粗线或压接端子；杜邦线只接控制信号。
- 上电：调速电位器先拧最低，不装任何刀片，接 A1 12 V，电机能平稳转就是接线对；抖、响、发热就断电查相线 / 霍尔顺序；转向不对，断电后交换两根粗相线。
- **B3040M 是三相无刷，不能接 DRV8825；42 步进不能接无刷驱动板。**

## 4. Arduino 环境和烧录

1. 安装 Arduino IDE；Boards Manager 添加 Espressif 的 ESP32 开发板索引，安装 **esp32 by Espressif Systems**。
2. 开发板选 S2 Mini 对应项（常见 `LOLIN S2 Mini` / `WEMOS S2 Mini`；没有就选 `ESP32S2 Dev Module`，Flash 4MB、PSRAM 按实物，没把握就先关）。USB CDC On Boot 设为 Enabled。
3. 用 USB-C 连电脑。S2 Mini 没有 USB 转串口芯片：**按住 BOOT（GPIO0）→ 点按 RESET → 松开 BOOT**，电脑会出现一个 COM 口，再上传；上传完按一下 RESET。若你看不到串口，重复这个手势。
4. 先烧板载 LED 闪灯（WEMOS S2 Mini 是 GPIO15 高电平亮）：

```cpp
void setup() { pinMode(15, OUTPUT); }
void loop() {
  digitalWrite(15, HIGH); delay(300);
  digitalWrite(15, LOW);  delay(700);
}
```

5. 上传成功后在串口监视器里用 `Serial.begin(115200)` 打印 `hello`，能打印再继续。

## 5. 单轴测试（S2 Mini 版）

先只接 X 轴 DRV8825 + 一个 42 步进，A2 只带它。MS1–MS3 全接 GND（整步）测试：

```cpp
// S2 Mini：X 轴整步，转 1 圈停 1.5 秒（先只接 X 轴！）
const int X_STEP = 1;   // GPIO1
const int X_DIR  = 8;   // GPIO8
const int EN_ALL = 21;

void setup() {
  pinMode(X_STEP, OUTPUT);
  pinMode(X_DIR, OUTPUT);
  pinMode(EN_ALL, OUTPUT);
  digitalWrite(EN_ALL, LOW);    // DRV8825 低电平使能
  digitalWrite(X_DIR, HIGH);    // 方向反了改 LOW
}

void loop() {
  for (int i = 0; i < 200; i++) {   // 整步：200 步 = 1 圈；1/16 时改成 3200
    digitalWrite(X_STEP, HIGH);
    delayMicroseconds(800);
    digitalWrite(X_STEP, LOW);
    delayMicroseconds(800);
  }
  delay(1500);
}
```

- 电机只抖不转：查两相线圈、Vref、RST/SLP、细分、EN；不要让电机或驱动板烫手。
- 能用后依次把 Y、Z、θ 的 STEP/DIR 接上表 GPIO，并改程序里的脚号；EN 全部并到 GPIO21。
- **GPIO 编号不是排针顺序**：S2 Mini 的引脚名直接印在板面上，接前核对。

## 6. 速度、距离与四轴运动

设 1/16 细分、20T GT2 主动轮：

- `3200 步 = 电机 1 圈 = 40 mm` → **80 步/mm**
- `脉冲数 = 距离(mm) × 80`
- `脉冲频率(Hz) = 速度(mm/s) × 80`；例如 0.5 mm/s → 40 Hz，10 mm/s → 800 Hz
- θ 若用 20T 带 60T 齿轮（1:3）：90° = `3200 × 270/360 = 2400` 步（以实际齿轮比为准）

可直接放在程序里的通用函数（S2 Mini 适用）：

```cpp
const int STEP_PIN[4] = {1, 2, 4, 6};       // X,Y,Z,θ
const int DIR_PIN[4]  = {8, 10, 13, 14};
const int LIM_PIN[4]  = {16, 17, 18, 33};
const int EN_ALL_PIN  = 21;
const float STEPS_PER_MM = 80.0;            // 1/16 + 20T GT2

void setup() {
  for (int a = 0; a < 4; a++) {
    pinMode(STEP_PIN[a], OUTPUT);
    pinMode(DIR_PIN[a], OUTPUT);
    pinMode(LIM_PIN[a], INPUT_PULLUP);
  }
  pinMode(EN_ALL_PIN, OUTPUT);
  digitalWrite(EN_ALL_PIN, LOW);            // 使能四轴
}

void moveMM(int axis, float mm, float mmPerSec) {
  long n = (long)((mm < 0 ? -mm : mm) * STEPS_PER_MM);
  digitalWrite(DIR_PIN[axis], mm >= 0 ? HIGH : LOW);
  delayMicroseconds(5);
  unsigned long halfUs = (unsigned long)(500000.0 / (mmPerSec * STEPS_PER_MM));
  if (halfUs < 5) halfUs = 5;
  for (long i = 0; i < n; i++) {
    if (digitalRead(LIM_PIN[axis]) == LOW) break;  // 到限位立即停
    digitalWrite(STEP_PIN[axis], HIGH);
    delayMicroseconds(halfUs);
    digitalWrite(STEP_PIN[axis], LOW);
    delayMicroseconds(halfUs);
  }
}
```

- **先低速**。0.5 mm/s 时半个周期约 12.5 ms；10 mm/s 约 625 µs。速度再高就用硬件定时器 / LEDC / RMT 发脉冲，别用 `delayMicroseconds` 硬扛。
- 步进是**开环**：撞硬限位或带打滑会丢位置。每次上电先回零。
- 回零：用 `INPUT_PULLUP`，压到开关读 LOW；朝原点方向每次 1 个脉冲慢走到 LOW，停后退 1–2 mm，记 0。回零顺序：**Z 向上 → θ 0° → X → Y**。切割 / 正常移动时碰到限位立即停止输出。
- 四轴顺序走：`X` 走刀、`Z` 升降切深、`Y` 滑轨分度 / 进舱、`θ` 转 90°。不需要同时插补 X/Y。

## 7. TFT、摇杆和继电器（S2 Mini）

- **TFT（SPI）**：SCK=GPIO36，MOSI=GPIO35，CS=GPIO34，DC=GPIO38；RST 接 3.3 V（要单独复位才用 GPIO40）；VCC/GND 按屏背面 3.3 V 接；LED/BL 经限流。程序里要先按这组脚初始化：

```cpp
#include <SPI.h>
// TFT 库（如 Adafruit_ST7735 / Adafruit_ILI9341）初始化前：
SPI.begin(36, -1, 35, 34);   // SCK, MISO(不用), MOSI, CS
```

  不同屏的驱动芯片和库不同（ST7735 / ILI9341 等），先点亮示例再写界面；TFT 的电源/逻辑 3.3 V，不能接 5 V 逻辑。  
- **摇杆**：X=GPIO3，Y=GPIO5，按键=GPIO7；VCC 接 3.3 V，GND 接地。X/Y 用 `analogRead()`，S2 的 ADC1 在 WiFi 开启时也能用（GPIO1–10 属于 ADC1）。设死区，不要让摇杆噪声自己走。
- **水泵继电器**：模块 VCC 接 USB 5 V，GND 共地，IN 接 GPIO39；输出 COM 接 A4 的 +12 V，NO 接 365 水泵正极，泵负极回 A4 GND。逻辑电平（高/低触发）按你手里的模块来定。
- 屏幕、摇杆不要占用电机的 STEP 定时；如果后面要接全部 14 个限位，让第二块 S2 Mini 当 IO 从机，用 UART 或 I2C 通信，不要挤主控这一块的引脚。

## 8. 最小验收

1. 不装任何刀片、不接水泵：S2 Mini 烧灯 → 单轴 X 转 → 四轴逐一点动 → 四个限位能读 → 回零成功。
2. 接 TFT / 摇杆后用它们显示状态、点动；先不接 TFT 也能用串口命令调试。
3. B3040M 按第 3 节的方式单独接 A1，空转正常即可；**不要装 1.5 mm 切割片**。在借到合适切割主轴前，湿切和切割片的相关步骤全部不执行。
4. 这个 S2 Mini 版不改变任何机械/安全问题：没有护罩/护目镜/金属夹紧件/合格 12 V 适配器时，只做不带片的空跑。
