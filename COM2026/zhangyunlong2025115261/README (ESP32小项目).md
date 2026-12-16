# ESP32-S2 DHT11 WiFi 温湿度网页监测终端

课程嵌入式项目，面包板接线，无焊接、无 3D 外壳。

## 硬件清单

- ESP32-S2 Mini 开发板
- DHT11 温湿度传感器
- 0.96 寸 SSD1306 I2C OLED（128×64）
- 绿色 LED + 200Ω 限流电阻
- 面包板、杜邦线

## 引脚定义

| 设备 | 引脚 | 接到 ESP32-S2 Mini |
|------|------|--------------------|
| OLED SDA | 数据 | GPIO21 |
| OLED SCL | 时钟 | GPIO18 |
| DHT11 DATA | 信号 | GPIO4 |
| LED（串 200Ω 电阻） | 报警 | GPIO6 |
| 供电 | VCC / GND | 3.3V / GND |

> 所有模块统一 3.3V 供电，不要接 5V；所有 GND 共地。

## 开发环境

- Arduino IDE
- 依赖库：
  - DHT sensor library（Adafruit）
  - Adafruit GFX Library
  - Adafruit SSD1306
  - WebServer（ESP32 自带）

## 功能说明

1. ESP32 上电自动连接 2.4G WiFi
2. 内置 Web 服务器，局域网内浏览器访问板子 IP 查看实时温湿度与采集日志
3. OLED 本地实时显示温度、湿度与告警状态
4. 温度 > 30℃ 或湿度 > 70% 时，LED 闪烁告警，屏幕与网页显示 WARNING
5. 串口同步打印传感器采集信息（波特率 115200）

## 使用步骤

1. 修改代码内 WiFi 名称与密码（占位符，勿提交真实密码）
2. 开发板选择 ESP32-S2 Mini，烧录程序
3. 打开串口监视器获取板子局域网 IP
4. 手机/电脑连接同一 WiFi，浏览器输入 IP 打开网页

## 说明

- 日志保存在内存，断电后清空
- DHT11 采样周期约 1 秒，代码按 1 秒刷新
- OLED I2C 地址默认 0x3C，黑屏可改为 0x3D 重试




