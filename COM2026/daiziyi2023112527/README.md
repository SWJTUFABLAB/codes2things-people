# 从代码到实物：造你所想 · 代梓屹的个人日志

代梓屹 · 西南交通大学 计算机与人工智能学院 · 软件工程 2023-03 班 · 学号 2023112527

《从代码到实物：造你所想》课程的个人日志网站，记录 2026 年 9 月 9 日到 11 月 25 日的 12 周课程实践：Git、3D 设计、3D 打印、电子焊接、嵌入式计算、PCB 设计与激光切割；期末完成双舵机四象限光敏追光装置。中期项目“按键式自动翻盖收纳盒”目前为设计 + 仿真验证阶段，实物待制作。

- 仓库地址：<https://gitee.com/dai-mengye/2023112527-Daiziyi>
- 网站入口：[index.html](index.html)
- 本地查看：直接双击 `index.html`，或执行 `python -m http.server 8000` 后访问 `http://localhost:8000/`
- 在线预览：Gitee 仓库默认展示文件列表，不会自动渲染 `index.html`；如需在线访问，可在仓库的「服务 → Gitee Pages」中开启静态页服务（入口选根目录）。

## 页面一览

| 周次 | 日期 | 内容 | 页面 |
| --- | --- | --- | --- |
| 0 | 2026-09-09 | 个人简介 | [0.html](0.html) |
| 1 | 2026-09-16 | 什么是创客 | [1.html](1.html) |
| 2 | 2026-09-23 | Git 项目管理 | [2.html](2.html) |
| 3 | 2026-09-30 | 3D 设计 | [3.html](3.html) |
| 4 | 2026-10-07 | 3D 打印 | [4.html](4.html) |
| 5 | 2026-10-14 | 电子焊接 | [5.html](5.html) |
| 6 | 2026-10-21 | 嵌入式计算 | [6.html](6.html) |
| 7 | 2026-10-28 | 中期创客项目：按键式自动翻盖收纳盒（设计 + 仿真验证） | [7.html](7.html) |
| 8 | 2026-11-04 | PCB 设计 | [8.html](8.html) |
| 9 | 2026-11-11 | 激光切割 | [9.html](9.html) |
| 10 | 2026-11-18 | 设计思维 | [10.html](10.html) |
| 11 | 2026-11-25 | 期末创新项目：双舵机追光装置 | [11.html](11.html) |

## 做出来的东西

| 3D 打印皮卡丘 | 声控闪灯板 |
| --- | --- |
| <img src="assets/pikachu.jpg" alt="绿色 PLA 3D 打印的皮卡丘摆件" width="220"> | <img src="assets/sound-board.jpg" alt="声控闪灯板测试" width="220"> |

| PCB 3D 预览 | 木板二维码卡片 |
| --- | --- |
| <img src="assets/pcb-3d.png" alt="嘉立创EDA 3D 预览" width="360"> | <img src="assets/qr-card.jpg" alt="木质二维码卡片" width="180"> |

| 期末项目：双舵机追光装置 | 初始概念中的 SG90 舵机 |
| --- | --- |
| <img src="assets/final-circuit.jpg" alt="双舵机追光装置的面包板电路" width="360"> | <img src="assets/final-servo.jpg" alt="SG90 舵机与舵盘" width="180"> |

期末演示视频见 [11.html](11.html) 的「演示」小节，文件为 [assets/final-demo.mp4](assets/final-demo.mp4)。

中期项目“按键式自动翻盖收纳盒”目前完成结构设计、接线和程序方案，并增加了浏览器端功能仿真；结构图、接线图和仿真见 [7.html](7.html)，源文件为 [assets/midterm-design-structure.svg](assets/midterm-design-structure.svg)、[assets/midterm-design-wiring.svg](assets/midterm-design-wiring.svg) 和 [assets/midterm-sim.js](assets/midterm-sim.js)。实物、过程照片和演示视频待制作。

## 技术说明

- **纯静态站点**：HTML + CSS + 少量原生 JavaScript，无框架、无构建步骤，可直接双击打开或托管在静态页面服务上。
- **视觉**：蓝绿与陶土橙配色，网格底纹、卡片式布局；每个页面都有标题、事实卡片、正文和上一篇/下一篇导航。
- **功能**：右上角按钮切换深浅色主题（用 `localStorage` 记住选择）；顶部阅读进度条；移动端响应式布局；打印时隐藏界面元素。
- **无障碍**：`skip-link`、语义化标签、图片 `alt`、导航 `aria-label`，主题按钮带动态 `aria-label`。
- **图片**：作品照片与嘉立创EDA 截图按网页需要做了缩放和压缩；页面使用相对路径，`index.html`、各周页面与 `assets/` 需保持在同一目录。
- **视频**：`assets/final-demo.mp4` 为 9 秒、1280×720 的演示，已转换为 H.264/AAC，带封面图，`preload="metadata"`，不自动播放。
- **功能仿真**：`7.html` 内嵌按键—舵机—LED—串口状态的浏览器端仿真，脚本为 `assets/midterm-sim.js`；仿真用于验证控制逻辑，不等同于实物制作。
- **示意图**：Git 工作流程、3D 打印流程、声控闪灯板信号流程，以及中期项目的结构图和接线图为内联 SVG 或 SVG 文件，不依赖外部资源。

## 目录结构

```text
.
├── index.html                  # 首页：12 周日志、作品、工具箱、结课总结
├── 0.html ~ 11.html           # 每周日志页面
├── assets/
│   ├── style.css               # 全站样式
│   ├── app.js                  # 主题切换与阅读进度
│   ├── favicon.svg             # 站点图标
│   ├── pikachu.jpg             # 绿色 3D 打印皮卡丘
│   ├── sound-board.jpg         # 声控闪灯板
│   ├── pcb-3d.png              # 嘉立创EDA 3D 预览
│   ├── pcb-layout.png          # PCB 布局过程截图
│   ├── pcb-check.png           # PCB 检查提示截图
│   ├── qr-card.jpg             # 激光切割木板二维码卡片
│   ├── midterm-design-structure.svg  # 中期项目结构概念图
│   ├── midterm-design-wiring.svg     # 中期项目接线示意图
│   ├── midterm-sim.js          # 中期项目浏览器端功能仿真
│   ├── final-servo.jpg         # 期末项目：初始概念中的 SG90 舵机
│   ├── final-circuit.jpg       # 期末项目：面包板电路
│   ├── final-demo.mp4          # 期末项目演示视频
│   └── final-demo-poster.jpg   # 期末演示视频封面
└── README.md
```

## 说明

- 中期创客项目“按键式自动翻盖收纳盒”为个人项目，目前完成结构设计、接线、程序方案和浏览器端功能仿真；实物、3D 打印照片、接线照片和演示视频待制作，页面中如实标注为“设计 + 仿真验证”。
- 期末创新项目“双舵机四象限光敏追光装置”由代梓屹与谷志强共同完成：代梓屹负责 3D 建模与文档，谷志强负责电路设计与程序调试。结构环体因打印机被占用尚未打印，演示使用面包板电路和两个舵机。
- 演示视频已补到第 11 周；环体的打印、装调和完整追光演示后续再补。
- 页面中的作品照片、截图与视频用于本课程个人日志记录；期末项目图片由团队成员共同提供。
