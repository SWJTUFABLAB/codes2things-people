# Week7 ESP32 LED闪烁实验
## 上课内容
第七周嵌入式课程进行第一个代码实操实验：ESP32 LED闪烁实验。本节课学习Arduino中`digitalWrite()`数字输出函数的用法，理解`setup()`初始化函数与`loop()`循环函数的执行逻辑。使用ESP32C3开发板，编写程序控制IO引脚输出高低电平，实现LED周期性亮灭。

## 元器件清单
1. ESP32C3开发板 ×1
2. USB数据线 ×1

## 操作过程
1. 环境确认：打开Arduino IDE，确认ESP32开发板支持包已安装，开发板选择为Lolin S2 Mini，选择正确的COM串口；
2. 新建工程，粘贴示例代码；
3. 代码核对：宏定义`LEDPIN`指定LED对应的引脚，在`setup()`中将该引脚设置为输出模式`OUTPUT`；
4. 编译代码，确认无报错；
5. 通过USB连接开发板，将程序上传到Lolin S2 Mini；
6. 观察板载LED状态。

## 实验结果
程序成功编译并上传至 ESP32C3 开发板，D4 LED 按照设定周期闪烁：点亮 100ms，熄灭 100ms，循环往复。掌握pinMode()配置引脚方向、digitalWrite()输出高低电平、delay()延时函数的基础用法，理解 Arduino 程序setup()只运行一次、loop()无限循环的运行机制。

![实验结果图片](https://raw.giteeusercontent.com/songtiantian1/my-project/raw/master/assets/%E5%BE%AE%E4%BF%A1%E5%9B%BE%E7%89%87_20261021200453_519_2.jpg?metadata=eyJyIjoibWFzdGVyIiwiZnAiOiJhc3NldHMv5b6u5L-h5Zu-54mHXzIwMjYxMDIxMjAwNDUzXzUxOV8yLmpwZyIsInVpZCI6MTc2MTY1NjgsInBpZCI6NTA0Nzg3OTksInN0byI6ImdpdC1zaGFyZGluZy1zdG8tMTB0LTAyMyIsInJwIjoicmVwb3MvYmUvNDEvYmU0MTlmMWUzY2JjMzM2MTczYWZlZWQyM2EzOWIyMTY1MjdhODE1MjhmYzM5YjE1ODYwM2YwNmIyZDFhMDQ3NS5naXQiLCJpc3AiOnRydWUsImV4cGlyZV9hdCI6MTc5MjU4NTIwMH0&signature=3gU88yw46CW_BKMuqJwAH7eBr28sJmvbVrwXgHdEup4)

## 踩坑记录
开发板选错、串口选择错误，导致上传失败；
引脚编号写错，LED 没有反应；
部分 ESP32C3 板载 LED 引脚不是 40，需要对照板卡手册修改引脚号；
USB 驱动异常，电脑识别不到开发板 COM 口。