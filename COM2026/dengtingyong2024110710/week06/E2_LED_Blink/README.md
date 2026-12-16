# E2 数字输出实验：LED 闪烁

## 一、实验目的
学习 ESP32-S2 Mini 的 GPIO 数字输出功能，掌握 `pinMode()`、`digitalWrite()` 和 `delay()` 的基本使用方法，利用程序控制外接 LED 周期性闪烁。

## 二、实验器材
ESP32-S2 Mini 开发板、面包板、红色 LED、限流电阻、杜邦线、USB 数据线、安装 Arduino IDE 的计算机。

## 三、实验原理
通过 `pinMode(40, OUTPUT)` 将 GPIO40 设置为输出模式。程序交替调用 `digitalWrite(40, HIGH)` 和 `digitalWrite(40, LOW)`，分别保持 100 毫秒，使 LED 周期性亮灭。

## 四、实验接线
按照课堂指导，将 LED 长脚（正极）插入面包板 `f10`，短脚（负极）插入 `f9`，使用杜邦线和限流电阻构成由 GPIO40 控制的 LED 电路，另一端连接开发板 GND。实际接线见下图。

![E2 LED 实验接线实拍](wiring.jpg)

## 五、实验程序
程序保留老师示例的核心逻辑，将 `#define LEDPIN 8` 改为 `#define LEDPIN 40`，以适配本次实验使用的引脚。

```cpp
#define LEDPIN 40

void setup() {
  pinMode(LEDPIN, OUTPUT);
}

void loop() {
  digitalWrite(LEDPIN, HIGH);
  delay(100);
  digitalWrite(LEDPIN, LOW);
  delay(100);
}
```

完整代码见 [E2_LED_Blink.ino](E2_LED_Blink.ino)。

## 六、实验步骤
1. 按照老师指导在面包板上插入 LED 和限流电阻，连接 GPIO40 和 GND。
2. 在 Arduino IDE 中选择 ESP32-S2 Mini 对应的开发板，输入实验代码。
3. 将程序中的 LED 控制引脚修改为 GPIO40。
4. 编译并上传程序，观察外接红色 LED 的亮灭情况。
5. 拍摄实验接线照片和运行视频，记录实验结果。

## 七、实验结果
程序成功上传到 ESP32-S2 Mini，外接红色 LED 按照程序设定持续闪烁，亮 0.1 秒、灭 0.1 秒，完成一个亮灭周期约需 0.2 秒。实验达到预期目标。

**实验视频：** [查看 LED 闪烁演示](led_blink.mp4)

## 八、实验总结
本次实验掌握了 GPIO 数字输出的基本方法，理解了 `HIGH` 和 `LOW` 电平对 LED 状态的控制作用。通过将老师示例程序中的引脚编号修改为 GPIO40，完成了 ESP32-S2 Mini 开发板的 LED 闪烁实验，为后续按键输入和 PWM 控制实验打下基础。
