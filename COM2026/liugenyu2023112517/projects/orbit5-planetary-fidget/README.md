# Orbit-5 · 五行星齿轮解压玩具

![Orbit-5 成品 3/4 渲染](renders/orbit5_hero.png)

一个从 3D 打印社区项目出发、用 Python 参数化重新建模的中等复杂度作品：**75 mm 十二瓣握持环座**里，20 齿日轮带动 **5 个 10 齿行星轮**与 40 齿内齿圈啮合。全件 7 个打印零件，不需要螺丝、轴承、弹簧或胶水；打印完放入、转两下就能玩。

> 参考项目：**[Planetary Gear Fidget *UPDATED*](https://www.printables.com/model/1279733-planetary-gear-fidget-updated)**，作者 **TroutThing**，许可 **CC BY 4.0**。  
> 本项目是独立编写的参数化复刻，不包含原作者的 STL、CAD 或照片；所有几何都由 [`src/orbit5.py`](src/orbit5.py) 从零生成。详见 [`CREDITS.md`](CREDITS.md)。
>
> 课程提交用的过程记录见 HTMLLog：[期末项目完整记录](../../COM2026/liugenyu2023112517/final.html) · [提交检查清单](../../SUBMISSION_CHECKLIST.md)。

## 成品概览

| 项目 | 参数 |
|---|---|
| 外形 | Ø 75 × 10 mm |
| 环座底板 | Ø 72 × 1.2 mm |
| 齿轮参数 | 模数 1.5，压力角 20°，标准渐开线 |
| 齿数 | 日轮 20 / 行星轮 10 × 5 / 内齿圈 40 |
| 齿圈关系 | 40 = 20 + 2 × 10 |
| 行星轮布置 | 5 个，均布 72°，相邻齿顶间隙 8.45 mm |
| 配合间隙 | 侧隙 0.20 mm；齿顶/齿根径向间隙 0.375 mm；齿轮底面离底板 0.15 mm |
| 零件数 | 7 件：环座 ×1、日轮 ×1、行星轮 ×5 |
| 材料与用量 | PLA，100% 填充约 36.5 g（不含裙边/废料） |
| 打印 | 0.4 mm 喷嘴、0.20 mm 层高、无需支撑 |
| 运动关系 | 固定环座：日轮转 1 圈 = 五轮整体公转 1/3 圈；行星轮绝对自转 -1 圈 |

![尺寸与齿数标注](renders/orbit5_dimensions.png)

## 下载与打印

| 文件 | 数量 | 说明 |
|---|---:|---|
| [`stl/orbit5_ring_base.stl`](stl/orbit5_ring_base.stl) | 1 | 环座：12 瓣外握持、40 齿内齿圈、一体底板 |
| [`stl/orbit5_sun.stl`](stl/orbit5_sun.stl) | 1 | 20 齿日轮 |
| [`stl/orbit5_planet.stl`](stl/orbit5_planet.stl) | 5 | 10 齿行星轮，打印 5 份 |
| [`stl/orbit5_print_plate.3mf`](stl/orbit5_print_plate.3mf) | — | 7 个独立对象的排版文件，适配 200 × 200 mm 平台 |

- 三个 STL 均以 **Z = 0 为热床面**，导入切片软件即可打印，不会悬空。
- 推荐先把三个零件按 100% 填充、0.20 mm 层高切片，关闭支撑，开启 3–5 mm 裙边/外圈；齿轮较小，裙边有助于首层稳定。
- 材料优先 **PLA / PLA+**；首件不建议用丝绸、木纹、金属粉或碳纤填充料，齿形公差更容易跑偏。
- 完整切片参数、首件调参与后处理见 [`docs/PRINTING.md`](docs/PRINTING.md)。

## 装配

![三步装配图](renders/orbit5_assembly_steps.png)

1. **环座平放**：把环座放在桌面，底板朝下。
2. **日轮居中**：把日轮放进环座中心；它会被 5 个行星轮间接定心。
3. **行星轮对位**：5 个行星轮齿数相同，任取一面朝上。先放 1 号行星轮，使其同时嵌入日轮和内齿圈；再按 72° 间隔依次放入其余 4 个。将日轮轻轻来回转 10–20°，五个行星轮会自行找到正确啮合相位。
4. **检查手感**：手指拨动日轮或行星轮，应能连续转动、无明显卡滞。不要用钳子硬压；若有毛刺，用美工刀或去毛刺刀轻刮齿顶与底面。

> 这是**分件打印、放入式组装**，不是 print-in-place 一体打印。底板托住所有齿轮；把成品倒过来时齿轮会掉出，属于正常结构。

![爆炸图](renders/orbit5_exploded.png)

## 参数化复现

环境：Python 3.11+，约 5 MB 依赖。

```powershell
python -m pip install -r src/requirements.txt
python src/orbit5.py all      # 生成 STL、3MF 和 docs/validation.json
python src/render.py          # 可选：重新生成全部渲染图
```

`src/orbit5.py` 的 `Params` 数据类集中了齿数、模数、压力角、背隙、轴向间隙、外轮廓、底板和曲线采样数。改参数后重新运行 `all`，脚本会重新生成模型并执行干涉/水密性检查。设计推导见 [`docs/DESIGN.md`](docs/DESIGN.md)。

## 数字验证

[`docs/validation.json`](docs/validation.json) 是自动生成的检查报告，当前 15 项全部通过：

- **2D 啮合干涉**：单行星轮在完整 360° 日轮转角内按 0.25° 采样（1441 个位置），再对 5 行星轮全列按 1° 采样（361 个位置）。日轮-行星轮、行星轮-内齿圈、相邻行星轮的最大重叠面积均为 **0.0 mm²**。
- **3D 装配干涉**：使用三维布尔体积检查环座、日轮和 5 个行星轮，最大重叠体积 **0.0 mm³**。
- **网格质量**：3 个 STL 全部水密、法线绕序一致、单连通体，三角化后体积与参数化实体一致。
- **3MF 排版**：7 个独立对象，整体尺寸 149 × 151.5 × 10 mm，位于 200 × 200 mm 平台内。

**验证边界**：以上均为数字几何、运动学和网格检查；当前环境没有实体打印机，未进行实物试打。实际配合会受打印机流量、象脚、材料收缩和首层厚度影响，首件请按 [`docs/PRINTING.md`](docs/PRINTING.md) 的容差章节微调。

## 目录

```text
orbit5-planetary-fidget/
├─ README.md
├─ CREDITS.md
├─ LICENSE                  CC BY 4.0 完整许可文本
├─ stl/
│  ├─ orbit5_ring_base.stl
│  ├─ orbit5_sun.stl
│  ├─ orbit5_planet.stl
│  └─ orbit5_print_plate.3mf
├─ renders/
│  ├─ orbit5_hero.png
│  ├─ orbit5_top.png
│  ├─ orbit5_exploded.png
│  ├─ orbit5_dimensions.png
│  └─ orbit5_assembly_steps.png
├─ src/
│  ├─ orbit5.py             参数化建模、STL/3MF 导出、验证
│  ├─ render.py             2D 装配图与标注图
│  ├─ raster_render.py      无 OpenGL 的 z-buffer 渲染器
│  └─ requirements.txt
└─ docs/
   ├─ DESIGN.md             齿轮数学、机构与验证方法
   ├─ PRINTING.md           切片参数、装配与容差调参
   └─ validation.json       自动生成的验证报告
```

## 许可与署名

- 本项目：**CC BY 4.0**，见 [`LICENSE`](LICENSE)。
- 原参考设计：**Planetary Gear Fidget *UPDATED***，作者 **TroutThing**，来源 [Printables 1279733](https://www.printables.com/model/1279733-planetary-gear-fidget-updated)，同为 **CC BY 4.0**。
- 完整署名、改动说明与第三方链接见 [`CREDITS.md`](CREDITS.md)。

转载请保留作者署名、来源链接、许可链接和改动说明。

---

小玩具含小零件，不适合 3 岁以下儿童；仅作为桌面解压玩具，不用于承重或机械传动。
