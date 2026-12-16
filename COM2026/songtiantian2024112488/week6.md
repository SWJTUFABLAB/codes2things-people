# Week6 嵌入式计算实践
## 上课内容
第六周课程为嵌入式计算理论与预备实训课。课前要求提前安装Arduino IDE开发环境，并完成ESP32开发板支持包的配置。课上老师介绍本次实验套件，讲解套件里各个元器件的功能、用途，介绍Lolin S2 Mini（ESP32S2）主控板，讲解后续将要开展的几类嵌入式实验原理：数字输入输出、模拟信号采集、PWM调光、舵机控制等内容。本节课只发放元器件材料，暂不进行接线、代码烧写等实操实验。

## 元器件清单
1. ESP32S2开发板（Lolin S2 Mini），排针未焊接版本×1：主控控制器
2. 6*6*5mm轻触开关×1：用于数字输入读取实验
3. 5mm红、蓝LED×2：用于数字输出、PWM模拟输出实验
4. 直插10K电阻×10：用于限流、分压电路以及后续焊接练习
5. GL5516光敏电阻×1：用于模拟信号读取实验
6. 9g舵机×1：用于舵机角度控制实验
7. 40孔面包板×1：用于免焊接快速搭建电路
8. 公母头杜邦线（红、黑、蓝、白、黄、绿）×6：用于电路之间电源、信号连接

## 课程讲解要点
1. 开发环境说明：讲解Arduino IDE的作用，以及ESP32支持包的安装方式，提醒大家提前装好环境，避免后续实操课耽误时间；
2. 主控介绍：ESP32S2是本次实验的核心控制器，具备数字IO引脚、ADC模拟采集引脚、PWM输出功能，可以读取外部信号、输出信号控制外设；
3. 器件原理讲解：
    - LED：发光二极管，有正负极，需要搭配限流电阻使用；
    - 轻触开关：按键器件，用来给主控输入高低电平信号；
    - 光敏电阻GL5516：阻值随光照强度变化，配合分压电路，把光信号转为电压信号给主控读取；
    - 9g舵机：依靠PWM信号控制旋转角度；
    - 面包板与杜邦线：用来临时搭建电路，不需要焊接，适合前期调试；
4. 后续实验预告：后面课程会基于这套器材，依次完成LED闪烁、按键检测、光敏采集、舵机控制等嵌入式实验。

![嵌入式套件元器件](https://raw.giteeusercontent.com/songtiantian1/my-project/raw/master/assets/%E5%BE%AE%E4%BF%A1%E5%9B%BE%E7%89%87_20261021200012_518_2.jpg?metadata=eyJyIjoibWFzdGVyIiwiZnAiOiJhc3NldHMv5b6u5L-h5Zu-54mHXzIwMjYxMDIxMjAwMDEyXzUxOF8yLmpwZyIsInVpZCI6MTc2MTY1NjgsInBpZCI6NTA0Nzg3OTksInN0byI6ImdpdC1zaGFyZGluZy1zdG8tMTB0LTAyMyIsInJwIjoicmVwb3MvYmUvNDEvYmU0MTlmMWUzY2JjMzM2MTczYWZlZWQyM2EzOWIyMTY1MjdhODE1MjhmYzM5YjE1ODYwM2YwNmIyZDFhMDQ3NS5naXQiLCJpc3AiOnRydWUsImV4cGlyZV9hdCI6MTc5MjU4NTIwMH0&signature=MUTuIWmeX0CXsh0YWjd1HwZKRW99RHcUagShKcir5S4)

## 实验结果
本节课熟悉了整套嵌入式器材，清楚每个器件对应的实验项目，了解Arduino开发环境的配置要求，为下一次实操实验做好准备。

## 注意事项&踩坑预习
老师提前提醒后续实操容易遇到的问题：
1. ESP32支持包在线下载很慢、容易失败，可以使用镜像源或者离线包安装；
2. LED必须串联限流电阻，否则容易烧坏；
3. 接线时注意区分电源正负极，防止器件烧毁；
4. 编写程序时要注意引脚编号和实物引脚一一对应。