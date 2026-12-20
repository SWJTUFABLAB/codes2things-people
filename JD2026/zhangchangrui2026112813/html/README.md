# 从代码到实物 · 个人课程日志（HTMLLog）

张长瑞 · 集成电路科学与工程 · 2026 年秋季学期

这是「从代码到实物：造你所想」课程的个人日志网站，按课程要求组织为
**首页 + 12 条日志（0.html – 11.html）**。全部是静态文件，没有构建步骤，
不依赖任何外部字体、CDN 或框架。

## 目录结构

```
htmllog/
├── index.html          首页：Hero、12 篇目录、作品一览、关于、提交说明
├── 0.html … 11.html    12 篇日志
├── assets/
│   ├── css/site.css    全站样式（约 1000 行，含响应式与打印样式）
│   ├── js/site.js      阅读进度条、滚动出现、图片灯箱、← → 翻页
│   ├── img/            实物照片与软件截图
│   └── video/          演示视频（flower-demo.mp4）
└── README.md
```

日志编号与课程环节对应：

| 页 | 主题 | 页 | 主题 |
|---|---|---|---|
| 0 | 个人简介 | 6 | 嵌入式计算 |
| 1 | 什么是创客 | 7 | 中期创客项目 |
| 2 | Git 项目管理 | 8 | PCB 设计 |
| 3 | 3D 设计 | 9 | 激光切割 |
| 4 | 3D 打印 | 10 | 设计思维 |
| 5 | 电子焊接 | 11 | 期末创新项目 |

## 与课程 PPT 要求的对照

| 要求（02 Git 及日志网站任务） | 满足位置 |
|---|---|
| 入口文件必须是 `/html/index.html` | 整站，部署时放进仓库 `html/` 目录 |
| 每人一个 Gitee 仓库，提交链接 | 首页「关于」与页脚都有仓库链接 |
| 板块：个人简介 / 关于我 | `index.html#about` + `0.html` |
| 什么是创客 | `1.html` |
| Git | `2.html` |
| 3D 设计、3D 打印 | `3.html`、`4.html` |
| 电子焊接 | `5.html` |
| 嵌入式计算 | `6.html` |
| 中期创客项目（团队介绍、制作过程、成果演示） | `7.html`：02 团队 / 03–07 过程 / 08 成果演示 |
| PCB 设计 | `8.html` |
| 设计思维 | `10.html` |
| 期末创新项目（创意、制作过程、效果、演示视频） | `11.html`：选题 / 头脑风暴 / 团队分工 / 时间轴 / 组员工作记录 / 3D 建模 / 原理 / 硬件清单 / 核心代码 / 路演大表 / 失败记录 / 心情经历 / 待补 |
| 每一次课一个链接 | 首页 12 张目录卡片，按 0–11 顺序排列 |
| 图片、文本、视频、图纸、代码 | 图片与表格多篇；代码见 `2.html`；视频见 `7.html` 第 08 节 |
| 其它（建议与思考） | `index.html#notes`「写在最后：三条建议」 |

## 待补清单

- `7.html` 第 08 节「成果演示」：已嵌入 `assets/video/flower-demo.mp4`（约 10 秒），如需外链可换成 B 站嵌入
- `11.html`：雏形机照片、完整实物照片、失败记录的「地点」、逐人贡献明细、成段的个人反思——原文档留空，标注待补；团队合照、设计日志时间轴、按分工表整理的个人贡献与反思已补

把视频放进 `assets/video/` 即可；外链视频建议用 B 站嵌入。

## 本地预览

直接双击 `index.html` 即可。也可以起一个本地服务（推荐，路径行为与线上一致）：

```bash
python -m http.server 8000
# 打开 http://localhost:8000/
```

## 部署到 Gitee Pages

1. 把本目录里的**所有文件和文件夹**复制到作业仓库的 `html/` 目录；
2. 提交并推送：

   ```bash
   git add html
   git commit -m "html: 重做个人日志站点"
   git push origin html
   ```

3. 仓库主页 → 服务 → Gitee Pages → 部署分支选 `html`，部署目录选 `/`（或 `/html`，
   取决于你把站点放在仓库根目录还是 `html/` 子目录）；
4. 手机上再打开一次，检查图片、上一篇 / 下一篇、目录锚点。

GitHub Pages 同理：Settings → Pages → Branch 选分支、目录选 `/ (root)`。

## 修改内容

- **改文字**：每篇日志都是普通 HTML，正文在 `<article class="article">` 里，
  小节标题形如 `<h2><span class="h-no">01</span>标题</h2>`。
- **换图片**：把图片放进 `assets/img/`，在正文里用

  ```html
  <figure class="fig">
    <img src="assets/img/xxx.jpg" alt="一句话描述图片内容" loading="lazy">
    <figcaption><span class="n">图 01</span>图注。</figcaption>
  </figure>
  ```

- **改颜色 / 字号 / 间距**：全部集中在 `assets/css/site.css` 开头的 `:root` 变量里
  （`--paper` 纸色、`--ink` 墨色、`--accent` 朱红、`--read` 正文宽度）。
- **新增一篇日志**：复制任一 `*.html`，改标题与正文，并同步修改所有页面里的
  `.pager` 翻页链接和首页目录卡片。

## 图片说明

`assets/img/` 中的照片来自本人拍摄与软件截图（原图见 Gitee 仓库 `html/` 分支）。
`vase-cad.png`、`pcb-1.png`、`pcb-2.png`、`badge-3l.png`、`badge-4l.png` 为软件界面
与 DXF 预览截图；`flower.jpg` 是中期项目「寻光小花」的实物照片；
`work-heart.jpg`、`work-flower.jpg` 为首页作品缩略图，由原图裁剪得到。

## 交互与兼容

- 键盘：`←` / `→` 切换上下篇；灯箱内 `←` / `→` 切换图片，`Esc` 关闭。
- 关闭 JavaScript 时正文、图片、翻页链接依然完整可用（只有灯箱和滚动动画失效）。
- 支持 `prefers-reduced-motion`，并提供打印样式（隐藏导航与翻页）。
