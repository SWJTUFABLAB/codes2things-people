# my-project

#### 个人简介

于丰硕，男，出生于2008年5月，江苏省徐州市，爱好打游戏，对排球感兴趣

#### 1.创客

创客（Maker），简单说就是把脑洞动手做成实物的人

核心特点：不满足于“想”，更爱“做”。比如用纸板+电机做个自动喂猫器，用 Arduino 做个智能浇花系统。

常用工具：3D打印机、开源硬件（Arduino、树莓派）、激光切割、基础电子元件。

精神内核：开源 + 分享，做出来会把图纸、代码公开，别人能复刻也能改进。

常见场景：创客空间、学校创客社团、Maker Faire（创客嘉年华）、社区工坊。

#### 2.Git 项目管理

下载了Git 用Git建立了几个分类进行管理

遇到的问题是对代码不太熟悉，后用AI工具顺利解决

心得：要学会合理运用AI工具进行辅助

#### 3.3D设计

使用Autodesk Fusion 进行建模，建成了一个戒指。

老师上课教学建模并尝试渲染与导出

详情见3D print文件夹

#### 4.3D打印

根据老师发的视频以及自己对戒指放置方向的调整进行打印的模型，还有自己进行建模以及打印的手机盒。

详情见3D print文件以及picture文件

#### 5.电子焊接

学会了电烙铁的使用

焊接的电阻已上交，自己焊接的ESP32开发板焊歪了

心得：焊接真不容易，稍不注意就会焊歪或者导致焊接短路

#### 6.C语言入门

1、 变量与数据类型

C语言是强类型语言，所有变量必须先声明后使用。在底层，变量类型直接决定了编译器分配多少字节的内存空间，以及如何进行数据解释。

整型 (int, short, long)：存储整数。在嵌入式开发中，常使用 unsigned int 来处理无符号的寄存器状态或位掩码。

浮点型 (float, double)：存储带小数的数。注意在部分资源受限的微控制器上，浮点运算可能消耗较多资源。

字符型 (char)：存储单个字符，占用1个字节。在底层通信中，常用来处理原始字节流。

2、 分支与循环结构

程序的执行顺序不仅是从上到下，还需要根据条件或状态进行跳转和重复。

分支结构

if-else：用于条件判断。

switch-case：用于多分支匹配，常用于处理状态机或解析通信协议中的指令码。

3、 函数

函数是将一段完成特定功能的代码封装起来，实现代码复用和模块化设计。在大型项目中，合理的函数划分是维持代码可维护性的关键。

函数声明：告诉编译器有这个函数存在（通常在头文件中声明）。

函数定义：实现具体的逻辑。

参数与返回值：通过参数传入数据，通过 return 返回结果。如果不需要返回值，使用 void。

暂无遇到难以解决的问题，简单问题已用AI工具解决。

#### 7.嵌入式计算

 ESP32 最小系统要素：3.3V 供电（AMS1117/ME6211 稳压，峰值电流可达 500mA，Wi-Fi 发射时电流突增）、EN 引脚上拉（10kΩ 到 3.3V + 0.1μF 电容构成上电复位）、8MHz 晶振、Flash（4/8MB SPI Flash，必须与模组匹配）、USB-UART 下载电路（CP2102/CH340）。

 点灯（GPIO 输出）：pinMode(2, OUTPUT) + digitalWrite() 翻转，LED 以 2Hz 闪烁。进阶：用 ledcSetup() + ledcAttachPin() 配置 LEDC PWM，实现呼吸灯（8 位分辨率，5kHz 频率，占空比正弦变化）。

 #### 8.电机项目

 一、硬件连接（TB6612FNG + 直流减速电机）
TB6612 引脚   连接   说明
VM   外部 5V 电源   电机电源，与 ESP32 3.3V 分开
VCC   ESP32 3.3V   逻辑电源
GND   共地   必须与 ESP32 共地
PWMA   GPIO18   LEDC 通道 0，5kHz
AIN1   GPIO19   方向控制
AIN2   GPIO21   方向控制
STBY   3.3V   拉高使能，悬空则不工作
AO1/AO2   电机两端   —

二、直流电机 PWM 调速程序（Arduino 框架）

#define PWMA 18
#define AIN1 19
#define AIN2 21

void setup() {
  Serial.begin(115200);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(2, OUTPUT);        // STBY 使能
  digitalWrite(2, HIGH);

  ledcSetup(0, 5000, 10);    // 通道0，5kHz，10位分辨率(0~1023)
  ledcAttachPin(PWMA, 0);
}

// speed: -1023 ~ +1023，负值反转
void motorRun(int speed) {
  if (speed > 0) {
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
  } else if (speed < 0) {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
    speed = -speed;
  } else {
    digitalWrite(AIN1, LOW);  // 短接刹车
    digitalWrite(AIN2, LOW);
  }
  if (speed > 1023) speed = 1023;
  ledcWrite(0, speed);
}

void loop() {
  // 斜坡启动，避免堵转电流冲击
  for (int s = 0; s <= 700; s += 10) { motorRun(s); delay(20); }
  delay(2000);
  for (int s = 700; s >= 0; s -= 10) { motorRun(s); delay(20); }
  delay(500);
  motorRun(-500);            // 反转
  delay(2000);
  motorRun(0);               // 停止
  delay(2000);
}
#### 9.中期创客项目

成员：于丰硕，黄睿俊

项目介绍：胆小台灯。
会躲手的“胆小台灯”综合推荐
怎么玩：平时正常亮灯；人把手伸过去，它转头躲开；连续靠近几次，它低头“装死”；人离开后，又慢慢抬
头。
：
部件:ESP32 ＋距离传感器 ＋两个舵机+LED 灯。
结构设计：3D打印灯头、双轴关节、底座和舵机安装座；设计转动限位与走线空间。
基础版本：检测靠近→转头→延时复位。
进阶版本：加入“好奇、害怕、生气“等状态，不同状态对应不同动作。
主要难点：灯头重量、舵机力矩，以及传感器随灯头转动后检测方向发生变化。初版可以把传感器固定在底座上。
适合：想要作品有性格、现场展示能立刻

#### 10.PCB设计

见picture文件夹

