# 作业5-嵌入式esp32 · 嵌入式计算机（ESP32-S2 Mini）

课程：从代码到实物 · 第五讲「嵌入式计算机」
作者：熊聃　软件工程 2023 级　学号 2023112515

---

## 一、作业要求（课件 P37）

> 作业：综合应用
> 使用微动开关、光敏电阻、LED 灯中的至少 2 个，制作一个综合的小装置。

本目录除了作业代码，也把课件里 E1–E8 八个基础实验的示例代码和配套演示视频一并整理进来，
方便对照「二维码 → 代码 → 演示视频」三者的对应关系。

## 二、目录结构

```
作业5-嵌入式esp32/
├── 01-基础实验/            课件二维码对应的八个示例（可直接用 Arduino IDE 打开）
│   ├── 01helloworld/                 E1  Hello world
│   ├── 02gpio-digitalwrite/          E2  数字输出，闪灯
│   ├── 03gpio-digitalread/           E3  数字输入，按键
│   ├── 07analogwritefading/          E4  模拟输出，呼吸灯
│   ├── 07analogread/                 E5  模拟输入，光敏电阻感受光
│   ├── 12WIFIHttpServerLED/          E6  WIFI，网页控制 LED
│   ├── 18Esp32Servo/                 E7  控制舵机（Esp32Servo 库）
│   ├── 18PWMServo/                   E7  控制舵机（直接 PWM）
│   └── 18WIFIHttpServerServo/        E8  WIFI 控制舵机
├── 02-作业-综合应用/
│   └── SmartNightLight/              综合应用作业：光控小夜灯
└── 03-演示视频/             课件配套的三个演示视频（480p，共约 48 MB）
```

## 三、八个小实验与课件二维码的对应表

| 编号 | 实验 | 代码目录 | 课件二维码指向 | 演示视频 |
|---|---|---|---|---|
| E1 | Hello world | `01helloworld` | https://gitee.com/zaoyige/tryesp32/tree/master/01helloworld | `E1-Helloworld.mp4` |
| E2 | 数字输出，闪灯 | `02gpio-digitalwrite` | https://gitee.com/zaoyige/tryesp32/tree/master/02gpio-digitalwrite | `E2-DigitalWrite-Blink.mp4` |
| E3 | 数字输入，按键 | `03gpio-digitalread` | https://gitee.com/zaoyige/tryesp32/tree/master/03gpio-digitalread | `E3-DigitalRead-Button.mp4` |
| E4 | 模拟输出，呼吸灯 | `07analogwritefading` | https://gitee.com/zaoyige/tryesp32/tree/master/07analogwritefading | 课件未给 |
| E5 | 模拟输入，光敏电阻 | `07analogread` | https://gitee.com/zaoyige/tryesp32/tree/master/07analogread | 课件未给 |
| E6 | WIFI，网页控制 LED | `12WIFIHttpServerLED` | 课件 P42 代码示例 | 课件未给 |
| E7 | 控制舵机 | `18Esp32Servo` / `18PWMServo` | https://gitee.com/zaoyige/tryesp32/tree/master/18Esp32Servo | 课件未给 |
| E8 | WIFI 控制舵机 | `18WIFIHttpServerServo` | https://gitee.com/zaoyige/tryesp32/tree/master/18WIFIHttpServerServo | 课件未给 |

E1–E3 的演示视频为课件配套视频，已存在 `03-演示视频/` 里。

## 四、作业：光控小夜灯（SmartNightLight）

用上了光敏电阻、微动开关、LED 三件套，把「模拟读 + 数字读 + 模拟写」串成一个小装置。

**功能**：短按微动开关循环切换三种模式。

- **自动**：环境越暗灯越亮，最暗处满亮度，光线充足时完全熄灭，亮度变化带平滑过渡，不会跳变；
- **常亮**：固定满亮度，当普通台灯用；
- **关闭**：彻底熄灭。

串口 115200 每 200 ms 输出一次 `light=采样值 mode=模式 pwm=输出亮度`，方便观察光敏曲线和调光过程。

**接线**：

| 器件 | 接法 |
|---|---|
| LED | GPIO15 → LED → 220Ω → GND（板载 LED 直接可用） |
| 光敏电阻 5516 | 3V3 — 光敏电阻 —┬— 10kΩ — GND，中点接 GPIO1（A0） |
| 微动开关 | GPIO33 — 开关 — GND（内部上拉，按下为低电平） |

光敏分压出来的电压，环境越亮采样值越大：暗到 TH_DARK(600) 以下判定为「很暗」开始点灯，
亮到 TH_BRIGHT(2200) 以上判定为「够亮」熄灭，中间线性映射成 PWM 亮度。

**代码**：`02-作业-综合应用/SmartNightLight/SmartNightLight.ino`，引脚宏集中在文件开头，换板子只改三个宏即可。

## 五、编译与烧录

1. Arduino IDE 2.x，开发板管理器安装 **esp32 by Espressif**（3.x）；
2. 开发板选 **LOLIN S2 MINI**（工具包里那块 ESP32-C3 选对应的 C3 板型）；
3. 进入 DFU：按住 **0** 键 → 按一下 **RST** → 松开 **0** 键，等 USB 重新枚举后有提示音，再点上传；
4. 打开串口监视器，波特率与代码中一致（基础实验多为 9600 / 115200，综合应用为 115200）。

## 六、来源说明

- `01-基础实验` 的示例代码取自课程仓库 [zaoyige/tryesp32](https://gitee.com/zaoyige/tryesp32)（作者 bloomlj），
  保留了原有注释与说明图片，仅作课程学习使用；
- `03-演示视频` 为课件配套的演示视频，已转存方便离线观看；
- `02-作业-综合应用` 为本次作业自行编写。
