# E1：HelloWorld——串口输出实验

[返回第六周总体任务](../README.md)

## 一、实验目的

熟悉 Arduino IDE 对 LOLIN S2 Mini（ESP32-S2）开发板的编译、烧录和串口监视器操作，验证程序能够通过 USB 串口持续向电脑输出文字。

## 二、实验器材与环境

- LOLIN S2 Mini（ESP32-S2）开发板 1 块
- 支持数据传输的 USB 数据线 1 根
- Windows 电脑、Arduino IDE 2.3.10
- 开发板设置：`LOLIN S2 Mini`，`USB CDC On Boot: Enabled`
- 串口监视器波特率：`115200`

## 三、程序代码

本实验采用老师提供的 HelloWorld 示例程序，整理掉网页复制产生的格式符号，未改变核心逻辑。原始注释中的 `lolin32 lite` 是老师示例所用板型，本次实际使用的是 LOLIN S2 Mini。

源文件：[E1_HelloWorld.ino](./E1_HelloWorld.ino)

```cpp
/* use lolin32 lite
 * by bloomlj, 2022.9.9
 * 打开串口查看器，你能看到从esp32发给你的文本问候。
 */
void setup() {
  // put your setup code here, to run once:
  // 打开串口，设置波特率115200
  Serial.begin(115200);
}

void loop() {
  // put your main code here, to run repeatedly:
  Serial.println("helloworld!");
  delay(500);
}
```

## 四、实验过程

1. 使用 USB 数据线连接开发板和电脑。
2. 在 Arduino IDE 中选择 `LOLIN S2 Mini`，启用 `USB CDC On Boot`。
3. 复制老师的示例代码，进行编译和上传。
4. 上传日志出现 `Hash of data verified.`，确认程序已写入并校验。
5. 上传后原 COM3 端口不再可用；重新选择设备重新枚举后出现的 COM4。
6. 打开串口监视器，设置波特率为 `115200`，观察运行结果。

## 五、实验结果

**结果：成功。** 在用户提供的 Arduino IDE 实际截图中，串口监视器连续出现 `helloworld!`，符合程序每隔约 500 ms 输出一次文字的预期。截图右侧仍显示先前尝试打开 COM3 失败的历史提示，但当前底部状态为 COM4，且已有真实串口输出，因此不影响本实验的功能验证。

![E1 实际运行截图](./images/arduino-serial-result.png)

**串口输出局部截图：**

![串口监视器输出](./images/serial-output-detail.png)

## 六、问题与解决方法

**问题1：最初电脑无法识别开发板。** 使用 USB 数据线测试手机与电脑的数据连接能力，并通过设备管理器检查 USB 设备。Windows 最终检测到 ESP32-S2，并出现 USB 串行设备 COM3。

**问题2：设备管理器中 ESP32-S2 显示黄色感叹号（代码28）。** 这是 USB 复合设备中某个接口的驱动问题；虽然 Windows 自动查找驱动失败，但可用的串口接口已出现，因此先继续进行程序烧录和串口验证，未将黄色感叹号误判为整个开发板无法使用。

**问题3：上传成功后串口监视器无法连接 COM3。** ESP32-S2 在烧录完成后重新枚举 USB 设备，原端口不再可用；切换到新出现的 COM4 后，成功查看串口输出。

## 七、实验收获

通过本次实验，初步掌握了 Arduino 程序的 `setup()` 和 `loop()` 结构、`Serial.begin()` 初始化串口、`Serial.println()` 输出文本及 `delay()` 控制循环间隔的作用。同时学会区分程序烧录成功与串口监视器连接成功这两个不同环节，并通过 Windows 设备管理器排查 USB 连接和端口变化。

## 八、完成状态

- [x] 程序编译并烧录成功
- [x] 串口监视器显示 `helloworld!`
- [x] 保存真实实验截图
- [x] 整理实验源代码与记录
- [ ] 上传到个人 Gitee 仓库并检查网页展示
