# 《从代码到实物》课程学习档案与创客作品集

> 本仓库以多模块独立专题网页的形式，系统记录《从代码到实物》课程全学期的学习历程、实验图文过程、嵌入式源码工程、创客项目作品展示以及排坑感悟。

---

## 📌 作业基本信息（初始必填项核对）

### 1. 个人与开源仓库信息
- **学生姓名**：冯昊
- **所属专业**：软件工程
- **课程名称**：从代码到实物（创客实践）
- **Gitee 开源仓库地址（HTTPS，公开可见）**：`https://gitee.com/swjtu2502/from-code-to-reality`

### 2. 课程初衷与本学期目标
- **为什么选这门课**：
  > 平时在学校写了很多运行在屏幕里的纯软件代码，总觉得缺少了摸得着、看得见的真实反馈。选择《从代码到实物》这门课，是希望跳出纯虚拟的数字世界，接触开源硬件、传感器、3D建模与激光切割等创客工具，亲身体验将几行代码真正转化为能动、能交互的实体硬件的过程，培养全栈造物的工程能力。

- **这学期想造什么**：
  > 暂时还没有什么具体的想法，希望在学习的过程中可以去找出我的具体目标。  
  > **【学期中段成果】**：目前已在期中创客项目中完成一台基于合宙 **ESP32-S3 + 2.8 寸 ILI9341 彩屏** 的掌上俄罗斯方块游戏机，并完成了四状态机、三档难度、断电最高分记忆与长按暂停回滚的深度二次开发！

### 3. 一句话踩坑记录
> 创建仓库时准备直接初始化，写 README，后来发现直接在本地创建再推送更方便，不仅流程更清晰，也避免了因云端预先生成提交导致的本地推送冲突问题。

---

## 🧩 课程六大实践模块（独立视觉专题 · 自由点击切换）

本地双击打开根目录 [`index.html`](index.html) 即可进入总览门户，并通过顶部全局导航栏在以下 6 个独立设计的模块页面间自由切换：

| 编号 | 模块名称 | 专题页面 | 设计主题 | 当前状态与核心亮点 |
| :--- | :--- | :--- | :--- | :--- |
| **MOD 01** | **3D 建模与 3D 打印** | [`modules/3d-printing.html`](modules/3d-printing.html) | 工业 CAD 工作室风 | Fusion 360 奶娃三阶段建模迭代（`.f3d`/`.stl`）+ FDM 奶龙成功成品与戒指断环失败复盘 |
| **MOD 02** | **电子焊接实训** | [`modules/soldering.html`](modules/soldering.html) | 白底 · 暖铜琥珀块 | 恒温烙铁工位拆解、绿色洞洞板电阻排焊照片、2 段本地视频位与五步焊接法总结 |
| **MOD 03** | **EDA PCB 板设计** | [`modules/eda-pcb.html`](modules/eda-pcb.html) | 白底 · PCB 蓝油块 | 嘉立创 EDA 设计 CR1220 双路 0603 红光 LED 微光板：原理图 → DRC 冲突修复 → 1mm 走线 → 3D 渲染 |
| **MOD 04** | **激光雕刻与 2D 切割** | [`modules/laser.html`](modules/laser.html) | 白底 · 激光绯红块 | 3 件实拍成品：西南交大定制流苏书签、西南交大原木挂件与原木板二次元灰度插画 |
| **MOD 05** | **Arduino 嵌入式开发** | [`modules/arduino.html`](modules/arduino.html) | 白底 · S2 紫青块 | 适配 Wemos Lolin S2 Mini 的 **E1–E8 全部 8 个任务**完整 `.ino` 代码 + 交互式引脚高亮图 |
| **MOD 06** | **期中创客：俄罗斯方块** | [`modules/midterm-tetris.html`](modules/midterm-tetris.html) | 白底 · 街机霓虹块 | 合宙 ESP32-S3 + ILI9341 排坑全记录、4 张接线图 + 4 张实机画面 + 2 段上手视频、四状态机模拟器与 756 行重构源码 |

---

## ⚡ Arduino 8 大嵌入式任务代码清单（适配 Wemos Lolin S2 Mini）

| 任务 | 主题 | 核心知识点 | 源码工程路径 |
| :--- | :--- | :--- | :--- |
| **E1** | Hello World | USB CDC 串口双向通信与回显 | `课程/arduino嵌入式开发/8个学习任务/E1 helloworld/E1_HelloWorld/E1_HelloWorld.ino` |
| **E2** | 数字输出：闪灯 | `digitalWrite` 控制板载蓝灯 `GPIO 15` | `课程/arduino嵌入式开发/8个学习任务/E2 数字输出 闪灯/E2_DigitalWrite_Blink/E2_DigitalWrite_Blink.ino` |
| **E3** | 数字输入：按键 | 下拉电阻电路、`digitalRead(GPIO 2)` 与 30ms 消抖 | `课程/arduino嵌入式开发/8个学习任务/E3 数字输入 按键/E3_DigitalRead_Button/E3_DigitalRead_Button.ino` |
| **E4** | 模拟输出：呼吸灯 | `analogWrite` PWM 占空比渐变与串口绘图仪波形 | `课程/arduino嵌入式开发/8个学习任务/E4 模拟输出：呼吸灯/E4_AnalogWrite_BreathingLED/E4_AnalogWrite_BreathingLED.ino` |
| **E5** | 模拟输入：光敏电阻 | 12 位 ADC1 (`GPIO 4`) 分压采样 + 自动夜灯联动 | `课程/arduino嵌入式开发/8个学习任务/E5模拟输入： 光敏电阻感受光/E5_AnalogRead_Photoresistor/E5_AnalogRead_Photoresistor.ino` |
| **E6** | WiFi 无线控灯 | 内置 `WiFi.h` + `WebServer.h` 实现 `/H` `/L` 与网页控制 | `课程/arduino嵌入式开发/8个学习任务/E6 WIFI/E6_WiFi_WebLED/E6_WiFi_WebLED.ino` |
| **E7** | 控制 9g 舵机 | `ESP32Servo` 库方案 + 零依赖 50Hz 原生 LEDC PWM 方案 | `课程/arduino嵌入式开发/8个学习任务/E7 控制舵机/` |
| **E8** | WiFi 远程控舵机 | 局域网 HTML5 滑块 + 预设角度 + 非阻塞自动扫描 | `课程/arduino嵌入式开发/8个学习任务/E8 WIFI舵机/E8_WiFi_WebServo/E8_WiFi_WebServo.ino` |

---

## 📂 仓库目录结构

```text
from_code_to_reality/
├── index.html                           # 课程总览门户（含作业 1~4 项核对、真实 Git Log 与 6 大模块入口）
├── README.md                            # 仓库说明文档
├── .gitignore                           # 忽略 IDE 临时文件与超过 Gitee 100MB 上限的大视频
├── assets/
│   ├── common.css                       # 全站共用顶部导航、上下翻页器与灯箱样式
│   ├── common.js                        # 全局导航渲染、图片放大灯箱、一键复制代码与视频降级脚本
│   └── images/                          # 预留静态图片目录
├── modules/                             # 6 个独立视觉设计的课程模块专题页面
│   ├── 3d-printing.html
│   ├── soldering.html
│   ├── eda-pcb.html
│   ├── laser.html
│   ├── arduino.html
│   └── midterm-tetris.html
└── 课程/                                # 全学期原始图片、视频、模型、任务书与源码素材
    ├── 3D 建模和3D打印/
    ├── 电子焊接/                         # 注：193MB 原始视频 VID20260930155253.mp4 已由 .gitignore 本地保留
    ├── EDA PCB板设计/
    ├── 激光雕刻/                         # 3 件激光雕刻实物成品照片
    ├── arduino嵌入式开发/
    └── 期中创客项目/
```

---

## 🚀 预览与同步说明

1. **本地浏览**：直接双击打开根目录 [`index.html`](index.html) 即可在任意现代浏览器中完整体验全部 7 个页面的自由切换、图片全屏灯箱、代码一键复制、引脚高亮与俄罗斯方块状态机模拟。
2. **关于 Gitee 与课程镜像站同步说明**：
   - `课程/电子焊接/` 下两段原始高码率视频（193 MB 与 79 MB）均已在 `.gitignore` 中设为本地保留，使线上仓库保持约 **41.5 MB** 轻量化体积，确保 Gitee 推送与课程 `swjtufablab.github.io` 汇总站顺利同步；本地打开网页仍可直接播放。
   - 期中项目 `课程/期中创客项目/esp32-Tetris-Game` 的嵌套 `.git` 目录已移除，`Tetris_game.ino` 已作为主仓库普通源码文件正常追踪，在线可直接浏览与下载。
