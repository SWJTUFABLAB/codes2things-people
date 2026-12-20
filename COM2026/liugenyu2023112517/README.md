# genyu · 从代码到实物 / 3D 打印与参数化设计

本仓库是 **2026 秋“从代码到实物：造你所想”（COM2026）** 的课程仓库，同时收录可复现、可打印、带验证的 3D 打印项目。

## 2026 秋课程 HTMLLog

| 入口 | 说明 |
|---|---|
| [`index.html`](index.html) | 仓库根跳转页，自动进入 HTMLLog 首页 |
| [`COM2026/liugenyu2023112517/index.html`](COM2026/liugenyu2023112517/index.html) | 刘根雨的 HTMLLog 首页：12 个周次页 + 4 个展开页 |
| [`SUBMISSION_CHECKLIST.md`](SUBMISSION_CHECKLIST.md) | 2026-12-18 提交核查结果、堵点、今天必须完成的动作、逐项自检 |
| [`tools/check_htmlog.py`](tools/check_htmlog.py) | 本地链接 / 锚点 / 必需文件 / 待填标记检查器 |

![HTMLLog 首页预览](COM2026/liugenyu2023112517/assets/img/common/site-home.png)

当前页面包含：

- 12 个课次页（0 个人简介 … 11 期末创新项目），按“日期 / 要点 / 工具 / 设计思路 / 心得”组织；
- [期末项目 Orbit-5](COM2026/liugenyu2023112517/final.html) 的完整数字过程：选题、推导、BOM、制作、验证、Bug 日志、许可；
- [中期项目](COM2026/liugenyu2023112517/midterm.html) 的**待填模板**：组名、成员、制作过程、团队合作、团队照片；
- [课程过程](COM2026/liugenyu2023112517/course.html) 与 [总结](COM2026/liugenyu2023112517/summary.html)：明确区分已完成与待补全。

### 当前提交状态（2026-12-18）

- 本地站点、Orbit-5 项目、检查脚本和官方仓库历史合并均已完成；官方表填写的仓库是 **`https://gitee.com/genyu77/genyu`**（公开可访问）。
- 已保留 `genyu` 原有的 `girdemo01` C# 项目，并把 HTMLLog 合并进去（合并提交 `4da95c5`）。
- 已使用 Gitee 用户名 + 私人令牌完成普通 push：`62ed64a..32244b6  master -> master`，**没有 force push**。
- 学号 `2023112517`、班级 `软件班` 已写入站点；小夜灯方案/STL/原理图已完成，实体制作与照片、中期组名/成员/团队合影、1–10 周真实课堂记录仍需本人补齐。
- 课程公开页 <https://swjtufablab.github.io/codes2things-people/> 暂未出现“刘根雨”。
- 飞书“软件班”表需新增第 29 行：`29 / 2023112517 / 刘根雨 / 软件班 / https://gitee.com/genyu77/genyu / 五行星齿轮解压玩具`；中期组名也要今天确认。

详细操作、命令与“不要覆盖已有内容”的提醒见 [`SUBMISSION_CHECKLIST.md`](SUBMISSION_CHECKLIST.md)。

## 期中项目 · 小星球小夜灯

![小星球小夜灯渲染](projects/midterm-little-planet-light/renders/hero.png)

- 一个刻意做简单的“电路 + 3D 打印”作品：**2 个打印件 + 4 个电子元件 + 0 行代码**。
- 3×AAA（4.5 V）→ 滑动开关 → 150 Ω → 5 mm 暖白 LED；电流约 10 mA。
- 底座 Ø76 × 20 mm（电池仓、开关侧窗、LED 立柱）；灯罩 Ø76 × 50 mm（16 个圆窗）。
- 方案、STL、原理图和 12 项数字检查已完成；中期展示按数字设计讲解，**实物进度如实标注“待打印 / 待焊接”**。工作组名：**小星球组**（今天在飞书表确认）。
- 项目入口：[`projects/midterm-little-planet-light/`](projects/midterm-little-planet-light/) · HTMLLog：[中期项目页](COM2026/liugenyu2023112517/midterm.html)

## Orbit-5 · 五行星齿轮解压玩具

![Orbit-5 成品渲染](projects/orbit5-planetary-fidget/renders/orbit5_hero.png)

- 参考社区项目 [Planetary Gear Fidget *UPDATED*](https://www.printables.com/model/1279733-planetary-gear-fidget-updated)（TroutThing，CC BY 4.0），从零参数化重绘，不搬运原作者 STL。
- 20 齿日轮 + 40 齿内齿圈 + 5 个 10 齿行星轮；Ø75 × 10 mm，12 瓣握持外形 + 一体底板。
- 0.4 mm 喷嘴、0.20 mm 层高、无需支撑；7 件 PLA 100% 填充约 36.5 g。
- 2D 全周啮合干涉、3D 布尔干涉、STL 水密性、3MF 排版共 15 项数字检查通过；**实体首件尚未打印**。
- 项目入口：[`projects/orbit5-planetary-fidget/README.md`](projects/orbit5-planetary-fidget/README.md)
- 打印/设计文档：[打印指南](projects/orbit5-planetary-fidget/docs/PRINTING.md) · [设计说明](projects/orbit5-planetary-fidget/docs/DESIGN.md) · [验证报告](projects/orbit5-planetary-fidget/docs/validation.json)

## 仓库目录

```text
.
├─ index.html                       课程 HTMLLog 根跳转
├─ COM2026/liugenyu2023112517/      HTMLLog 静态站点（17 页）
│  ├─ index.html, 0.html … 11.html
│  ├─ final.html, midterm.html, course.html, summary.html
│  └─ assets/                      CSS、项目图片、头像、占位图
├─ projects/midterm-little-planet-light/ 期中：小夜灯 STL、原理图、源码
├─ projects/orbit5-planetary-fidget/ 期末：Orbit-5 源码、STL/3MF、渲染、文档
├─ girdemo01/                       仓库原有 C# 练习项目（已保留）
├─ tools/check_htmlog.py            HTMLLog 本地检查器
└─ SUBMISSION_CHECKLIST.md          2026-12-18 提交检查清单
```

## 许可

- **HTMLLog 的文字与图片**：课程作业内容；Orbit-5 的参考作品与署名见 [CREDITS](projects/orbit5-planetary-fidget/CREDITS.md)。
- **Orbit-5 项目**：**CC BY 4.0**，参考作品为 TroutThing 的 *Planetary Gear Fidget *UPDATED***（CC BY 4.0）。转载或修改请保留署名、来源、许可链接和改动说明。
