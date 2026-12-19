# DIY-小智ai聊天机器人

小智 AI 语音助手（ESP32-S3）桌面外壳：CadQuery 参数化建模、SolidWorks 原生装配体、Bambu Studio 3D 打印排盘，以及 HTMLLog 格式的开发总结。

- 在线总结页：`index.html`（部署 Gitee Pages 后即 `https://f-n2h4-b.gitee.io/diy-xiaozhi-ai-chatbot/`）
- 制作：胡锦鹏 · 2026 秋「从代码到实物：DIY半导体设备」

## 页面内容

| 文件 | 说明 |
| --- | --- |
| `index.html` | 开发总结页（HTMLLog 风格）：需求、系统构成、外壳设计、装配、建模流程、打印排盘、踩坑记录 |
| `style.css` | 全站样式 |
| `images/` | 9 张图：3D 预览 5 张、原型/面包板/旧外壳实拍 3 张、Bambu 排盘截图 1 张 |
| `zhixi-enclosure/` | 完整工程（见下） |

## 外壳设计要点

- 外形 **118 × 96 × 62 mm**，壁厚 2.5 mm，内腔 113 × 91 × 57 mm；竖边 R8，顶底 R2。
- 正面开 **24.5 × 13.5 mm** 圆角窗（中心 x=0、z=38）露 0.96″ OLED。
- 顶面开 Ø34 沉台 + 19 个 Ø3 六边形排布格栅孔（孔距 5 mm），装 **69.4 × 31.0 × 16.5 mm** 腔体喇叭。
- 顶面 x=-47、y=-20 开 Ø3 拾音孔（Ø16 内凹圆），给 INMP441 麦克风。
- 右侧开 **26 × 10 mm** 圆角槽（中心 y=1.75、z=26.5）露 ESP32-S3 的两个 USB-C。
- 内部面包板组件（实测 **107.7 × 82.7 × 最大高度 21.7 mm**）用三面围框 + 4 个 Ø7 支撑柱托起（z=11.0 起）。
- 后盖 4 × M3 可拆，带 20 个 Ø3.2 散热孔；共 4 个打印件（body / rear_cover / screen_retainer / speaker_retainer）。
- 螺丝：M2.5 × 2（屏幕压框）、M3 × 2（喇叭压条）、M3 × 4（后盖）。

> 注意：当前按“OLED 固定在前面板、面包板 USB-C 朝右侧”的布局开孔。实拍原型中 OLED 插在面包板上（屏幕朝上）、USB-C 线从面包板短边接出；打印前请先核对并可能需要调整开孔位置（改 `model.py` 顶部参数重新生成即可）。

## 工程结构（`zhixi-enclosure/`）

- `model.py` — CadQuery 参数化建模源码，全部尺寸集中在顶部参数区，运行后生成 `build/*.step`、`build/*.stl`
- `render_vtk.py` — VTK 离屏预览（等轴测 / 前 / 后 / 顶 / 剖面 / 装配参考件）
- `README.md` — 尺寸参数、装配顺序与打印建议
- `zhixi_enclosure_bambu.3mf` — Bambu Studio 排盘项目（Bambu Lab A1 / PLA Basic / 0.20 mm）
- `build/` — 4 个零件的 STL
- `solidworks/` — 4 个 .SLDPRT 与 `zhixi_enclosure.SLDASM`（SolidWorks 2023），以及 STEP→SLDPRT、装配的自动化脚本

## 复现

```bash
pip install cadquery
cd zhixi-enclosure
python model.py          # 生成 build/*.step、build/*.stl
python render_vtk.py     # 生成 build/preview_*.png（需 vtk、trimesh）
```

SolidWorks 2023 中运行 `solidworks/` 下的 `sw_build_parts.ps1`、`sw_build_asm.ps1` 转原生文件；最后用 Bambu Studio 导入 4 个 STL，自动摆放并把 `rear_cover`、`screen_retainer` 绕 X 轴 -90° 放平后另存 3MF。

## 发布到 Gitee Pages

仓库页 → 服务 → Gitee Pages → 分支选 `master`、部署目录选 `/` → 启动/更新。
