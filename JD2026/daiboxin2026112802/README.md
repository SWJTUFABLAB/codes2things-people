# 从代码到实物：DIY半导体设备 · 课程个人日志

> JD2026 · 从代码到实物：DIY半导体设备（集成）课程个人日志网站（HTMLLog）

个人课程日志网站，记录三维设计、3D 打印、电子焊接、C 语言、嵌入式开发、电机项目、中期创客项目、PCB 设计、半导体工艺参观、激光切割与期末创新项目的实践过程、问题与思考。

网站使用纯静态 **HTML / CSS / JavaScript** 编写，无框架、无构建步骤：克隆仓库后直接打开 `index.html` 即可浏览，也可部署到任意静态托管平台。

## 基本信息

| 项目 | 内容 |
| --- | --- |
| 姓名 | 代博鑫 |
| 学号 | 2026112802 |
| 专业班级 | 集成电路科学与工程 01 班 |
| 课程 | JD2026 · 从代码到实物：DIY半导体设备（集成） |
| 学期 | 2026 秋季 |

## 页面预览

![首页预览](assets/preview-home.png)

## 网站特点

- **14 篇课程日志**：第 0–13 章覆盖课程全部章节，首页以卡片目录展示。
- **章节页体验**：左侧章节目录、当前章节高亮、上一章 / 下一章导航、页面顶部阅读进度条。
- **视觉与交互**：首页晶圆主视觉、关键词滚动带、卡片聚光与悬停动效；章节页支持图片点击放大、代码一键复制和回到顶部。
- **响应式布局**：手机端自动将侧边目录折叠为可展开菜单。
- **深色模式**：跟随系统主题自动切换。
- **打印友好**：打印时隐藏导航、侧栏和进度条。
- **零外部依赖**：不需要 Node.js，也不需要构建；任何静态服务器都可以托管。

## 快速开始

### 本地预览

```bash
git clone https://gitee.com/dbx1234566/ddd123.git
cd ddd123
```

直接双击 `index.html`，或在目录中启动本地静态服务器：

```bash
python -m http.server 8000
```

然后在浏览器打开 <http://localhost:8000/>。

### 部署到静态托管

将整个仓库发布到支持静态站点的平台（如 Gitee Pages、GitHub Pages），保证 `index.html` 位于站点根目录即可。

## 第 9 章相关文件

- [蓝牙html](蓝牙.html)：手机端 ESP32-DeskPet 蓝牙控制页面，需使用支持 Web Bluetooth 的浏览器并通过 HTTPS 或 localhost 打开。
- [桌面时钟代码.ino](桌面时钟代码.ino)：第 9 章完整 Arduino 代码（Arduino IDE 分区选择 `Huge APP (3MB No OTA/1MB SPIFFS)`）。

## 日志目录

| 章节 | 标题 | 主要内容 |
| --- | --- | --- |
| 00 | 个人简介 | 姓名、专业班级、兴趣方向与学习目标 |
| 01 | 什么是创客 | 创客理念与课程学习心得 |
| 02 | Git项目管理 | Git 基本操作与版本管理心得 |
| 03 | 3D设计 | SolidWorks 2025 戒指模型参数化建模 |
| 04 | 3D打印 | 手机支架打印与切片参数总结 |
| 05 | 电子焊接 | 电机驱动接口板焊接及虚焊返修 |
| 06 | C语言入门 | 电机转速控制练习、指针与 PWM 占空比 |
| 07 | 嵌入式计算 | LOLIN S2 MINI 点灯、I2C 与 USB-CDC 调试 |
| 08 | 电机项目 | 直流 / 步进电机驱动与故障排查 |
| 09 | 中期创客项目 | ESP32-C3 + OLED 的多功能 WiFi 智能桌面时钟 / 桌宠（蓝牙 + 网页控制；自定义 3D 打印外壳） |
| 10 | PCB设计 | CR2032 双 LED 小板：原理图、布局布线、3D 预览与设计流程 |
| 11 | 半导体制造工艺讲座和企业参观 | 参观成都高投芯未半导体有限公司；了解功率半导体工艺与产线 |
| 12 | 激光切割 | 期末项目亚克力底板：SolidWorks 建模与激光切割尺寸图 |
| 13 | 期末创新项目 | 晶圆真空吸附台（小组：临时起义；模拟晶圆搬运固定与在位检测） |

## 目录结构

```text
.
├── index.html                    # 网站首页与日志目录
├── 0.html ~ 13.html              # 各章个人日志
├── 蓝牙.html                     # 第 9 章手机端蓝牙控制页面
├── 桌面时钟代码.ino              # 第 9 章完整 Arduino 代码
├── 3d-print/
│   ├── 02_吸盘固定座.step        # 第 13 章吸盘固定座
│   ├── 03_吸盘变径接头.step      # 第 13 章吸盘变径接头
│   ├── 04_光电开关固定座.step    # 第 13 章光电开关固定座
│   ├── 05_示意晶圆.step          # 第 13 章示意晶圆
│   ├── 泵支架_角码.step         # 第 13 章泵支架角码（一侧）
│   ├── 泵支架_角码_另一侧.step  # 第 13 章泵支架角码（另一侧）
│   └── 总装.step                 # 第 13 章总装模型
├── cad/
│   ├── 底座腔体1（自做）.SLDPRT  # 第 13 章底座腔体
│   ├── 吸附面板1（自做）.SLDPRT  # 第 13 章吸附面板
│   ├── 气管接头1（自做）.SLDPRT  # 第 13 章气管接头
│   ├── 晶圆1（自做）.SLDPRT      # 第 13 章示意晶圆
│   └── 泵固定角码.SLDPRT         # 第 13 章泵固定角码
├── code/
│   ├── 最终代码.cpp              # 第 13 章最终版 Arduino/C++ 源程序
│   └── 代码源文件.cpp            # 第 13 章上一版源程序
├── assets/
│   ├── 3d-print-failure.jpg       # 第 13 章 3D 打印失败件
│   ├── bambu-printer.jpg         # 第 4 章 Bambu Lab 打印机
│   ├── ble-control.jpg           # 第 9 章蓝牙控制页面截图
│   ├── bluetooth-pairing.jpg     # 手机蓝牙配对界面
│   ├── cannon-closeup.jpg        # 第 4 章黄色玩具炮近景
│   ├── ch07-blink.png            # 第 7 章 GPIO 点灯代码截图
│   ├── ch07-hello.png            # 第 7 章串口 Hello World 代码截图
│   ├── ch08-motor-setup.jpg      # 第 8 章电机实验接线实物
│   ├── ch13-debug-hello.png      # 第 13 章调试：最小 HELLO 程序
│   ├── ch13-debug-partition.png  # 第 13 章调试：分区表报错
│   ├── ch13-debug-pin-test.png   # 第 13 章调试：GPIO 测试
│   ├── ch13-debug-serial.png     # 第 13 章调试：晶圆在位及泵启动
│   ├── ch13-debug-setup.png      # 第 13 章调试：setup 检查
│   ├── ch13-process-0913.jpg     # 第 13 章：20 日上午装配接线（09:13）
│   ├── ch13-process-0945.jpg     # 第 13 章：20 日上午装配接线（09:45）
│   ├── ch13-process-1015.jpg     # 第 13 章：20 日上午装配接线（10:15）
│   ├── ch13-process-1023.jpg     # 第 13 章：20 日上午装配接线（10:23）
│   ├── ch13-process-20261220-poster.jpg # 第 13 章：20 日上午接线视频封面
│   ├── ch13-process-20261220.mp4 # 第 13 章：20 日上午接线过程视频
│   ├── ch13-allparts-20261220-poster.jpg # 第 13 章：20 日上午所有零件跑通视频封面
│   ├── ch13-allparts-20261220.mp4 # 第 13 章：20 日上午所有零件跑通视频
│   ├── ch13-nut-modification.jpg # 第 13 章：3D 打印支架螺母位置改造
│   ├── ch13-final-assembly.jpg   # 第 13 章：最终装配完成照片
│   ├── ch13-final-demo-poster.jpg # 第 13 章：最终演示视频封面
│   ├── ch13-final-demo.mp4       # 第 13 章：最终演示视频
│   ├── ch13-afternoon-group.jpg  # 第 13 章：20 日下午小组合影
│   ├── ch13-afternoon-setup.jpg  # 第 13 章：20 日下午演示桌照片
│   ├── ch13-afternoon-demo.mp4   # 第 13 章：20 日下午演示视频
│   ├── ch13-process-poster.jpg   # 第 13 章制作过程视频封面
│   ├── ch13-process.jpg          # 第 13 章制作过程照片
│   ├── ch13-process.mp4          # 第 13 章制作过程视频
│   ├── ch13-sensor-debug-done.png # 第 13 章：20 日上午传感器调试完成
│   ├── ch13-team-photo.jpg       # 第 13 章小组合影
│   ├── chipower-visit.jpg        # 第 11 章芯未半导体企业参观
│   ├── clock-3d-printed-case.jpg # 第 9 章 3D 打印时钟外壳
│   ├── clock-countdown-mode.jpg  # 第 9 章倒计时模式
│   ├── clock-pet-mode.jpg        # 第 9 章时钟桌宠模式
│   ├── clock-weather-display.jpg # 第 9 章天气模式显示效果
│   ├── esp32-code-upload.png     # 第 13 章代码烧录完成截图
│   ├── igbt-wafer.jpg            # 第 11 章 IGBT 12 寸晶圆展品
│   ├── knife-model.png           # 第 3 章骷髅匕首模型
│   ├── laser-cut-drawing.png     # 第 13 章底板激光切割尺寸图
│   ├── laser-cut-part.png        # 第 13 章底板实体模型
│   ├── laser-cut-sketch.png      # 第 13 章底板草图
│   ├── led-board-3d.png          # 第 10 章 PCB 3D 预览图
│   ├── led-board-layout.png      # 第 10 章 PCB 布局布线图
│   ├── led-board-schematic.png   # 第 10 章原理图
│   ├── led-soldering-board.jpg   # 第 5 章多路 LED 练习板
│   ├── preview-home.png          # README 预览图
│   ├── printed-models.jpg        # 第 4 章 3D 打印作品
│   ├── team-photo.jpg            # 第 9 章小组合照
│   └── wafer-sample.jpg          # 第 11 章晶圆样品
├── style.css                     # 全站样式（响应式 / 深色模式 / 打印）
├── script.js                     # 阅读进度条与移动端目录交互
├── favicon.svg                   # 站点图标
├── docs/
│   └── 原始日志.md               # 日志内容原文（归档）
├── README.md                     # 项目说明
└── LICENSE                       # MIT License
```

## 如何修改内容

1. **修改文字**：打开对应的 `0.html`–`13.html`，修改 `<dd>` 中的正文；字段名在 `<dt>` 中。
2. **添加图片**：将图片放入 `assets/`，在对应 `<dd>` 中使用：

   ```html
   <figure>
     <img src="assets/手机支架.jpg" alt="3D 打印的手机支架">
     <figcaption>图：3D 打印手机支架</figcaption>
   </figure>
   ```

3. **调整配色**：修改 `style.css` 顶部的 CSS 变量（如 `--brand`、`--bg`）即可统一调整全站颜色。
4. **新增章节**：需要同时修改首页卡片、所有页面的侧边目录以及上一章 / 下一章导航；改动面较大，建议先确认章节结构。

## 技术栈

- HTML5
- CSS3（CSS 变量、Grid / Flexbox、媒体查询、`prefers-color-scheme`）
- 原生 JavaScript（无第三方库）

## 致谢

感谢 **JD2026 · 从代码到实物：DIY半导体设备（集成）** 课程提供的实践机会与指导。

课程日志索引：<https://swjtufablab.github.io/codes2things-people/>

## License

本项目基于 [MIT License](LICENSE) 开源。

---

**代博鑫** · 2026112802 · 集成电路科学与工程 01 班
