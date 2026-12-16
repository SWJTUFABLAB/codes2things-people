# ESP32 超声波雷达云台 (Ultrasonic Radar Scanner)

一个基于 **ESP32-S2** 的自制超声波雷达扫描系统。舵机搭载 HC-SR04 传感器在 0°~180° 范围来回扫描，实时测距并通过串口发送角度和距离，Python 客户端用极坐标图可视化障碍物分布。

![Status](https://img.shields.io/badge/Status-Active-brightgreen)
![Board](https://img.shields.io/badge/Board-LOLIN_S2_Mini-blue)
![Sensor](https://img.shields.io/badge/Sensor-HC--SR04-orange)
![Lang](https://img.shields.io/badge/Language-C%2B%2B%20%7C%20Python-important)

---

## 📂 目录结构

```
esp32-radar/
├── firmware/
│   └── radar.ino              # ESP32 Arduino 固件
├── visualizer/
│   ├── radar.py               # Python 雷达可视化客户端
│   └── requirements.txt        # Python 依赖
├── website/
│   └── index.html             # 项目作品集页面 (MIT Fab Academy 风格)
└── README.md
```

---

## 🧩 硬件清单

| 组件 | 型号 | 数量 |
|------|------|------|
| 主控板 | LOLIN S2 Mini (ESP32-S2) | ×1 |
| 超声波传感器 | HC-SR04 | ×1 |
| 舵机 | MG90S / 9g 小舵机 | ×1 |
| 面包板 + 杜邦线 | — | 若干 |
| 舵机支架 | 3D 打印件 | ×1 |

### 接线表

| ESP32-S2 | 连接到 | 说明 |
|----------|--------|------|
| **3.3V** | HC-SR04 VCC + 舵机 VCC | 统一供电 |
| **GND** | HC-SR04 GND + 舵机 GND | 共地 |
| **GPIO17** | 舵机 PWM 信号线 | 舵机角度控制 |
| **GPIO18** | HC-SR04 TRIG | 超声波触发 |
| **GPIO19** | HC-SR04 ECHO | 回波信号输入 |

> ⚠️ 如果使用其他 ESP32 开发板，需修改 `firmware/radar.ino` 顶部的引脚定义。

---

## 🚀 快速开始

### Step 1 — 烧录 ESP32 固件

1. 打开 **Arduino IDE**
2. 开发板管理器中安装 `esp32` 开发板包（>2.0.14）
3. 安装库：`ESP32Servo`
4. 选择开发板 `LOLIN S2 Mini`，上传速度 `115200`
5. 打开 `firmware/radar.ino` → 编译 → 上传

### Step 2 — 测试串口输出

打开 **串口监视器**（波特率 `115200`），应该看到类似：

```
=== ESP32 Ultrasonic Radar ===
Radar initialized, scanning...
0,85.2
2,83.1
4,78.5
...
```

每行格式：`角度(°),距离(cm)`

### Step 3 — 启动 Python 雷达界面

```bash
# 安装依赖
pip install pyserial matplotlib numpy

# 修改 visualizer/radar.py 中的 SERIAL_PORT 为你的 COM 口
# 例如：SERIAL_PORT = 'COM7'

# 运行
python visualizer/radar.py
```

极坐标雷达窗口会自动弹出，扫描线跟随舵机转动，障碍物以绿色点云实时显示。

---

## 🔧 可调参数

在 `firmware/radar.ino` 头部修改：

| 宏定义 | 默认值 | 含义 |
|--------|--------|------|
| `SCAN_START` | 0 | 扫描起始角度 |
| `SCAN_END` | 180 | 扫描结束角度 |
| `SCAN_STEP` | 2 | 每步角度（1 = 高分辨率） |
| `STEP_DELAY_MS` | 25 | 舵机每步等待时间 |
| `MAX_DISTANCE_CM` | 400 | 最大显示距离 |

在 `visualizer/radar.py` 头部修改：

| 配置项 | 默认值 | 含义 |
|--------|--------|------|
| `SERIAL_PORT` | 'COM7' | ESP32 串口 |
| `MAX_RANGE` | 200.0 | 雷达显示半径 (cm) |
| `POINT_LIFETIME` | 50 | 点云保留帧数 |

---

## 📐 测距原理

HC-SR04 超声波传感器工作流程：

```
         10μs HIGH 触发
  ──────────────────────────┐
                            ▼
       TRIG ──────────────────────────►
                            ▲
     ECHO ◄─────────────────┘
                            │
                  HIGH 电平持续时间 = 超声波往返时间

  距离 = (343 m/s × time) / 2 = time(μs) × 0.0343 / 2 (cm)
```

ESP32 通过 `pulseIn(ECHO, HIGH, timeout)` 捕获 ECHO 引脚高电平持续时间，换算出距离。

---

## 🖥️ Python 可视化

核心技术栈：

- **pyserial** — 串口通信，逐行解析 ESP32 输出
- **matplotlib** — 极坐标投影 (`projection='polar'`)
- **numpy** — 角度转弧度，数据矩阵转换

动画通过 `FuncAnimation` 定时刷新：

```
每 30ms:
  ① 读取串口缓冲区所有新数据
  ② 更新扫描线角度
  ③ 把 (angle, distance) → (rad, r) 转换后重新散点绘图
```

---

## 📸 实物预览

| 串口监视器 | 雷达可视化 |
|------------|------------|
| 实时输出距离数据 | 极坐标障碍物点云 |

> 硬件照片见 `website/index.html` 作品集中的实物展示部分。

---

## 📄 项目展示页面

MIT Fab Academy 风格的作品集页面（深色调 + 等宽字体）：

```
直接在浏览器打开 website/index.html
```

页面包含：项目概览、硬件引脚表、固件核心代码、Python 可视化、串口日志、参考链接。

---

## 🛠️ 常见问题

**Q: 舵机抖动 / 噪音大？**
A: 降低 `STEP_STEP` 到 3~5，或增大 `STEP_DELAY_MS` 到 40ms 以上，给舵机更多移动时间。

**Q: 距离读数跳变 / 不稳定？**
A: ① 确认供电充足（舵机启动电流可达 500mA）；② 在固件中加入多次测距取平均。

**Q: Python 报 "No module named serial"？**
A: `pip install pyserial`（不是 `serial`）。

**Q: 雷达图没有点显示？**
A: ① 确认 ESP32 已烧录固件且串口监视器有输出；② 检查 `SERIAL_PORT` 是否正确；③ 确认波特率均为 115200。

---

## 📚 参考链接

- [Arduino ESP32Servo 库文档](https://docs.arduino.cc/hardware/espressiv/esp32/boards/LOLIN_S2_MINI)
- [HC-SR04 原理与接线](https://electropeak.com/learn/interfacing-hc-sr04-ultrasonic-sensor-with-esp32/)
- [MIT Fab Academy 2025 — Anita Lin](https://fab.cba.mit.edu/classes/863.25/people/AnitaLin/) · 本作品风格参考

---

## 📝 License

For school project use only — feel free to learn from & adapt.

