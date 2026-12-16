# E4 PWM 呼吸灯实验

## 一、实验目标

1. 了解 PWM（脉冲宽度调制）的基本原理。
2. 学习使用 `analogWrite()` 调节 LED 亮度。
3. 实现 LED 逐渐变亮、逐渐变暗的呼吸灯效果。

## 二、实验器材

- ESP32-S2 Mini 开发板
- 红色 LED 1 个
- 限流电阻 1 个（沿用 E2 实验中已成功使用的电阻）
- 面包板、杜邦线、USB 数据线
- Arduino IDE

## 三、实验原理

PWM 通过快速切换 GPIO 输出的高、低电平，并改变高电平在一个周期中所占的比例（占空比），控制 LED 的平均亮度。

本实验通过 `analogWrite(LED_PIN, brightness)` 设置亮度，`brightness` 从 0 逐步增加到 255，再逐步减小到 0，实现循环呼吸效果。

## 四、硬件接线

本实验直接沿用已验证成功的 E2 LED 闪烁实验接线，不需要重新调整面包板孔位。

| 连接对象 | 连接方式 |
| --- | --- |
| GPIO40 | 经限流电阻连接 LED 正极（长脚） |
| LED 负极（短脚） | 连接开发板 GND |

> 注意：LED 必须串联限流电阻，不能直接接在 GPIO40 与 GND 之间。接线前先断开 USB 电源。

## 五、实验代码

```cpp
#define LED_PIN 40

void setup() {
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  // LED 逐渐变亮
  for (int brightness = 0; brightness <= 255; brightness += 5) {
    analogWrite(LED_PIN, brightness);
    delay(30);
  }

  // LED 逐渐变暗
  for (int brightness = 255; brightness >= 0; brightness -= 5) {
    analogWrite(LED_PIN, brightness);
    delay(30);
  }
}
```

## 六、实验步骤

1. 断开 USB 电源，检查 E2 实验的 LED、限流电阻和 GPIO40 接线。
2. 打开 Arduino IDE，选择 LOLIN S2 Mini 开发板和对应串口。
3. 输入上述程序，编译并上传到开发板。
4. 观察红色 LED 的亮度变化。

## 七、实验结果（视频）

程序上传后，红色 LED 持续呈现逐渐变亮、逐渐变暗的呼吸效果，实验成功。

**实验演示视频：**

<video controls width="640" src="./breathing_led.mp4">
  您的浏览器不支持嵌入式视频播放，请点击下方链接查看。
</video>

[点击查看或下载呼吸灯实验视频](./breathing_led.mp4)

> 注：Gitee 的 Markdown 页面不一定支持直接播放 HTML `<video>` 标签；如果页面不显示播放器，可以点击上方视频文件链接查看或下载原视频。

## 八、实验总结

本次实验使用 ESP32-S2 Mini 的 GPIO40 输出 PWM 信号，通过 `analogWrite()` 调整 LED 亮度，成功实现呼吸灯效果。与 E2 的普通闪烁实验相比，本实验进一步理解了 PWM 占空比与 LED 亮度之间的关系，并掌握了通过循环和延时控制亮度变化的方法。
