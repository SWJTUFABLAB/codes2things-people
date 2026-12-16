# ESP32 Servo

- 使用esp32S3或者C3来控制舵机（Servo）

- 下面的程序是库里面的示例。

# 安装Servo库
- Arduino原内置的Servo库不被esp32c3支持，所以需要使用ESP32Servo库
- 如下图，在库管理器直接搜索ESP32Servo，点击安装。
![输入图片说明](imagelib.png)

# 电路连接
程序测试使用9g舵机，棕色为GND，红色为5V（实际上手册上写的4.8V），黄色为PWM信号输入。

![输入图片说明](image.png)

# 运行效果
该程序可以控制舵机摆动。



