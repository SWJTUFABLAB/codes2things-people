# 6：嵌入式计算

[返回目录](../README.md) · [上一篇：电子焊接](05-soldering.md) · [下一篇：中期创客项目](07-midterm.md)

## 日期

实验日期：待补充实际上课日期。

## 要点

单片机最小系统、GPIO、中断与通信接口（UART/I2C/SPI）。

- 单片机最小系统：理解供电、时钟、复位及程序下载等基本条件，开发板将常用支持电路集成在一起。
- GPIO：通过数字输入输出连接按键和LED，结合模拟采样与PWM理解感知和控制。
- 中断：理解事件触发处理与循环轮询的区别，中断处理应尽量简短。
- UART：理解串口收发与调试用途。E1使用Arduino Serial接口进行文字输出和调试。
- I2C：理解SDA、SCL两线连接方式和设备地址的作用，可用于传感器或显示模块通信。
- SPI：理解时钟、数据和片选信号的作用。

## 开发板

LOLIN S2 Mini（ESP32-S2），与本人实验截图中的开发板选择一致。

开发环境：Arduino IDE 2.3.10；截图中的端口为COM10，串口监视器速率为9600 baud。端口号可能随电脑和连接情况改变。

## 实验记录

点灯、读取传感器数据，并进行按键输入、呼吸灯、WiFi与舵机控制练习。E1以串口截图展示，E2—E8以本人提供的7段视频按顺序展示。

![课程实验列表](../assets/embedded/course-experiments.png)

### E1：Hello World与串口输出

我在程序中初始化串口，并在循环中每隔500毫秒输出一行文字。截图中的串口监视器设置为9600 baud，可以看到连续输出的 `hello swjtu`，验证了这一程序的运行结果。

根据截图整理的代码如下：

```cpp
void setup() {
  Serial.begin(9600);
}

void loop() {
  Serial.println("hello swjtu");
  delay(500);
}
```

![Arduino IDE中的代码与串口输出结果](../assets/embedded/hello-serial.png)

这个实验帮助我理解了 `setup()` 用于初始化、`loop()` 重复执行的基本结构，以及串口输出在观察程序状态时的作用。

### E2—E8：实验主题整理

以下按课程列表整理实验内容。E2至E8分别对应下方按顺序保存的7段本人实验演示视频。

| 编号 | 课程实验 | 学习内容 |
| --- | --- | --- |
| E2 | 数字输出、闪灯 | 通过数字输出切换电平，并通过时间间隔控制灯的状态变化 |
| E3 | 数字输入、按键 | 读取按键状态，理解输入电平、上拉或下拉配置与按键抖动 |
| E4 | 模拟输出、呼吸灯 | 理解用PWM改变平均输出效果，使灯光亮度逐渐变化 |
| E5 | 模拟输入、光敏电阻感受光 | 读取与光照有关的模拟信号，观察输入值的变化 |
| E6 | WiFi | 学习开发板的无线连接与网络通信基础 |
| E7 | 控制舵机 | 通过控制信号改变舵机位置，关注供电和机械范围 |
| E8 | WiFi舵机 | 将网络通信与舵机控制结合，理解指令接收和执行的关系 |

### 我的实验演示视频

下面为本人E2至E8实验演示，点击对应链接即可跳转B站在线播放。E1的结果见上方串口截图。

- [E2：数字输出、闪灯（B站观看）](https://www.bilibili.com/video/BV1b4CizkEUb/)
- [E3：数字输入、按键（B站观看）](https://www.bilibili.com/video/BV1t4CizkE75/)
- [E4：模拟输出、呼吸灯（B站观看）](https://www.bilibili.com/video/BV1t4CizkEMV/)
- [E5：模拟输入、光敏电阻感受光（B站观看）](https://www.bilibili.com/video/BV1b4CizkEZ5/)
- [E6：WiFi（B站观看）](https://www.bilibili.com/video/BV1x8Ciz6EHb/)
- [E7：控制舵机（B站观看）](https://www.bilibili.com/video/BV1x8Ciz6E9L/)
- [E8：WiFi舵机（B站观看）](https://www.bilibili.com/video/BV1x8Ciz6E9n/)

视频与原文件的对应关系见[材料清单](../assets/embedded/manifest.md)。

### 课堂材料与示例代码

以下根据老师发放的《嵌入式计算机》课件整理，页码按PDF页序计数。教学示例与本人演示视频分别列出，便于对照学习。

#### 分组材料

课件第5页按2人一组列出以下材料，数量为分组配置：

| 材料 | 型号或规格 | 数量 |
| --- | --- | --- |
| 开发板 | ESP32S2 | 2 |
| LED | 通用元件 | 2 |
| 电阻 | 10kΩ | 2 |
| 按键开关 | 通用元件 | 2 |
| 光敏电阻 | 5516 | 2 |
| 杜邦线 | 公母 | 2 |
| 面包板 | 通用元件 | 2 |
| 舵机 | 9g | 1 |

电脑与USB连接用于编程、上传及串口观察。实际开发板选择可对照上方本人截图中的LOLIN S2 Mini。

#### 实验代码与教学视频

| 实验 | 老师提供的示例代码位置 | 教学视频 |
| --- | --- | --- |
| E1：Hello World | [01helloworld](https://gitee.com/zaoyige/tryesp32/tree/master/01helloworld) | [串口入门](https://www.bilibili.com/video/BV1GAw2eLEEu/) |
| E2：数字输出、闪灯 | [02gpio-digitalwrite](https://gitee.com/zaoyige/tryesp32/tree/master/02gpio-digitalwrite) | [数字输出](https://www.bilibili.com/video/BV1XnfiY3EP1) |
| E3：数字输入、按键 | [03gpio-digitalread](https://gitee.com/zaoyige/tryesp32/tree/master/03gpio-digitalread) | [数字输入](https://www.bilibili.com/video/BV1fMfLYfEmP) |
| E4：模拟输出、呼吸灯 | [07analogwritefading](https://gitee.com/zaoyige/tryesp32/tree/master/07analogwritefading) | [模拟输出](https://www.bilibili.com/video/BV1FDfBY8EF4/) |
| E5：模拟输入、光敏电阻 | [07analogread](https://gitee.com/zaoyige/tryesp32/tree/master/07analogread) | [模拟输入](https://www.bilibili.com/video/BV1fbf5YxEMz/) |
| E6：WiFi | [12WIFIHttpServerLED](https://gitee.com/zaoyige/tryesp32/tree/master/12WIFIHttpServerLED) | [WiFi WebServer点灯](https://www.bilibili.com/video/BV1uiKgeDECF/) |
| E7：控制舵机 | [Esp32Servo库方式](https://gitee.com/zaoyige/tryesp32/tree/master/18Esp32Servo)、[直接PWM方式](https://gitee.com/zaoyige/tryesp32/tree/master/18PWMServo) | [舵机控制的两个方法](https://www.bilibili.com/video/BV1djNCeUETQ/) |
| E8：WiFi舵机 | [18WIFIHttpServerServo](https://gitee.com/zaoyige/tryesp32/tree/master/18WIFIHttpServerServo) | 可从[老师的教学合集](https://www.bilibili.com/video/BV1fMfLYfEmP/)选择“融合程序 ESP32 WIFI舵机” |

E1—E3的视频地址及示例代码位置来自课件；E4—E7的视频地址由同一教师的教学页面关联条目补充。代码路径已结合教师仓库核对，完整源文件通过链接查阅。

#### 实验要点补充

- E2：课件第22页标明，LOLIN S2 Mini的内置LED示例使用IO15，可对照 `digitalWrite()` 理解高低电平控制。
- E3：课件第31—33页以按键与电阻构成输入电路，示意测量点为GPIO2。按键讲解中提到3.3kΩ电阻，与分组材料表中的10kΩ不是同一处说明；接线时应以具体电路和实际元件为准。
- E4：通过逐步改变PWM输出实现亮度变化，重点是理解占空比与呼吸效果的关系。
- E5：课件第36页的模拟读取示例明确标注ESP32C3，移植到S2板时，应核对相应的模拟输入引脚。
- E6：课件第42页介绍通过浏览器访问开发板的Web服务器控制LED，示例路径 `/H` 和 `/L` 分别对应开与关。课件示例注释中的引脚5不能直接代替S2板的内置LED引脚说明。
- E7：课件第40页提供舵机库与直接PWM两种方式，可比较库封装与控制信号之间的关系。
- E8：将Web服务器接收指令与舵机控制结合。舵机接线、供电和控制范围需要按实际器件规格确认。

#### 课程资源

- [课程线上学习资源](https://gitee.com/bloomlj/makerschool)
- [嵌入式计算主题](https://gitee.com/bloomlj/makerschool/blob/main/technology/embedded_computer.md)
- [课堂示例代码仓库](https://gitee.com/zaoyige/tryesp32)

课件还包含E9、E10及电机等扩展内容，本篇的实验展示范围保持为本人提供材料对应的E1—E8。

#### 示例版本核对

教师仓库核对版本：e153d0dad86f56297010e10179cb8dac3ae1180e。当前数字输出源文件定义LEDPIN为5，与课件中S2内置LED使用IO15的说明不同；呼吸灯源文件针对C3，定义APIN为12，设置10位输出分辨率，并在0—1023范围改变输出值。因此复用代码前需要按实际开发板修改引脚，不能把教师仓库默认值直接写成自己的接线。

## 遇到的问题与解决

| 情况 | 排查思路 |
| --- | --- |
| 串口无输出或内容异常 | 检查开发板、端口、程序及串口配置；本次E1截图中的速率为9600 |
| 按键或灯的状态与预期不同 | 先检查接线、引脚定义和输入输出模式，再逐步观察程序状态 |
| 光照读数变化不明显 | 检查传感器连接和模拟输入配置，比较不同光照条件下的原始值 |
| 无线连接失败 | 核对网络配置，通过串口输出观察连接状态，避免在仓库中公开真实密码 |
| 舵机动作不稳定 | 检查电源规格、公共地线和控制信号，避免超出机构允许范围 |

## 心得

嵌入式计算把程序与现实中的输入、输出联系起来。串口文字、灯光和舵机动作都可以帮助观察程序行为，但判断问题时还要同时考虑接线、供电和软件配置。

对软件工程专业的我来说，这些内容与智能桌面助手的设想有直接联系：读取环境信息需要输入，灯光和提醒需要输出，联网则可以扩展交互方式。今后实现项目时，我会先分别验证基础功能，再把它们组合起来。

整理材料也让我意识到，演示视频应该配合实验名称、代码和接线图保存。这样不仅能展示结果，也便于复现和排查问题。
