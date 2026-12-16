# mm 的创客课程作业仓库

「从代码到实物：DIY半导体设备」课程作业与学习日志的存放仓库。学习日志按课程条目拆成独立网页，作业的模型文件与说明文档放在 `homework/` 下。

## 目录结构

```
.
├── index.html                  站点首页（列出方向与本人目录）
├── style.css                   首页样式
├── JD2026/
│   └── tangmiaomiao2026112788/ 个人日志目录（自包含，可整目录拷进课程仓库）
│       ├── index.html          14 个条目的目录
│       ├── 0.html ~ 13.html    各条目的独立页面
│       ├── style.css           页面样式
│       └── img/                日志页面用到的图片
├── homework/
│   ├── 3d-phone-box/           3D 作业一：桌面手机收纳盒
│   │   ├── README.md           设计说明、建模流程、打印参数
│   │   ├── phone-box-body.stl  盒体模型
│   │   └── phone-box-lifter.stl 抬升块模型
│   └── 3d-ring/                3D 作业二：素圈戒指
│       ├── README.md           设计说明、切片参数
│       ├── ring.stl            戒指模型
│       ├── ring-bambu-a1mini.3mf  Bambu Studio 工程文件
│       └── img/                渲染图与打印板预览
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
| 6 C语言入门 | [6.html](JD2026/tangmiaomiao2026112788/6.html) | 待补充 |
| 7 嵌入式计算 | [7.html](JD2026/tangmiaomiao2026112788/7.html) | 待补充 |
| 8 电机项目 | [8.html](JD2026/tangmiaomiao2026112788/8.html) | 待补充 |
| 9 中期创客项目 | [9.html](JD2026/tangmiaomiao2026112788/9.html) | 已填（桌面小机器人） |
| 10 PCB设计 | [10.html](JD2026/tangmiaomiao2026112788/10.html) | 已填（LED 徽章板打样） |
| 11 半导体制造工艺讲座和企业参观 | [11.html](JD2026/tangmiaomiao2026112788/11.html) | 参观已填，讲座待补充 |
| 12 激光切割 | [12.html](JD2026/tangmiaomiao2026112788/12.html) | 待补充 |
| 13 期末创新项目 | [13.html](JD2026/tangmiaomiao2026112788/13.html) | 待补充 |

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
