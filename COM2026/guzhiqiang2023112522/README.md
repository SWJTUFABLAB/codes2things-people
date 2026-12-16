# 从代码到实物：造你所想 · 个人日志

谷志强 · 软件工程 3 班 · 学号 2023112522

《从代码到实物：造你所想》课程的个人日志网站。记录 2026 年 9 月 9 日到 11 月 25 日共 12 周的实践过程，从 3D 设计、3D 打印、电子焊接到嵌入式计算、PCB 设计与激光切割。

- 仓库地址：<https://gitee.com/zhiqiang-gu/work>
- 网站入口：[index.html](index.html)（开启 Gitee Pages 后可通过 `https://zhiqiang-gu.gitee.io/work/` 访问）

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
| 7 | 2026-10-28 | 中期创客项目 | [7.html](7.html) |
| 8 | 2026-11-04 | PCB 设计 | [8.html](8.html) |
| 9 | 2026-11-11 | 激光切割 | [9.html](9.html) |
| 10 | 2026-11-18 | 设计思维 | [10.html](10.html) |
| 11 | 2026-11-25 | 期末创新项目（内容待补） | [11.html](11.html) |

## 做出来的东西

| 3D 打印戒指 | 一体式手机支架 |
| --- | --- |
| <img src="assets/ring-print.jpg" alt="白色 PLA 3D 打印戒指" width="360"> | <img src="assets/midterm-stand.png" alt="白色 PLA 一体式手机支架" width="360"> |

| 嘉立创EDA 3D 预览 | 声控闪灯板演示 |
| --- | --- |
| <img src="assets/pcb-3d.png" alt="嘉立创EDA 中 PCB 的 3D 预览" width="360"> | <img src="assets/soldering-demo-poster.jpg" alt="声控闪灯板成果演示封面" width="360"> |

声控闪灯板的演示视频见 [5.html](5.html) 的「成果演示」小节，文件为 [assets/soldering-demo.mp4](assets/soldering-demo.mp4)。

## 技术说明

- **纯静态站点**：HTML + CSS + 少量原生 JavaScript，无框架、无构建步骤，可直接双击打开或托管在静态页面上。
- **页面样式**：暖纸色配橙、青双色；卡片与时间线布局；随系统切换深色模式，也可以用右上角按钮手动切换（`localStorage` 记忆）；顶部有阅读进度条；带打印样式与移动端适配。
- **无障碍**：`skip-link`、语义化标签、图片 `alt`、导航 `aria-label`，主题按钮有动态 `aria-label`。
- **配图**：作品实拍与嘉立创EDA 截图 + 内联 SVG 示意图（戒指尺寸、切片、声控灯板、激光切割件等），不依赖外部图片。
- **视频**：`assets/soldering-demo.mp4` 为 720p H.264/AAC（约 1.7 MB），带封面图，`preload="metadata"`，不自动播放。

## 本地查看

直接双击 `index.html` 即可打开。

如果想用本地服务器：

```bash
python -m http.server 8000
# 然后访问 http://localhost:8000/
```

## 目录结构

```text
.
├── index.html                  # 首页：12 周日志、作品、工具清单
├── 0.html ~ 11.html            # 每周日志页面
├── assets/
│   ├── style.css               # 全站样式
│   ├── app.js                  # 主题切换与阅读进度
│   ├── favicon.svg             # 站点图标
│   ├── ring-print.jpg          # 3D 打印戒指实拍
│   ├── midterm-stand.png       # 中期手机支架实拍
│   ├── pcb-3d.png              # 嘉立创EDA 3D 预览截图
│   ├── soldering-demo.mp4      # 电子焊接成果演示
│   └── soldering-demo-poster.jpg
└── .gitignore
```

## 说明

- `index.html`、`0.html`–`11.html` 与 `assets/` 需保持在同一目录，子页面的样式、图片和视频都使用相对路径。
- 第 11 周「期末创新项目」目前只保留日期与字段，内容待完成后补充。
- 视频由 1080p 原片转码为 720p 以便网页加载；图片也按网页需要做了缩放和压缩。
- 页面中的作品照片、PCB 截图和焊接演示视频均由作者本人提供。
