# 郭少卿 // DIY 半导体课程项目

集成电路科学与工程专业 · 西南交通大学集成电路二班 · 学号 2026112834

## 中期项目：红外感应道闸

模仿小区门口的车辆放行杆：红外传感器检测到目标靠近，ESP32 控制 SG90 舵机抬起道杆，停留一段时间后自动落杆，完成一次“感应 — 抬杆 — 延时 — 落杆”的流程。

### 项目照片

![整体接线：ESP32、红外模块、SG90 舵机、面包板与锂电池](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/01-wiring-overview.jpg)

![加入 OLED 屏幕后的全景，选题单：红外感应闸机，展位号 B-23](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/05-wiring-oled.jpg)

![SG90 加长摆臂设计参考](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/03-servo-arm-ref.jpg)

![SG90 舵机安装座参考](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/04-servo-mount-ref.jpg)

![3D 打印摆臂实物](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/07-printed-arm.jpg)

![外购模块采购清单](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/06-bom-shopping.jpg)

![LED 指示板焊接练习](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/02-led-board.jpg)

![洞洞板电阻焊接练习](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/08-resistor-board.jpg)

## 期末项目：半导体封装件 MSL 暴露计时保管箱

面向 MSL（潮湿敏感等级）封装件的保管：腔体抽真空密封保存，OLED 记录开盖后的暴露时长与剩余保管寿命，通过摇杆设置时长并控制运行起止。主要工作：结构件的 3D 建模与打印，以及相关元器件的焊接与接线。

### 3D 打印

在 SolidWorks 中完成腔体、侧板、盖板与安装小板的结构建模，导入 Bambu Studio 切片排版，采用 PLA Basic、0.2mm 层高打印。

![腔体结构建模：SolidWorks 腔体、盖板与安装板装配模型](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/10-solidworks-cad.jpg)

![腔体外壳切片：Bambu Studio，PLA Basic，0.2mm 层高](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/12-slicer-shell.jpg)

![盖板切片：带孔盖板的切片排版与开孔位置](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/13-slicer-cover.jpg)

![安装小板切片：69×36×4mm 安装小板](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/14-slicer-board.jpg)

![保管腔体内部：抽真空密封保存 MSL 封装件的红色打印腔体](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/16-enclosure-cavity.jpg)

![腔体侧板：泵口圆孔、螺丝孔位与模块安装槽](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/15-enclosure-side.jpg)

![腔体盖板：显示屏与摇杆开槽、走线圆孔](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/17-enclosure-lid.jpg)

![重新打印的薄壁控制盒：盒壁减薄后在 Bambu Lab A1 上打印](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/18-control-box-print.jpg)

![项目设计卡：Hackthon 项目设计卡，模块、核心方案、MVP 与五人分工记录](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/20-design-card.jpg)

### 元器件焊接与接线

完成主控板、继电器、抽气泵、OLED、WS2812 状态灯与摇杆等模块的元器件焊接与杜邦线接线，配合主控程序完成联调。

![元器件焊接与接线：泵、继电器、主控板、电池等模块](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/11-bench-pump-relay.jpg)

![OLED 状态显示：焊接完成后屏幕输出当前运行状态](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/09-oled-monitor.jpg)

### 项目遇到的问题及解决措施

1. Arduino 代码烧录不进去：安装 Adafruit NeoPixel 库 1.16.0 版本后解决。
2. WS2812 状态灯颜色异常：接线接错时亮红灯；接触不良时变成紫色（“隐藏款”颜色）；灯忽亮忽暗同样是接触不良，固定好 5V 电源、保证良好接触后恢复正常。
3. 抽真空腔体钻孔：起初考虑用电烙铁烫孔，但腔体材质为聚丙烯（PP），烫孔会释放有毒物质，最终未采用，改为电钻钻小孔。
4. 操作方式选型：最初想用机械限位器控制 OLED 计时时长与运行起止，实现过于繁琐；最后改用摇杆进行操作。
5. 蜂鸣器不响：原蜂鸣器需要信号驱动，更换为无需信号的蜂鸣器后正常发声。
6. 控制盒盒壁过厚：先尝试电烙铁钻孔，难以熔透盒壁且会拉丝；再用小电钻，钻头太小、耗时较高，放弃；改用冲击电钻，结果钻得稀烂；最后重新 3D 打印了一个盒壁较薄、便于打印的控制盒。

演示视频：[control-box-demo.mp4](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/videos/control-box-demo.mp4)

## 团队合影

![课程小组成员合影：西南交通大学犀浦校区，期末项目组同学](https://gitee.com/yuanshangqingshan/that-annoying-class/raw/master/images/19-team-group.jpg)
