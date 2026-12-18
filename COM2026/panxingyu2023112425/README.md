# 折页 ScanFold

**一台夹在桌边的手机扫描仪。**

潘星宇 · 2023112425 · 软件 3 班  
从代码到实物 / COM2026 / 2026 秋

---

## 先看网站

- 首页：[index.html](index.html)
- 期末项目：[final.html](final.html)
- 中期项目：[midterm.html](midterm.html)
- 十二次课程日志：[course.html](course.html)
- 总结：[summary.html](summary.html)

网站是纯静态 HTML/CSS/JS，没有外部字体、CDN 或第三方脚本，断网也能完整打开。

## 这个项目是什么

ScanFold 由两部分组成：

1. **硬件**：一套夹桌式手机俯拍支架。夹体、两段立柱、两段横臂、手机桥和两条侧轨共 14 个打印件，适配 180 mm 盘面（A1 mini 参考）。
2. **软件**：一个 Python 扫描脚本。找纸张四角、透视拉正、白平衡、去阴影、输出 A4 300 dpi，可合并多页 PDF。

它想解决的不是“把纸拍下来”，而是“让手机每次停在同一个位置，让照片每次变回一张纸”。

## 当前状态

| 项 | 状态 |
| --- | --- |
| 3D 模型 / STL | 已完成 14 个件；全部通过水密性、床面、包围盒几何检查 |
| 扫描脚本 | 已完成；3 张合成样张全部找到四角，最大平均角点误差 8.84 px |
| 个人日志网站 | 已完成 17 个页面 |
| 中期实拍 | 已补入 2 张盒盖/面包板照片；灯、按钮未全部装回 |
| 焊接练习记录 | 已补入 2 张洞洞板练习照片 |
| 实物打印 | **未进行** |
| 真实手机扫描照片测试 | **未进行** |
| 正式用户访谈 | **未进行** |

这不是一个已经商业化的产品，也不是一份假装有实物照片的作业。网站上明确写着“数字渲染 / 合成测试 / 未实物打印”，原因就是上面这张表。

## 目录

```text
.
├─ index.html                  # 网站首页
├─ 00.html … 11.html           # 十二次课程日志
├─ midterm.html                # 中期测谎仪专题
├─ final.html                  # 期末折页专题
├─ course.html                 # 课程日志索引
├─ summary.html                # 总结与反思
├─ assets/                     # CSS / JS / 图片 / SVG
├─ hardware/
│  ├─ build_models.py          # 参数化建模 + STL 导出 + 几何检查
│  ├─ render_models.py         # 数字样机渲染
│  ├─ stl/                     # 14 个 STL（打印姿态）
│  ├─ renders/                 # 渲染图 + 装配体 GLB
│  ├─ validation.json          # 几何/视野/打印检查结果
│  └─ README.md                # BOM、打印设置、装配、限制
├─ software/
│  ├─ scan.py                  # 扫描脚本
│  ├─ requirements.txt
│  ├─ README.md
│  ├─ samples/                 # 合成测试输入 / 输出 / PDF
│  └─ tests/                   # 生成样张、测试脚本、结果
├─ tools/                      # 网站生成与素材整理脚本
└─ docs/
   └─ PHOTO_TODO.md            # 待补的实拍/测试素材清单
```

## 快速开始

### 1. 打开网站

直接双击 `index.html` 即可。所有资源都是相对路径。

### 2. 运行扫描脚本

```powershell
python -m pip install -r software/requirements.txt

# 单张
python software/scan.py software/samples/03-shadow.jpg -o software/samples/output/demo_scan.jpg

# 批量 + PDF + 角点叠图
python software/scan.py software/samples -o software/samples/output --pdf --debug
```

更完整的参数、测试结果和限制见 [software/README.md](software/README.md)。

### 3. 重新生成模型

```powershell
python -m pip install -r hardware/requirements.txt
python hardware/build_models.py
```

这会把 14 个件重新导出到 `hardware/stl/`，把装配体写到 `hardware/renders/scanfold.glb`，并更新 `hardware/validation.json`。

### 4. 重新生成网站

```powershell
python tools/build_site.py
```

页头、页脚和 12 次课程日志都来自 `tools/site_content.py`；期中、期末、总结来自 `tools/site_content_projects.py`。改完内容重跑即可。

## 测试与数据

- `hardware/validation.json`：14 个 STL 的打印姿态、水密性、体积、床面检查；还包含镜头高度和 A4 视野估算。
- `software/tests/synthetic_truth.json`：合成样张的已知纸张四角。
- `software/tests/results.json`：扫描测试结果。
- `software/samples/output/all-pages.pdf`：3 页合成测试 PDF。

关键数字：

- 整机高度 **402 mm**，镜头离纸面约 **288 mm**，横臂前伸 **210 mm**。
- 手机宽度 **65–95 mm**，夹桌厚度 **15–40 mm**。
- 打印实体体积 **513.99 cm³**；100% 实心约 **637 g**。实际用 3 墙 + 15–20% 填充会更低，尚未切片。
- A4 视野：按 1× 主摄 60°/45° 保守估算 **238.6 × 332.6 mm**。
- 扫描测试：3/3 找到四角；角点平均误差 3.18 / 8.84 / 3.44 px；输出 2480×3508。

## 如何改

- 换手机宽度、桌板厚度、立柱高度、打印盘面：改 `hardware/build_models.py` 顶部的参数，重跑。
- 换纸型、dpi、灰阶：`python software/scan.py ... --preset a5 --dpi 200 --gray`。
- 改网站内容：改 `tools/site_content*.py` 后重跑 `python tools/build_site.py`。
- 更换平台：3D 设计不依赖特定打印机；软件只依赖 Python 和 OpenCV。

## 已知限制

- **没有实物打印**：水密性和尺寸通过不等于层间强度、夹紧力、悬臂刚度、实际手感通过。
- **没有真实手机扫描照片**：扫描脚本目前只在合成图上测试；阴影、反光、手遮挡、低对比度纸面都可能让检测变差。中期和焊接照片已经补入，但它们不能替代期末扫描的真实测试。
- **没有正式用户访谈**：用户首先是我自己；下一版需要 3 个真实使用者的记录。
- **模型是数字样机**：`.glb` 和网站图片是渲染，不是实物照片；不要把它们当成已经打印成功的证据。

## 素材待补

见 [docs/PHOTO_TODO.md](docs/PHOTO_TODO.md)。中期壳体和面包板的实拍照片、焊接练习照片已补入；还缺中期完整装配/互动视频、期末的真实纸张照片和实物打印照片。

## 说明

- 课程日志和专题页的正文是原创的；版式参考了课程公开日志的组织方式（课程日志 + 中期 + 期末 + 总结）。
- 三维模型、扫描脚本和网站生成脚本均在本仓库中。
- 这是课程作业，不是商业产品；欢迎参考其结构和方法，复用时请注明来源。
