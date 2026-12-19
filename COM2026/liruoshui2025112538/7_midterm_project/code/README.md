# 程序说明

- `mid_term_clock/mid_term_clock.ino`：显示钟主程序，实现 WiFi 联网、NTP 校时、日期时间显示与白天/夜间图标切换。

## 运行环境

- 开发板：ESP32
- 依赖库：`Adafruit GFX Library`、`Adafruit SSD1306`
- 接线：OLED 的 SDA 接 GPIO8，SCL 接 GPIO9，VCC 接 3V3，GND 接 GND
- 运行前需把文件开头的 `WIFI_SSID`、`WIFI_PASS` 改成实际可用的网络名称与密码

## 主要逻辑

1. 开机初始化 I2C 与 OLED，屏幕点亮后显示启动提示。
2. 连接 WiFi，通过 `configTime` 使用 `ntp.aliyun.com` 校时（东八区）。
3. 主循环每 160 ms 重绘一次界面：第一行显示时、分与秒，第二行显示日期与星期。
4. 按当前小时数判断白天或夜间，绘制旋转光芒的太阳或带闪烁星星的月牙。
5. WiFi 断开时每 20 s 尝试重连，第二次失败后改用公共 DNS 重新配置再连。
