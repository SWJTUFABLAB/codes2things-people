# E6：WiFi WebServer 点灯实验

## 一、实验目标

使用 LOLIN S2 Mini（ESP32-S2）连接手机 2.4GHz 热点，启动 HTTP WebServer；在同一局域网内通过浏览器访问开发板 IP 地址，并通过网页链接向开发板发送高、低电平控制请求。观察实际运行状态，理解 WiFi 通信、HTTP 请求与 GPIO 数字输出之间的关系。

## 二、实验环境与材料

- 开发板：LOLIN S2 Mini（ESP32-S2，未焊接排针）
- 软件：Arduino IDE 2.3.10；ESP32 Arduino Core 3.3.10-cn（由上传日志显示）
- 连接：USB 数据线、Windows 电脑、手机 2.4GHz 热点 `vivo S50`
- 代码来源：老师的 [12WIFIHttpServerLED.ino](https://gitee.com/zaoyige/tryesp32/blob/master/12WIFIHttpServerLED/12WIFIHttpServerLED.ino)
- 串口设置：115200 baud，USB CDC On Boot 为 Enabled

**说明：** 本次未连接外部 LED、面包板或杜邦线；所附 `.ino` 保留老师示例的主要程序逻辑，公开版本将真实热点名称和密码替换为占位符。上传运行前需要自行填写热点信息。

## 三、实验原理

1. `WiFi.begin(ssid, password)` 连接手机热点；连接成功后 `WiFi.localIP()` 输出开发板局域网 IP。
2. `NetworkServer server(80)` 建立监听 TCP 80 端口的网页服务器，`server.accept()` 接收浏览器连接。
3. 浏览器点击第一行 `here`，发起 `GET /H`，代码调用 `digitalWrite(15, HIGH)`；点击第二行 `here`，发起 `GET /L`，调用 `digitalWrite(15, LOW)`。
4. `Serial.write(c)` 将浏览器发来的 HTTP 请求逐字节打印在串口监视器中。

**代码细节：** 老师示例网页文字写的是 “pin 5”，实际 `pinMode` / `digitalWrite` 操作的是 **GPIO15**。本次未进行外接 GPIO15 LED 电路验证。

## 四、实验步骤

1. 打开手机热点并确保支持 2.4GHz，Windows 电脑连接同一热点。
2. 在 Arduino IDE 选择 `LOLIN S2 Mini`，启用 `USB CDC On Boot`，打开老师的 `12WIFIHttpServerLED.ino`。
3. 将代码中的 `ssid` 和 `password` 替换为自己的热点名称与密码，点击上传。
4. 上传日志显示 `Hash of data verified` 和 `Hard resetting via RTS pin...`，烧录成功。
5. 重新选择运行时串口 `COM4`，将串口监视器设为 `115200`。
6. 串口显示 `WiFi connected.`、`IP address:`，实验中获得 IP `10.229.52.246`（动态地址，仅记录当次结果）。
7. 电脑 Edge 浏览器访问 `http://10.229.52.246`，成功打开两条 LED 控制链接。
8. 点击第一行 `here` 与第二行 `here`，观察到开发板 USB 接口附近蓝色指示灯呈现明显亮、暗变化；串口输出了浏览器 HTTP 请求与客户端连接日志。

## 五、实验结果与真实截图

**图1：Arduino IDE 程序与上传后的界面（热点密码已遮盖）**

![程序界面（已遮盖密码）](images/01_code_upload_redacted.png)

**图2：ESP32-S2 成功连接 WiFi 并获取 IP 地址**

![WiFi连接结果](images/02_wifi_connected.png)

**图3：电脑浏览器成功打开 ESP32 WebServer 控制页面**

![浏览器网页](images/03_web_control.png)

**图4：开发板蓝色指示灯较暗的状态**

![指示灯较暗](images/04_board_led_dim.jpg)

**图5：开发板蓝色指示灯明显发亮的状态**

![指示灯发亮](images/05_board_led_bright.jpg)

**图6：串口监视器记录浏览器 HTTP 请求和客户端断开日志**

![HTTP请求日志](images/06_http_serial_log.png)

### 结果分析

- 已证实：WiFi 成功连接、获取 IP、浏览器访问网页、服务器响应 HTTP 请求。
- 用户操作观察：点击网页两条控制链接时，板上蓝色指示灯出现亮暗变化。
- 验证边界：目前没有测量 GPIO15 输出电平，也没有接外部 LED，因此不能单凭板载指示灯照片断言外部 LED 点灯电路已完成；蓝色指示灯的具体驱动关系尚待硬件电路核实。
- 浏览器可能额外发送 `GET /favicon.ico`，这是请求网页图标，不属于 LED 控制命令。

## 六、遇到的问题与解决

**问题：上传程序后串口监视器没有输出。** ESP32-S2 上传阶段使用 COM3，运行时 USB CDC 重新枚举为 COM4。重新选择 COM4 并保持波特率 115200 后，成功读取 WiFi 连接日志。

**问题：开发板排针尚未焊接。** 本次先验证无线连接、网页服务和控制请求，外接 LED 接线部分暂缓，不以不可靠的临时接触代替可靠接线。

## 七、实验总结

本实验完成了 ESP32-S2 Mini 从连接手机热点、获取局域网地址，到建立 HTTP WebServer、接收浏览器控制请求的基本流程。通过串口日志理解了 `GET /H`、`GET /L` 与 GPIO15 高低电平控制代码之间的对应关系，也观察到了板上蓝色指示灯的状态变化。后续可在完成可靠接线并准备合适限流电阻后补充外接 LED 的实际控制验证。

> **实验进度：WiFi 与 WebServer 功能已验证成功；外接 LED 点灯尚未验证。**
