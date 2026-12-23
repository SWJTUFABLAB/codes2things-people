# mm 的创客课程作业仓库

「从代码到实物：DIY半导体设备」课程作业与学习日志的存放仓库。学习日志按课程条目拆成独立网页（`9.html` 中期创客项目、`13.html` 期末创新项目），作业与项目的模型文件、说明文档、固件和图片放在 `homework/` 下。

## 目录结构

```
.
├── index.html                  站点首页（列出方向与本人目录）
├── style.css                   首页样式
├── JD2026/
│   └── tangmiaomiao2026112788/ 个人日志目录（自包含，可整目录拷进课程仓库）
│       ├── index.html          14 个条目的目录
│       ├── 0.html ~ 13.html    各条目的独立页面（9.html 中期：桌面小机器人；13.html 期末：湿法清洗槽）
│       ├── style.css           页面样式
│       └── img/                日志页面用到的图片（含 wet-*.jpg 期末项目图）
├── homework/
│   ├── final-wet-bench/        期末创新项目：湿法清洗槽（Wet Bench）
│   │   ├── README.md           方案总览：BOM、接线、装配、固件与标定、5 人分工
│   │   ├── docs/               原始方案 + 5 人分工表 + 详细组装手册 + 原理讲解稿
│   │   ├── firmware/           wet_bench.ino（ESP32-S2 主控固件，阈值 2102 / 1940）
│   │   ├── models/             晶圆模拟片 原片.3mf（Ø35×3 mm ×6，Bambu Lab A1 mini）
│   │   ├── video/              联调视频 2 段（wet-test-1/2.mp4）
│   │   └── img/                图纸、打印、焊接、调压、装配接线、OLED/IDE 实拍
│   ├── 3d-phone-box/           3D 作业一：桌面手机收纳盒
│   │   ├── README.md           设计说明、建模流程、打印参数
│   │   ├── phone-box-body.stl  盒体模型
│   │   └── phone-box-lifter.stl 抬升块模型
│   ├── 3d-ring/                3D 作业二：素圈戒指
│   │   ├── README.md           设计说明、切片参数
│   │   ├── ring.stl            戒指模型
│   │   ├── ring-bambu-a1mini.3mf  Bambu Studio 工程文件
│   │   └── img/                渲染图与打印板预览
│   └── laser-bookmark/         激光切割作业：书签 2D 图纸（40×100 mm）
│       ├── 2026112788-唐渺淼-极简书签.dxf  提交版（极简长槽）
│       ├── bookmark-leaf-40x100.dxf        备选叶纹款
│       ├── bookmark-leaf-print-a4.png      A4 1:1 打印校核稿
│       ├── bookmark_leaf_40x100.png / bookmark_min_40x100.png  预览图
│       └── make_bookmark.py                生成脚本
├── .gitignore
├── README.en.md
└── LICENSE
```

## 学习日志

网页版学习日志，入口是 [`JD2026/tangmiaomiao2026112788/index.html`](JD2026/tangmiaomiao2026112788/index.html)。
目录层级按课程仓库规范：`JD2026/<姓名拼音+学号>/`，整个目录可以直接拷进课程的 `codes2things-people` 仓库。

| 条目 | 页面 | 状态 |
| --- | --- | --- |
| 0 个人简介 | [0.html](JD2026/tangmiaomiao2026112788/0.html) | 已填 |
| 1 什么是创客 | [1.html](JD2026/tangmiaomiao2026112788/1.html) | 待补充 |
| 2 Git项目管理 | [2.html](JD2026/tangmiaomiao2026112788/2.html) | 已填（仓库已建） |
| 3 3D设计 | [3.html](JD2026/tangmiaomiao2026112788/3.html) | 已填 |
| 4 3D打印 | [4.html](JD2026/tangmiaomiao2026112788/4.html) | 已填 |
| 5 电子焊接 | [5.html](JD2026/tangmiaomiao2026112788/5.html) | 待补充 |
| 6 C语言入门 | [6.html](JD2026/tangmiaomiao2026112788/6.html) | 已填（K&R《C 编程语言》教材要点与练习程序） |
| 7 嵌入式计算 | [7.html](JD2026/tangmiaomiao2026112788/7.html) | 已填（ESP32-S2：E0~E8 九项任务与排错） |
| 8 电机项目 | [8.html](JD2026/tangmiaomiao2026112788/8.html) | 已填（DRV8825 步进电机：两个程序已跑，电机未转，附排查清单） |
| 9 中期创客项目 | [9.html](JD2026/tangmiaomiao2026112788/9.html) | 已填（桌面小机器人） |
| 10 PCB设计 | [10.html](JD2026/tangmiaomiao2026112788/10.html) | 已填（LED 徽章板打样） |
| 11 半导体制造工艺讲座和企业参观 | [11.html](JD2026/tangmiaomiao2026112788/11.html) | 参观已填，讲座待补充 |
| 12 激光切割 | [12.html](JD2026/tangmiaomiao2026112788/12.html) | 已填设计稿（书签 DXF 40×100，待切割成品） |
| 13 期末创新项目 | [13.html](JD2026/tangmiaomiao2026112788/13.html) | 已填（湿法清洗槽 Wet Bench） |

## 期末创新项目：湿法清洗槽（Wet Bench）

[查看完整方案与交付说明 →](homework/final-wet-bench/README.md)　·　[个人日志 13.html](JD2026/tangmiaomiao2026112788/13.html)

5 人小组用一下午完成的期末创新项目：用现成透明直壁收纳盒当槽体（不裁亚克力、不用激光切割、盒壁不打孔），核心结构件靠 Fusion 360 建模 + 3D 打印自制。按开始 → 12V 小水泵自动注水到 45 mm 水位 → 停泵浸泡 20 秒 → TD 水质传感器测电导率 → OLED 显示结果；水脏蜂鸣三声 `RINSE NEEDED`，干净响一声 `DI WATER OK`。

![湿法清洗槽俯视摆放与走线图](homework/final-wet-bench/img/wet-diagram-top.png)

- **工艺定位**：演示半导体湿法清洗 RCA 流程中的「DI 水冲洗 + 水质纯度监测」环节，全程只用清水/淡盐水，不接触化学药液
- **自制件（4 个 3D 打印件）**：晶圆片架（50×30×45 mm，3 条卡槽）、可调 C 形水位夹（开口 = 壁厚 t + 0.5 mm）、管卡、液位标尺（45 mm 刻度）
- **主控**：ESP32-S2（ESP32S2 Dev Module，COM4）+ M03 水位（GPIO1）+ TD 水质（GPIO2）+ 继电器（GPIO4）+ 开始按键（GPIO5）+ OLED（GPIO8/9）+ 有源蜂鸣器（GPIO10）；实测阈值 LEVEL 2102 / TD 1940
- **供电**：12V 给水泵（经继电器 COM/NO），XL1509 从 12V 降压到 5V 给控制侧，12V 与 5V 分开且全部 GND 共地
- **固件**：`homework/final-wet-bench/firmware/wet_bench.ino`，非阻塞状态机 + 注水超时保护 + 串口实时读数（`LEVEL=`、`TD=`）用于现场标定；干态 4095/4095，遇水下降，清水联调读数正常
- **团队分工**：A 盒子与试水、B 建模打印、C 水电接线、D 程序标定、E 讲解记录；设 1:00 / 2:20 / 2:45 三个交接检查点
- **最终结果**：2026-12-21 期末展示，成品装置 + BF-14 展板获得 **A 等级**

![湿法清洗槽最终成品与 BF-14 展板](homework/final-wet-bench/img/wet-final.jpg)

方案全文、BOM、接线表、标定步骤和 5 人分工时间线见 [`homework/final-wet-bench/README.md`](homework/final-wet-bench/README.md)，原始文档、[《详细组装手册》](homework/final-wet-bench/docs/湿法清洗槽_详细组装手册.md)与[《原理讲解稿》](homework/final-wet-bench/docs/湿法清洗槽_原理讲解稿.md)在 [`docs/`](homework/final-wet-bench/docs/)；晶圆圆片模型、联调视频分别在 `models/`、`video/`。

## 3D 建模与打印作业

### 作业一：桌面手机收纳盒

[查看完整说明 →](homework/3d-phone-box/README.md)

一个放在桌面上的手机收纳装置，解决手机随手放容易倒、容易占地方的问题。用 Autodesk Fusion 建模，拆成盒体与抬升块两个零件，FDM 打印后组合使用，无需支撑。

- 盒体外形：113 × 96 × 148 mm
- 抬升块外形：94.2 × 60 × 40 mm
- 材料：PLA，层高 0.2 mm，20% 填充

### 作业二：素圈戒指

[查看完整说明 →](homework/3d-ring/README.md)

3D 打印入门的第一个实做件，用来把「建模 → 切片 → 打印 → 取下成品」整条链路走通。素圈造型、圆角截面，24 mm 外径、6 mm 环高。

![戒指打印效果](homework/3d-ring/img/ring-render.png)

- 外形：24 × 24 × 6 mm
- 材料：PETG 淡蓝，层高 0.2 mm，15% 填充
- 打印机：Bambu Lab A1 mini，无需支撑

两个作业的设计思路、建模步骤和打印参数，见各自目录下的说明文档。

## 许可

本项目采用 MIT 许可证，详见 [LICENSE](LICENSE)。
