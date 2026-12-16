# 桌宠 DeskPet · 项目资料

一块 0.96 英寸的 OLED 屏幕，两颗会眨的眼睛，一颗六轴传感器。拿起它、摇一摇、左右倾斜，它都会给出表情回应。

这是「创客实践」课程的中期项目。项目页（含交互设计、调试记录与复盘）在：

**<https://gitee.com/Jinark/jym1006/blob/master/html/pages/midterm.html>**

---

## 1. 硬件

| 模块 | 型号 | 数量 | 说明 |
| --- | --- | --- | --- |
| 主控 | ESP32-C3-DevKitM-1 | 1 | RISC-V，4 MB Flash，板载 USB |
| 显示 | SSD1306 OLED 0.96" | 1 | 128×64，I2C，地址 `0x3C` |
| 姿态 | MPU6050 | 1 | 六轴陀螺仪 + 加速度计，I2C，地址 `0x68` |
| 触摸 | TTP223 | 1 | 电容触摸按键，OUT 高电平有效 |
| 音频 | MAX98357A | 0 | 原方案 I2S 数字功放，本次实机未安装 |
| 发声 | 8 Ω 小喇叭 | 0 | 原方案发声单元，本次实机未安装 |
| 供电 | USB 5 V | — | 板载 LDO 转 3.3 V |
| 结构 | 面包板 / 杜邦线 | 若干 | 原型阶段 |

> GPIO4 在原版固件里是模拟麦克风输入，本项目关闭了该功能（`ENABLE_ANALOG_MIC 0`），避免悬空引脚引入噪声误触发。

## 2. 接线

| 模块 | 模块引脚 | ESP32-C3 | 说明 |
| --- | --- | --- | --- |
| OLED SSD1306 | VCC | 3V3 | |
| | GND | GND | |
| | SDA | GPIO5 | I2C 数据 |
| | SCL | GPIO6 | I2C 时钟 |
| MPU6050 | VCC | 3V3 | |
| | GND | GND | |
| | SDA | GPIO5 | 与 OLED 共用总线 |
| | SCL | GPIO6 | 与 OLED 共用总线 |
| TTP223 | VCC | 3V3 | |
| | GND | GND | |
| | OUT | GPIO7 | 高电平有效，8 ms 去抖 |

音频模块（MAX98357A）未安装，因此没有接线；原方案中 I2S 引脚为 BCLK GPIO0 / LRC GPIO1 / DIN GPIO3，仅作后续扩展参考。

I2C 总线频率 400 kHz。所有模块共地。

## 3. 固件行为

固件基于 Arduino（PlatformIO，`platform_espressif32 @ 2.0.17`），三个环节：

1. **读传感器**：每帧读 MPU6050 的加速度与角速度，计算合矢量；TTP223 读触摸状态。
2. **判断事件**：拿起、放下、摇晃、倾斜、触摸。
3. **更新表情**：RoboEyes 二次封装；音频播放代码（PetVoicePlayer）保留在源码中，但实机没有音频模块，未启用。

| 事件 | 判据 | 参数 |
| --- | --- | --- |
| 拿起 | 合加速度明显小于 1 g（失重） | `< 4.2`，持续 `420 ms` 才确认 |
| 放下 | 合加速度恢复 | `> 9.2` |
| 摇晃 | 角速度或加速度突变，窗口内累计命中 | `6.80 rad/s` / `Δa 5.50`，窗口 `560 ms`，命中 ≥ 10，冷却 `1.4 s` |
| 倾斜 | `atan2` 计算左右倾角，带迟滞 | `14°` 触发 / `8°` 复位 |
| 触摸 | TTP223 上升沿 | `8 ms` 去抖 |

实机没有安装音频模块，当前版本不发声（原固件的默认音量为 `0.15`）。

## 4. 烧录

- **完整镜像**：打包版提供 `deskpet_v31_full.bin`，用 esptool 从 `0x0` 写入（镜像含音频，不在本仓库内；实机无音频模块，音频未启用）。
- **源码编译**：PlatformIO 打开本目录，`pio run -t upload`；首次构建会联网安装 `lib_deps` 里的 Adafruit 依赖。若后续加装 MAX98357A 与喇叭，需自行放入 `data/` 音频素材后再 `pio run -t buildfs`。
- 首次烧录后先看串口日志：I2C 扫描应能发现 `0x3C` 与 `0x68`；再逐个验证触摸与姿态（音频模块未装，无需验证）。

> 打包时未在实体板上做完整实测。如果屏幕不亮，先查 I2C 地址与供电；如果姿态无反应，先查 MPU6050 是否在 `0x68`。

## 5. 素材与许可

- 固件源码：基于开源项目 DeskPet（MIT，Copyright (c) 2025 SukunDev）整理，许可证见 [`LICENSE-原项目.txt`](LICENSE-原项目.txt)；`src/` 与 `lib/Irisoled/` 为原工程文件，本仓库只调整了构建配置（`lib_deps` 走 PlatformIO 注册表）。
- 音效：17 段 WAV 来自原项目，**未取得再分发授权**，因此本仓库不包含音频文件与含音频的整包固件，仅保留源码与文档；实机亦未安装音频模块。
- 表情：基于开源 RoboEyes 思路二次封装。

## 6. 目录

```
projects/deskpet/
├── README.md              本文件
├── LICENSE-原项目.txt     原工程 MIT 许可证
├── platformio.ini         构建配置（依赖走注册表）
├── src/                   main.cpp、RoboEyesManager、PetVoicePlayer、FluxGarage_RoboEyes
└── lib/Irisoled/          OLED 驱动
```

完整的可烧录包（含音频代码）不在本仓库内；实机未安装音频模块，当前版本不发声。若后续扩展音频，请先自行准备可授权的声音素材。
