# ESP32 超声波雷达云台 · 熊凌傲的创客日志

一台用 **ESP32-S2（LOLIN S2 Mini）+ HC-SR04 + 舵机**做成的桌面超声波雷达：舵机带着传感器在 0–180° 往返扫描，固件通过串口发送角度与距离，Python 上位机把回波画成实时极坐标点云。

作品完成于 **2026.12.12**，是西南交通大学 **DIY半导体** 课程的中期创客项目。团队成员：**熊凌傲、曹志凯**，组名：**双帝称霸组**。

## 项目展示页

仓库提供同一份单页日志的两个入口：

| 入口 | 用途 |
| --- | --- |
| [`index.html`](index.html) | 在仓库首页或本地直接打开，快速预览 |
| [`html/index.html`](html/index.html) | 课程要求的 `/html/index.html` 入口文件，内容相同，图片路径适配为 `../images/` |

也可以直接访问 [Gitee 仓库](https://gitee.com/xiong-lingao/diy)。

页面是一份暖纸色 × 墨绿 × 信号橙的「创客工作笔记」，包含课程要求的十个板块：

1. 个人简介与课程任务书
2. 什么是创客
3. Git 工作流与仓库链接
4. 3D 设计与 3D 打印——外壳与云台不匹配的真实经历
5. 电子焊接——当前原型的连接方式与焊接检查清单
6. 嵌入式计算——硬件链路、引脚、公式、固件与上位机源码节选、实拍结果
7. 中期创客项目——双帝称霸组的团队分工、过程时间线与六张联调照片
8. PCB 设计——从面包板到载板的学习笔记
9. 设计思维——用真实制作经历串起五个步骤
10. 期末创新项目——按要求暂时留白，等真实项目发生后再补充

页面完全自包含：样式和交互脚本直接写在 HTML 中，不需要构建工具、外部字体或第三方 JavaScript 库。包含响应式布局、可暂停的交互式雷达示意（明确标注为模拟数据）、固件/上位机源码标签页、复制按钮、点击放大照片（支持键盘方向键）与减少动态效果偏好适配。

> 雷达卡片是帮助理解原理的**交互示意**，不是实时串口遥测。实拍的串口监视器与 Python 极坐标界面见页面第 06 节。

## 目录结构

```text
esp32-radar/
├── index.html                    # 项目首页 / 创客日志
├── html/
│   └── index.html                # 课程要求的入口文件（同版页面）
├── images/
│   ├── assignment.png            # 课程任务书
│   ├── avatar.jpg                # 公开 Gitee 头像
│   ├── hardware-01.jpg           # 装配近景（红色支架 + HC-SR04）
│   ├── hardware-02.jpg           # 另一角度的接线与装配
│   ├── radar.jpg                 # Python 极坐标雷达界面实拍
│   ├── serial.jpg                # 串口监视器距离读数实拍
│   └── team-01.jpg ~ team-06.jpg # 中期项目制作与联调过程
├── firmware/
│   └── radar.ino                 # ESP32 Arduino 固件
├── visualizer/
│   ├── radar.py                  # Python 雷达可视化客户端
│   └── requirements.txt          # Python 依赖
└── README.md
```

## 硬件清单

| 组件 | 型号 / 说明 | 数量 |
| --- | --- | --- |
| 主控板 | LOLIN S2 Mini（ESP32-S2） | ×1 |
| 超声波传感器 | HC-SR04 | ×1 |
| 舵机 | MG90S / 9g 类小舵机 | ×1 |
| 结构件 | 红色 3D 打印外壳 / 云台支架 | ×1 |
| 面包板 + 杜邦线 | 原型连接与调试 | 若干 |

### 固件引脚定义

| 固件宏 | LOLIN S2 Mini | 功能 |
| --- | --- | --- |
| `SERVO_PIN` | GPIO17 | 舵机 PWM 信号（50 Hz） |
| `TRIG_PIN` | GPIO18 | HC-SR04 触发输入 |
| `ECHO_PIN` | GPIO19 | HC-SR04 回波输入 |

> 接线时请以实物和模块规格为准：所有模块必须共地，先确认开发板与传感器的供电电压、逻辑电平和峰值电流，不要把舵机电源直接接到 GPIO 上。修改开发板时，请同步修改 `firmware/radar.ino` 顶部的三个引脚宏。

## 运行项目

### 1. 烧录 ESP32 固件

1. 打开 Arduino IDE，安装 ESP32 开发板支持包（`esp32`，>2.0.14）。
2. 在库管理器安装 **ESP32Servo**。
3. 选择开发板 **LOLIN S2 Mini**，串口波特率 `115200`。
4. 打开 `firmware/radar.ino`，编译并上传。
5. 打开串口监视器（`115200` baud）。除启动信息外，每行输出 `角度,距离`：

```text
=== ESP32 Ultrasonic Radar ===
Radar initialized, scanning...
0,35.2
2,34.8
4,33.1
...
```

### 2. 启动 Python 上位机

```powershell
python -m pip install -r visualizer/requirements.txt
```

将 `visualizer/radar.py` 中的 `SERIAL_PORT` 改为实际串口（当前为 `COM7`），然后运行：

```powershell
python visualizer/radar.py
```

程序使用 `pyserial` 逐行读取串口，用 `matplotlib` 的极坐标图实时更新绿色回波点与扫描线。按 `Ctrl+C` 或关闭窗口退出。

## 固件参数

| 宏 | 默认值 | 含义 |
| --- | --- | --- |
| `SCAN_START` | `0` | 扫描起始角度 |
| `SCAN_END` | `180` | 扫描结束角度 |
| `SCAN_STEP` | `2` | 每步角度（°） |
| `STEP_DELAY_MS` | `25` | 每步等待舵机到位的延时（ms） |
| `SONIC_TIMEOUT_US` | `30000` | ECHO 回波超时（μs） |
| `MAX_DISTANCE_CM` | `400.0` | 最大有效测距（cm） |

上位机 `visualizer/radar.py` 中常用的配置：

| 配置项 | 默认值 | 含义 |
| --- | --- | --- |
| `SERIAL_PORT` | `'COM7'` | 开发板串口，需要按实际 COM 口修改 |
| `MAX_RANGE` | `200.0` | 雷达显示半径（cm） |
| `POINT_LIFETIME` | `50` | 点云保留帧数相关参数 |

## 测距原理

HC-SR04 的 `TRIG` 收到至少 10 μs 高电平后发出超声波，`ECHO` 的高电平持续时间就是声波往返时间。声速按 343 m/s 计算：

```text
距离 d (cm) = 回波时间 t (μs) × 0.0343 ÷ 2
```

固件用 `pulseIn(ECHO_PIN, HIGH, SONIC_TIMEOUT_US)` 测出 `t`；超时无回波时返回 `-1.0`。有效数据通过 `Serial` 按 `角度,距离` 发送，Python 把角度转成弧度作为极角、距离作为极径，点云和扫描线便落在同一张半圆图上。

## 制作记录与遇到的问题

- **测距与显示链路**：串口监视器输出了变化的距离读数，上位机出现由绿色点组成的半圆极坐标雷达图；实物照片中可以看到舵机、HC-SR04 与面包板上的小显示屏。
- **外壳与云台不匹配**：装配时发现现有外壳和云台对不上。在模型平台上找了很久、反复比对后，找到了合适的那一个，红色支架才把传感器和舵机固定在一起。
- **认识到的工程习惯**：尺寸配合不能只看渲染图，还要核对安装孔、轴位和转动净空；面包板适合快速验证，但走线多且不适合长期移动，后续可考虑制作 PCB 载板（目前仅为学习笔记，尚未打样）。
- **课程日志**：页面中的焊接与 PCB 部分只记录当前掌握的知识和下一步计划，没有虚构实操成果；「期末创新项目」一节按要求暂时留白。

## 团队与联系方式

- 成员：熊凌傲（硬件搭建与装配）、曹志凯（程序与雷达上位机）
- 组名：双帝称霸组
- 学校班级：西南交通大学 · 集成电路2班 · 大一
- 邮箱：[ainilaoji0310@163.com](mailto:ainilaoji0310@163.com)
- Gitee：[xiong-lingao/diy](https://gitee.com/xiong-lingao/diy) · [仓库列表](https://gitee.com/xiong-lingao/projects)

## 参考与致谢

- [Anita Lin · MIT Fab Academy 2025](https://fab.cba.mit.edu/classes/863.25/people/AnitaLin/)：把过程当作作品来记录的编排灵感。
- [曹志凯 · 课程日志 School-Program](https://gitee.com/kai080914/school-program)：中期项目的团队记录与资料参考。

---

仅用于课程学习与交流；欢迎参考、学习和改进。
