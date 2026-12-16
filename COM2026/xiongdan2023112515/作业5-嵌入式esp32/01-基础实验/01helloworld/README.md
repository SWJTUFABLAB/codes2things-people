# Helloworld
用串口可以看到helloworld
这个程序用来测试开发环境是否准备好。

# 如何使用

1. 使用USB连接电脑
1. 使用设备管理器，查看串口号
1. 打开Arduino IDE
1. 选择开发板：合宙ESP32C3选AirM2M CORE ESP32C3，合宙ESP32s3选ESP32S3 Dev Module
1. 选择串口
1. 合宙ESP32C3需要设置CDC输出Enable，合宙ESP32s3等板载usb转串口芯片的则无需此设置。
1. 复制程序
1. 上传到开发板
1. 打开串口监视器，观察效果。




# 合宙ESP32C3的配置
![输入图片说明](esp32c3-arduino-config.png)

# 常见问题

## 无法上传，没收到串口数据
fatal error occurred: No serial data received.
Failed uploading: uploading error: exit status 2
### 解决办法：

这个的解决办法是 按住boot按键，通电，松开boot按键。

然后就可以正常操作了。

## 串口监视器在哪？
![输入图片说明](serialmonitor.png)



