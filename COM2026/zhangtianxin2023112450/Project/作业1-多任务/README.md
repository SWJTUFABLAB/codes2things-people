# 作业1：多任务实验材料（E1~E8）

学号：2023112450
姓名：张田欣
专业：软件工程

主控：LOLIN S2 Mini（ESP32-S2），Arduino IDE 2.3.10，板型选 `LOLIN S2 Mini`，`USB CDC On Boot` 必须设为 Enabled，否则串口没输出。

## 材料清单

| 实验 | 内容 | 代码 | 结果素材 |
| --- | --- | --- | --- |
| E1 | HelloWorld | `01helloworld/01helloworld.ino` | `E1.png` |
| E2 | 数字输出：闪灯 | `E2/E2.ino` | `E2.jpg`、`E2.mp4` |
| E3 | 数字输入：按键 | `E3/E3.ino` | `E3.mp4` |
| E4 | 模拟输出：呼吸灯 | `E4/E4.ino` | `E4.mp4` |
| E5 | 模拟输入：电位器 | `E5/E5.ino` | `E5/E51.png`、`E5/E52.jpg`、`E5/E5.mp4` |
| E6 | 网络：SimpleWiFiServer 网页控制 LED | `E6/SimpleWiFiServer.ino` | `E6/E6IP.png`、`E6/E6页面.png`、`E6/E6点1.png`、`E6/E6点2.png`、`E6/E6提示.png` |
| E7 | 舵机：库版 Sweep 与 LEDC 直驱 PWM 两版 | `E7/Sweep.ino`、`E7/E7.2.ino` | `E7/E7.1.jpg`、`E7/E7.2.jpg`、`E7/E71.mp4`、`E7/E72.mp4` |
| E8 | WiFi 控制舵机：网页三档位置 + 当前角度 | `E8/E8.ino` | `E8/E8.jpg`、`E8/E8.mp4`、`E8/E8ip.png`、`E8/E8网站.png`、`E8/E8log.png` |

代码里的 WiFi 名称和密码已替换成占位符（`你的WiFi名称` / `********`），烧录前改成自己的。

## 踩过的坑

- **板子不是 ESP32-C3。** 课程例程按 C3 写，实际发的是 LOLIN S2 Mini（ESP32-S2FH4）。ADC1 只有 GPIO1~GPIO10，原来接的 GPIO34 之类在 S2 上不能用，E5 的读引脚因此改到 GPIO3。
- **上传后端口会变。** 从 COM3 变成 COM4；COM5、COM6 是同一块板子的其它 USB 接口，认不出来时在 IDE 里用 `Select other board and port` 手动指定 LOLIN S2 Mini。
- **读数 4095 不是传感器坏了。** S2 的 ADC 默认 13 位，程序里改成 12 位、衰减设 11 dB，量程才对齐 0~3.3 V。
- **E3 按键读数异常。** GPIO5 读到的电平和预期反着来，没有按键时读到 1。问题在输入端悬空和按钮两组引脚插错，程序里补了上拉之后正常。
- **E7 做了两版。** 一版用 ESP32Servo 库的 Sweep，一版用 LEDC 直接输出 PWM，两版转速快慢不同，方便对比。

## 说明

E5~E8 的代码、结果和问题记录同时写进了根目录的 `6.html`（第 6 章「嵌入式计算」），这里放原始文件。
