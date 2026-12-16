# E7：SG90 舵机控制实验

## 一、实验目标

1. 认识 SG90 9g 舵机的三根引线及其作用。
2. 使用 ESP32-S2 Mini 的 GPIO 输出舵机控制信号。
3. 学习使用 Arduino IDE 和 `ESP32Servo` 库控制舵机转动。
4. 使舵机依次转到设定角度，观察自动循环运行效果。

## 二、实验环境与器材

- 开发板：LOLIN S2 Mini（ESP32-S2）
- 舵机：Tower Pro SG90 9g 微型舵机
- 软件：Arduino IDE、ESP32Servo 库
- 其他器材：USB 数据线、公母杜邦线
- 供电方式：开发板通过 USB 连接电脑，舵机由开发板 VBUS 引脚供电（本次空载实验）

## 三、实验原理

SG90 舵机通过周期性控制脉冲确定目标转角。程序使用 `ESP32Servo` 库产生约 50 Hz 的控制信号，并通过 `Servo.write()` 设置目标角度。

本实验设置 0°、90°、180°、90° 四个目标角度，每次等待 1500 毫秒，再执行下一次角度设置，从而实现自动往复转动。

舵机电源线和信号线的作用不同：红线供电，棕线接地，黄线接控制信号。GPIO40 只负责发送控制信号，不直接为舵机提供工作电源。

## 四、硬件接线

| SG90 舵机引线 | ESP32-S2 Mini 引脚 | 作用 |
| --- | --- | --- |
| 黄色 | GPIO40 | 舵机控制信号 |
| 红色 | VBUS | USB 5V 供电 |
| 棕色 | GND | 公共地线 |

本实验使用杜邦线直接连接舵机和开发板，没有使用面包板。

**图1：E7 实际接线照片**

![SG90 舵机与 ESP32-S2 Mini 实际接线](images/servo_wiring.jpg)

> 注意：本次采用 USB VBUS 进行短时间、空载测试。舵机启动电流可能导致供电不稳；若出现开发板重启、舵机持续抖动或接线发热，应立即断电检查。负载较大时应采用满足电流要求的独立 5V 电源，并与开发板共地。

## 五、实验程序

```cpp
#include <ESP32Servo.h>

Servo myServo;

#define SERVO_PIN 40

void setup() {
  Serial.begin(115200);

  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2400);

  Serial.println("Servo test start");
}

void loop() {
  myServo.write(0);
  Serial.println("Angle: 0");
  delay(1500);

  myServo.write(90);
  Serial.println("Angle: 90");
  delay(1500);

  myServo.write(180);
  Serial.println("Angle: 180");
  delay(1500);

  myServo.write(90);
  Serial.println("Angle: 90");
  delay(1500);
}
```

### 关键代码说明

- `#include <ESP32Servo.h>`：引入 ESP32 舵机控制库。
- `myServo.setPeriodHertz(50)`：设置舵机控制信号频率为 50 Hz。
- `myServo.attach(SERVO_PIN, 500, 2400)`：将舵机信号连接到 GPIO40，并设置脉冲宽度范围。
- `myServo.write(角度)`：向舵机发送目标角度指令。
- `delay(1500)`：每次角度切换后等待 1.5 秒。
- `Serial.println()`：输出当前设置的目标角度，便于调试。

## 六、实验步骤

1. 在 Arduino IDE 中安装 `ESP32Servo` 库。
2. 将 SG90 的黄色、红色和棕色引线分别连接 GPIO40、VBUS 和 GND。
3. 编写舵机角度控制程序，选择 LOLIN S2 Mini 开发板。
4. 编译程序，Arduino IDE 显示程序存储空间占用约 24%、全局变量内存占用约 14%，编译成功。
5. 检查接线，连接 USB 并上传程序。
6. 观察舵机运行情况，确认上传后舵机开始自动转动。

## 七、实验结果

程序编译和上传后，SG90 舵机开始自动转动，完成了通过 GPIO40 控制舵机的基本实验目标。

程序设置的目标角度顺序为：

**0° → 90° → 180° → 90° → 循环**

以下为本次实验录制的原始视频：

**视频1：舵机测试记录**

[点击查看舵机实验视频 1](videos/servo_test_1.mp4)

**视频2：舵机转动效果**

[点击查看舵机实验视频 2](videos/servo_test_2.mp4)

> 视频文件与 README 一同上传至仓库。若 Gitee 页面不支持直接在线播放 MP4，可点击链接打开或下载观看。

## 八、实验总结

本次实验使用 ESP32-S2 Mini 和 SG90 微型舵机，完成了舵机控制程序的编译、上传和实际转动测试。通过实验，掌握了舵机三根引线的连接方法，了解了 50 Hz 控制信号及目标角度设置的基本原理，并学会使用 `ESP32Servo` 库控制舵机。

本次实验还加深了对 GPIO 控制信号与外设供电之间区别的理解，为后续通过 WiFi 网页远程控制舵机的实验奠定了基础。
