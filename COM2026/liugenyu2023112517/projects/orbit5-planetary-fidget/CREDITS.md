# 署名与许可 / Credits & License

## 原参考设计

本项目的设计动机、外形尺寸和机构类型来自下面这件社区作品：

- **Title**: Planetary Gear Fidget *UPDATED*
- **Author**: TroutThing
- **Source**: <https://www.printables.com/model/1279733-planetary-gear-fidget-updated>
- **License**: Creative Commons Attribution 4.0 International (CC BY 4.0)
  <https://creativecommons.org/licenses/by/4.0/>
- **参考核对页**: Unique3D 商品页（明确标注作者、许可、尺寸与 PLA 材料）
  <https://unique3d.in/shop/planetary-gear-fidget-updated-1279733/>

参考页给出的外形约为 75 × 75 × 10 mm，材料为 PLA，并注明：

> Planetary Gear Fidget *UPDATED* by TroutThing, released under a Creative Commons Attribution 4.0 licence.

## 本项目做了什么

**Orbit-5** 是对上述作品的独立参数化重绘，并非原 CAD/STL 的复制或转存：

- 所有齿轮轮廓、环座、底板、外握持瓣、STL 和 3MF 都由 [`src/orbit5.py`](src/orbit5.py) 从零生成。
- 没有下载、打包或再分发原作者的 STL、CAD、图纸或照片；参考图仅用于观察机构与外形，未放入本仓库。
- 齿数组合选用 20 / 10 / 40，五个行星轮按 72° 均布；本项目补充了渐开线生成、0.20 mm 背隙、0.15 mm 轴向间隙、40 齿内齿圈刀具轮廓、12 瓣外握持轮廓和一体化 1.2 mm 底板。
- 结构改为**分件打印 + 放入式装配**：环座、日轮、5 个行星轮共 7 件，依靠环座底板承托，不使用打印一体成型。
- 新增了自动验证（2D 啮合干涉、3D 布尔干涉、STL 水密性、3MF 排版）、参数化重建脚本、渲染图和中文打印文档。

## 本项目许可

除另有说明外，本仓库中 **Orbit-5** 项目（模型文件、源代码、渲染图、文档）采用：

**Creative Commons Attribution 4.0 International (CC BY 4.0)**

SPDX-License-Identifier: `CC-BY-4.0`

完整许可文本见 [`LICENSE`](LICENSE)，或访问：
<https://creativecommons.org/licenses/by/4.0/legalcode>

建议的转载署名：

> Orbit-5 — 五行星齿轮解压玩具，基于 TroutThing 的 “Planetary Gear Fidget *UPDATED*”（CC BY 4.0）重新建模。  
> 本项目由 genyu77 制作，以 CC BY 4.0 发布；已修改：参数化重绘、分件结构、底板、外轮廓、验证脚本与文档。

## 工具与依赖

- [Python](https://www.python.org/)
- [NumPy](https://numpy.org/)
- [manifold3d](https://github.com/elalish/manifold) — 2D/3D 布尔与流形网格导出
- [trimesh](https://trimesh.org/) — STL/3MF 读写与网格检查
- [Matplotlib](https://matplotlib.org/) — 2D 装配/标注图
- [Pillow](https://python-pillow.org/) — 图像合成与放大

以上工具仅作为构建依赖使用，不改变本项目模型与文档的 CC BY 4.0 许可。
