# STM32F103 电赛小车 · 硬件联调记录

> 记录日期：2026-12-18
>
> 主控：STM32F103C8T6 最小系统板
>
> 下载工具：FlyMcu V0.188（USB-TTL，COM6，115200 bps）

这组照片来自 2026 年电赛小车项目的桌面联调阶段，记录了从主控、驱动和带编码器电机接线，到 MPU6050、五路红外、4×4 矩阵键盘接入，以及用 FlyMcu 通过串口下载固件、排错和校验的过程。与照片配套的部分固件代码放在 [`code/`](code/)，此前上传的第一版代码快照保留在 [`index.htm1`](index.htm1)。

## 硬件清单

| 模块 | 照片中的实物 |
|---|---|
| 主控 | STM32F103C8T6 最小系统板（蓝色） |
| 电机 | 两路减速电机，尾部带绿色 AB 相编码器小板和白色 6 芯插头 |
| 电机驱动 | 红色 L298N 双 H 桥模块（桌面联调阶段） |
| 电源 | 蓝色 2S 锂电池包（标称 7.4 V） |
| 姿态传感器 | MPU6050 六轴模块（蓝色） |
| 循迹传感器 | 五路红外循迹模块，OUT1–OUT5 |
| 输入 | 4×4 薄膜矩阵键盘，8 芯排线 |
| 下载 | USB-TTL + FlyMcu V0.188，COM6，115200 bps |

> **驱动板说明**：照片中桌面调试使用的是红色 L298N 模块；`code/` 中的引脚定义按项目文档里的 TB6612 方案保留。换板时要按“引脚分配”重新核对 PWM、方向与 STBY，不要把两种模块的线序混用。

## 一、现场记录

### 1. 桌面初装（19:14）

![图 1：主控、驱动板、编码器电机和电池的桌面总览](images/01-hardware-overview.jpg)

**图 1｜桌面初装**：蓝色 STM32F103C8T6 最小系统板、红色 L298N 驱动板、两只带编码器的减速电机和蓝色 2S 锂电池包已摆到同一张桌面。驱动板电源指示灯亮起，主控两侧排针通过彩色杜邦线引出信号；电机尾部的绿色小板是编码器，白色 6 芯插头用于把编码器信号接到主控。

### 2. 主控接线检查（20:12）

![图 2：手持 STM32 最小系统板检查排针接线](images/02-stm32-wiring-1.jpg)

**图 2｜主控引脚与接线核对（一）**：手持主控板检查接线，两侧黄色排针上插着多根黑壳杜邦线，白色、灰色和黑色线束从板边引向面包板和红色驱动板。板边可见 B12–B15、B3–B9 等引脚编号，便于按引脚表逐根核对。

### 3. 主控接线检查（20:12）

![图 3：从另一角度检查 STM32 引脚和接线](images/03-stm32-wiring-2.jpg)

**图 3｜主控引脚与接线核对（二）**：换个角度继续核对主控板，A0–A7 等丝印和两侧排针清晰可见，右侧是红色驱动板。接线检查的重点是电源、地、PWM/方向以及编码器 A/B 不要插错位；软件中对应的完整定义见 [`hal_stm32f103.c`](code/hal_stm32f103.c)。

### 4. 面包板总装（21:01）

![图 4：主控、两路电机、电池和驱动板的面包板总装](images/04-breadboard-two-motors.jpg)

**图 4｜面包板总装**：主控插在白色面包板上，左右两只减速电机、蓝色电池包和红色驱动板集中在同一套桌面接线中。此时飞线明显增多，适合按自检程序逐项验证电机方向、PWM、编码器以及后续输入设备。

### 5. MPU6050 接入（21:22）

![图 5：手拿 MPU6050 模块，红色电源灯点亮](images/05-mpu6050.jpg)

**图 5｜MPU6050 接入**：手中的蓝色 MPU6050 六轴模块电源指示灯已亮，SCL/SDA 信号线接回白色面包板上的主控。固件在 PB8/PB9 上用软件 I2C 读取角速度，上电后先静止校准零偏，再进行航向积分；静止漂移需要用 TEST 3 进一步确认，转向方向则要等电机测试后再检查。

### 6. 串口下载失败现场（21:34）

![图 6：FlyMcu 串口下载握手失败日志](images/06-flymcu-connect-failed.jpg)

**图 6｜FlyMcu 连接失败**：工具以 COM6、115200 bps 下载 `C:\car\Objects\car-test.hex`。DTR/RTS 的复位时序已经执行，但日志里的“开始连接...”一直只收到 `73 66 73`，没有等到 BootLoader 的 `1F 1F` 握手。遇到这种情况，应检查 BOOT0/BOOT1 启动跳线、USB-TTL 的 TX/RX/GND、串口占用和下载选项，而不是反复点击“开始编程”。

### 7. 正常 ISP 下载成功（21:37）

![图 7：FlyMcu 识别芯片并写入 8 KB 固件成功](images/07-flymcu-flash-success.jpg)

**图 7｜普通 ISP 下载成功**：工具先执行全片擦除，再在 COM6、115200 bps 下握手成功，识别到 `STM32F10xxx_Medium-density`、BootLoader 2.2 和 64 KB Flash；8 KB 固件写入完成后，日志显示程序从 `0x08000000` 开始运行。这是下载链路恢复后的成功记录。

### 8. 五路红外循迹模块上电（22:20）

![图 8：五路红外循迹模块上的 5 颗红色指示灯点亮](images/08-five-channel-ir.jpg)

**图 8｜五路红外循迹模块上电**：蓝色长条模块上的 5 颗红色指示灯点亮，模块通过彩色排线接到主控。模块上有 OUT1–OUT5 五路输出；固件把它们配置成 5 个上拉输入，读入 `hal_ir()` 的 bit0–bit4（检测到黑线时置 1）。装车前要用白纸和黑线逐路确认顺序与极性。

### 9. RAM ISP 烧录与校验（22:39）

![图 9：FlyMcu 使用 RAM ISP 写入成功并校验 MD5](images/09-flymcu-ram-isp-success.jpg)

**图 9｜RAM ISP 烧录成功**：再次烧录时改用 RAM ISP，日志显示初始化 RamIsp 并连接成功，共写入 8 KB，耗时 3032 ms，MD5 校验一致（范围 `0x08000000–0x0800207F`）。结合图 7 的普通 ISP 成功记录，可以确认这套 USB-TTL 和串口在两种下载模式下都已经完成过写入。

### 10. 矩阵键盘与五路红外同时接入（22:54）

![图 10：4×4 矩阵键盘和五路红外模块同时接在面包板主控上](images/10-keypad-and-ir.jpg)

**图 10｜矩阵键盘与五路红外同时接入**：左侧 4×4 薄膜键盘的 8 芯排线经转接接到白色面包板，右侧蓝色五路红外模块也保留接线，主控位于面包板上方。下一步用 [`test_main.c`](code/test_main.c) 的 TEST 4 和 TEST 5 分别打印键值和五路电平，核对按键映射与红外顺序。

## 二、进度判断

从照片和下载日志可以直接确认：

- 主控、驱动板、电机、电池、MPU6050、五路红外和矩阵键盘已经完成桌面接线，驱动板与 MPU6050 的电源指示灯可见。
- USB-TTL 下载链路工作正常：图 7 完成了普通 ISP 下载，图 9 用 RAM ISP 写入并通过 MD5 校验；图 6 保留了握手失败的排查现场。
- 目前记录到的是“硬件接线 + 下载验证”阶段。电机方向、编码器计数、MPU6050 静止漂移、五路红外极性和矩阵键盘键值是否全部正确，还需要对应的串口测试输出；完整导航与自动运行不在本页照片的验证范围内。

## 三、配套的部分代码

本次只附加与硬件自检直接相关的部分代码，导航状态机、路径规划等没有全部放入。文件在 [`code/`](code/)，原有 [`index.htm1`](index.htm1) 保持原样：

```text
JD2026/2026112766/
├─ README.md
├─ index.htm1          # 第一版固件快照（hal + system_stub + test_main）
├─ images/             # 10 张现场照片
└─ code/
   ├─ README.md
   ├─ hal.h
   ├─ hal_stm32f103.c
   ├─ system_stub.c
   └─ test_main.c
```

| 文件 | 作用 |
|---|---|
| [`code/hal.h`](code/hal.h) | 硬件抽象层接口，统一 PWM、编码器、IMU、红外、键盘、OLED、串口等调用 |
| [`code/hal_stm32f103.c`](code/hal_stm32f103.c) | STM32F103 寄存器级 HAL：72 MHz 时钟、TIM3 PWM、TIM2/TIM4 编码器、USART1、软件 I2C、MPU6050、五路红外、矩阵键盘、蜂鸣器和 LED |
| [`code/system_stub.c`](code/system_stub.c) | 给启动文件用的最小系统桩，时钟在 `hal_init()` 中配置 |
| [`code/test_main.c`](code/test_main.c) | 上电自检入口，用 `#define TEST` 选择自检项目 |
| [`code/README.md`](code/README.md) | 这组代码的编译、自检和与旧版快照的差异说明 |

与旧版 `index.htm1` 相比，本次代码有以下更新：

- 键盘第 4 列使用 **PB4**（旧快照里是 PB2），代码和注释已对齐；`index.htm1` 保留旧内容以便追溯。
- MPU6050 零偏校准前增加了约 1.2 s 的上电稳定等待，并过滤超量程的角速度样本。
- 将 HAL、系统桩和自检入口拆成独立源文件，便于阅读和继续开发；OLED 显示与导航相关部分本次没有纳入。

### 引脚分配摘要

| 功能 | 引脚 | 配置 |
|---|---|---|
| 左编码器 A/B | PA0 / PA1 | TIM2 编码器模式 |
| 右编码器 A/B | PB6 / PB7 | TIM4 编码器模式 |
| 左 / 右电机 PWM | PA6 / PA7 | TIM3_CH1 / CH2，1 kHz |
| TB6612 AIN1/AIN2 | PB12 / PB13 | 推挽输出，左电机方向 |
| TB6612 BIN1/BIN2 | PB14 / PB15 | 推挽输出，右电机方向 |
| TB6612 STBY | PB11 | 高电平使能 |
| 五路红外 | PA4 / PA5 / PB0 / PB1 / PB5 | 上拉输入，bit0–bit4 对应从左到右 |
| MPU6050 / OLED I2C | PB8 / PB9 | 当前 HAL 为软件 I2C |
| 调试串口 USART1 | PA9 / PA10 | 115200 bps |
| 键盘行 1–4 | PA2 / PA3 / PA8 / PA11 | 推挽输出，低有效 |
| 键盘列 1–4 | PA12 / PB10 / PA15 / PB4 | 上拉输入 |
| 蜂鸣器 / 板载 LED | PB3 / PC13 | 蜂鸣器高电平驱动，LED 低电平点亮 |
| SWD 调试 | PA13 / PA14 | 保留 |

> 引脚表中的驱动部分按 TB6612 编写；如果继续使用图 1–4 中的 L298N，请按该模块的 ENA/IN1/IN2、ENB/IN3/IN4 接口另外核对线序。

### 代码选读

**电机 PWM 与编码器计数**（摘自 [`hal_stm32f103.c`](code/hal_stm32f103.c)）：

```c
void hal_pwm(int16_t l, int16_t r)
{
    uint16_t ul, ur;
    ul = (uint16_t)(l < 0 ? -l : l);
    ur = (uint16_t)(r < 0 ? -r : r);
    if (ul > 1000u) ul = 1000u;
    if (ur > 1000u) ur = 1000u;

    if (l >= 0) { GPIOB_BSRR = (1u << 12); GPIOB_BRR = (1u << 13); }
    else        { GPIOB_BRR  = (1u << 12); GPIOB_BSRR = (1u << 13); }
    if (r >= 0) { GPIOB_BSRR = (1u << 14); GPIOB_BRR  = (1u << 15); }
    else        { GPIOB_BRR  = (1u << 14); GPIOB_BSRR = (1u << 15); }

    R32(TIM3_BASE + 0x34u) = ul;                /* CCR1 */
    R32(TIM3_BASE + 0x38u) = ur;                /* CCR2 */
}
```

```c
void hal_enc(int32_t *l, int32_t *r)
{
    uint16_t nl, nr;
    nl = (uint16_t)R32(TIM2_BASE + 0x24u);      /* CNT */
    nr = (uint16_t)R32(TIM4_BASE + 0x24u);
    g_enc_l += (int16_t)(nl - g_enc_l_last);
    g_enc_r += (int16_t)(nr - g_enc_r_last);
    g_enc_l_last = nl;
    g_enc_r_last = nr;
    *l = g_enc_l;
    *r = g_enc_r;
}
```

**MPU6050 初始化和航向积分**（节选）：

```c
static void mpu_init(void)
{
    mpu_wr(0x6Bu, 0x00u);       /* PWR_MGMT_1: wake       */
    mpu_wr(0x19u, 0x07u);       /* SMPLRT_DIV: 1 kHz / 8  */
    mpu_wr(0x1Au, 0x03u);       /* CONFIG: 44 Hz DLPF     */
    mpu_wr(0x1Bu, 0x08u);       /* GYRO_CONFIG: +-500 dps */
    mpu_wr(0x1Cu, 0x00u);       /* ACCEL_CONFIG: +-2 g    */
}

/* hal_poll() 中读取 GX/GY/GZ，取 GZ 后做零偏和单位换算 */
if (mpu_rd(0x43u, buf, 6u) == 0u) {
    gz = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);
    g_rate = (float)(gz - g_gz_bias) / 3752.5f;  /* 65.5 LSB/(deg/s) */
    g_yaw += g_rate * dt;
}
```

**4×4 矩阵键盘映射**（节选）：

```c
static const uint8_t kp_row[4] = { 2, 3, 8, 11 };   /* PA2/PA3/PA8/PA11 */
/* 列：PA12 / PB10 / PA15 / PB4，见 col_pin() */

/* raw 1..16 -> semantic: 1..9 digit, 10='0', 11=A, 12=B, 13=C, 14=D */
static const uint8_t kp_map[17] = {
    0, 1, 2, 3, 11, 4, 5, 6, 12, 7, 8, 9, 13, 0, 10, 0, 14
};
```

矩阵键盘的行线逐行拉低，再读取列线；连续两次扫描一致（约 10 ms）才确认一次按键，避免抖动。

### 上电自检模式

修改 [`test_main.c`](code/test_main.c) 顶部的 `#define TEST`，重新编译并下载，然后以 115200 bps 打开串口查看输出：

| TEST | 自检内容 | 期望现象 |
|---|---|---|
| 0 | 串口问候 | 周期性打印 `hello ... ms` |
| 1 | 电机正反转 | 两轮先正转、停止，再反转；可先架空车轮 |
| 2 | 编码器计数 | 手转车轮时左右计数变化；按项目参数，MG310 一圈约 880 计数 |
| 3 | 陀螺仪 | 静止时 `yaw` 变化很小，`rate` 在零附近 |
| 4 | 4×4 矩阵键盘 | 依次按键，串口打印 `key = 1` … `key = 10` |
| 5 | 五路红外 | 白纸上全为 0，黑线对应的通道变为 1 |
| 6 | 电机 + 编码器联动 | 打印两轮计数增量，用来检查方向和符号 |

> 用串口 ISP 下载时，下载完成后要把 BOOT0 拨回 0 再复位运行；如果串口没有输出，先确认 USB-TTL 的 TX/RX 是否交叉连接、COM 端口号和波特率是否正确。

        因为时间仓促只完成了第一阶段


## 附：照片文件对照

| 图 | 仓库中的文件 | 原始文件名 |
|---|---|---|
| 图 1 | [01-hardware-overview.jpg](images/01-hardware-overview.jpg) | IMG_20261218_191456.jpg |
| 图 2 | [02-stm32-wiring-1.jpg](images/02-stm32-wiring-1.jpg) | IMG_20261218_201246.jpg |
| 图 3 | [03-stm32-wiring-2.jpg](images/03-stm32-wiring-2.jpg) | IMG_20261218_201252.jpg |
| 图 4 | [04-breadboard-two-motors.jpg](images/04-breadboard-two-motors.jpg) | IMG_20261218_210107.jpg |
| 图 5 | [05-mpu6050.jpg](images/05-mpu6050.jpg) | IMG_20261218_212210.jpg |
| 图 6 | [06-flymcu-connect-failed.jpg](images/06-flymcu-connect-failed.jpg) | IMG_20261218_213415.jpg |
| 图 7 | [07-flymcu-flash-success.jpg](images/07-flymcu-flash-success.jpg) | IMG_20261218_213716.jpg |
| 图 8 | [08-five-channel-ir.jpg](images/08-five-channel-ir.jpg) | IMG_20261218_222031.jpg |
| 图 9 | [09-flymcu-ram-isp-success.jpg](images/09-flymcu-ram-isp-success.jpg) | IMG_20261218_223954.jpg |
| 图 10 | [10-keypad-and-ir.jpg](images/10-keypad-and-ir.jpg) | IMG_20261218_225447.jpg |
