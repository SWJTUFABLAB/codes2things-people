# HTML 日志 · 填写说明

入口文件：`html/index.html`（仓库根目录的 `index.html` 只负责跳转到这里）。
老师的要求：Gitee 托管、入口为 `/html/index.html`、日常用 Git 更新、板块覆盖老师列出的 12 项（编号 00–11）、中期与期末项目要写分工说明（个人项目写明独立完成）/ 制作过程 / 成果演示。

## 1. 文件对应关系

| 文件 | 板块 | 大致周次 | 建议放什么 |
| --- | --- | --- | --- |
| `html/index.html` | 首页 | — | 一句话简介、12 个板块入口、最近更新 |
| `html/profile.html` | 00 个人简介 | 第 1 周起 | 自我介绍、照片、学期目标、常用工具 |
| `html/maker.html` | 01 什么是创客 | 第 1 周 | 课堂笔记、案例、我的理解 |
| `html/git.html` | 02 Git项目管理 | 第 1 周起 | 建仓过程、常用命令、踩坑记录 |
| `html/3d-design.html` | 03 3D设计 | 第 2 周 | 模型截图、草图约束、关键尺寸 |
| `html/3d-printing.html` | 04 3D打印 | 第 3 周 | 切片预览、打印参数、实物与后处理 |
| `html/soldering.html` | 05 电子焊接 | 第 4 周 | 焊接练习板照片、焊点判断、问题与处理 |
| `html/embedded.html` | 06 嵌入式计算 | 第 5–6 周 | 实验表、核心代码、串口截图、调试记录 |
| `html/midterm.html` | 07 中期创客项目 | 第 7–8 周 | 自动循环舵机夹持器：项目概览、分工、物料清单、制作过程、**成果演示** |
| `html/pcb.html` | 08 PCB设计 | 第 9 周 | 原理图、布局布线、DRC、打样与实物 |
| `html/laser.html` | 09 激光切割 | 第 10 周 | 课堂要点、参数关系、安全规范、演示视频观察 |
| `html/design-thinking.html` | 10 设计思维 | 第 11 周 | 五步法表、案例笔记 |
| `html/final.html` | 11 期末创新项目 | 第 12–13 周 | 项目介绍、分工、制作过程、成果演示、交付清单 |
| `html/_template.html` | 模板页 | — | 新建板块时复制它，不要直接改它 |
| `html/assets/style.css` | 样式 | — | 配色、排版、组件都在这里 |
| `html/assets/app.js` | 交互 | — | 导航高亮、阅读进度、图片灯箱、代码复制 |
| `html/assets/img/` | 图片 | — | 按板块分子目录，详见第 5 节 |

编号 00–11 对应老师给出的板块顺序：00 是个人简介，01 是创客，02 是 Git，03/04 是拆开的 3D 设计与 3D 打印，09 是激光切割，11 是期末项目。

## 2. 本地预览

- 直接双击 `html/index.html` 即可浏览，不需要安装任何东西。
- 想更接近线上效果，在仓库根目录执行（任选其一）：
  - `npx serve .` → 打开 `http://localhost:3000/html/index.html`
  - `python -m http.server 8000` → 打开 `http://localhost:8000/html/index.html`

## 3. 每周怎么加一条记录

打开对应板块页，找到 `<h2>记录</h2>`，复制一整个 `<article class="entry">` 块，改这三处即可：

```html
<article class="entry">
  <div class="entry-meta">
    <span class="week">第 03 周</span>          <!-- 改周次 -->
    <span>2026-09-25</span>                    <!-- 改日期 -->
    <span class="tag">SolidWorks</span>         <!-- 改标签，可多个 -->
  </div>
  <h3>这次练习的一句话标题</h3>
  <div class="entry-body">
    <p>这次做了什么、为什么这样做。</p>
    <!-- 图片、代码、表格、问题与解决，按需保留 -->
  </div>
</article>
```

已经准备好的组件（直接复制标签即可）：

- 图片：`<div class="figs"><figure class="shot">…</figure></div>`，单张用 `figs figs--single`
- 问题 / 解决：`callout callout--issue`、`callout callout--fix`，补充说明用 `callout callout--note`
- 表格：`<div class="table-wrap"><table>…</table></div>`
- 代码：`<pre class="code" data-lang="cpp"><code>…</code></pre>`
- 视频占位：`<div class="video-slot">…</div>`，换成 `<video class="demo-video" controls>` 即可
- 待填写占位：`<span class="fill">【写什么】</span>`，写完后整段替换掉

## 4. 想新增一个板块（例如木工制作）

1. 复制 `html/_template.html` → `html/woodworking.html`，改 `<title>`、`kicker`、`h1`、`headnum` 和正文。
2. 在 **12 个板块页 + `_template.html`** 的侧边栏里各加一行（导航是静态 HTML，没有自动生成，共 13 处要同步）：

```html
<li><a href="woodworking.html"><span class="num">12</span><span>木工制作</span></a></li>
```

3. 在 `html/index.html` 的 `.modules` 里复制一张卡片，改编号、标题、说明和状态；如果新板块要放图，再建 `html/assets/img/woodworking/`。

## 5. 图片、视频与文件

| 内容 | 放在哪里 | 命名示例 |
| --- | --- | --- |
| 个人照片 | `html/assets/img/profile/` | `portrait.jpg` |
| 3D 设计 | `html/assets/img/3d-design/` | `model-front.png`、`sketch.png` |
| 3D 打印 | `html/assets/img/3d-printing/` | `slice-preview.png`、`print-result.jpg` |
| 焊接 | `html/assets/img/soldering/` | `board-front.jpg` |
| 嵌入式 | `html/assets/img/embedded/` | `wiring.jpg`、`serial.png` |
| 中期项目 | `html/assets/img/midterm/` | `team.jpg`、`process-01.jpg`、`demo.mp4` |
| PCB | `html/assets/img/pcb/` | `schematic.png`、`pcb-layout.png` |
| 激光切割 | `html/assets/img/laser/` | `vector.svg`、`cut-result.jpg` |
| 设计思维 | `html/assets/img/design-thinking/` | `persona.jpg`、`prototype.jpg` |
| 期末项目 | `html/assets/img/final/` | `team.jpg`、`demo.mp4` |

- 页面里只写相对路径：`assets/img/3d-design/model-front.png`，不要用 `C:\...` 这种本机绝对路径。
- 图片先压到长边 1600px 以内、单张 500KB 左右；视频超过 20MB 建议传到 B 站 / 网盘再在页面里放链接。
- 每张图都写 `alt` 和 `figcaption`，既是给老师看的说明，也是断图时的兜底。
- `html/assets/img/_placeholder.svg` 是占位图，替换真实图片后就不会再显示。

## 6. 部署到 Gitee Pages

1. 提交并推送：`git add .` → `git commit -m "week03: ..."` → `git push`。
2. 打开 Gitee 仓库 → 服务 → Gitee Pages → 部署分支选 `master` → 启动（首次需要实名认证）。
3. 访问地址形如 `https://xs_star.gitee.io/from-code-to-reality/html/index.html`。
4. 根目录 `index.html` 会自动跳到 `html/index.html`，所以直接访问站点根地址也可以。
5. Gitee Pages 推送后不会自动重建，页面没更新时回到 Pages 页面点一次「更新」。

课程提交节点：**12 月 14 日前**把仓库链接交到课程平台，之后仍可继续更新；提交时应已包含中期创客项目的制作过程。

## 7. 每周的节奏

```bash
# 在仓库根目录
git status                     # 看看改了哪些文件
git add html/                  # 只暂存日志相关改动
git commit -m "week05: 补充焊接记录与照片"
git push
```

提交信息建议：`week<周次>: 这次改了什么`，方便以后回看。

## 8. 提交前检查

- [ ] 每个板块页的「待填写」占位都已替换成真实内容
- [ ] 中期 / 期末项目页有分工说明（个人项目写明独立完成）、制作过程照片、成果演示
- [ ] 所有图片能正常显示，没有断链和本机绝对路径
- [ ] 手机宽度（约 375px）下导航和表格不错位
- [ ] 图片已压缩，没有把 `node_modules`、构建产物、超大视频提交进仓库
- [ ] `html/index.html` 能从仓库根路径正常打开

## 9. 关于仓库里的 `mid/`

`mid/` 是中期项目的原始素材（建模、固件、报告、截图等），目前未被 Git 跟踪。整理日志时把需要展示的图片**复制**到 `html/assets/img/midterm/` 再引用，不要直接移动或删除原始文件；提交前确认这些素材体积是否适合进仓库。

## 10. 怎么改（配色、字体、间距与内容）

样式和交互都在两个文件里，改之前先把 `html/` 复制一份备份，改坏了能还原：

- `html/assets/style.css`：配色、字号、间距、所有组件
- `html/assets/app.js`：导航高亮、阅读进度、图片灯箱、代码复制

### 10.1 改颜色

打开 `style.css` 最上面的 `:root`，只改变量就能全站生效，不要逐个去改具体色值：

```css
:root {
  --paper: #f2f3ee;      /* 页面底色 */
  --panel: #fcfcfa;      /* 卡片底色 */
  --ink: #15181b;        /* 正文颜色 */
  --muted: #737c85;      /* 次要文字 */
  --line: #dcded6;       /* 细线、边框 */
  --accent: #b3420f;     /* 主强调色：标签、问题框 */
  --accent-soft: #f4e3d9;/* 主强调色的浅底 */
  --teal: #0f5d51;       /* 次强调色：解决框、通过状态 */
}
```

- 换主色：改 `--accent`，再把 `--accent-soft` 调成同色系的浅色。
- 想整体变暗：改 `--paper`、`--panel`、`--panel-2`，同时把 `--ink` 调浅，否则字会看不清。

### 10.2 改字体与字号

```css
:root {
  --font-sans: "Inter", "Segoe UI", "PingFang SC", "Microsoft YaHei", sans-serif;
  --font-mono: "JetBrains Mono", Consolas, monospace;
}
body { font-size: 15px; line-height: 1.7; }   /* 全站正文 */
```

- 中文优先用系统字体，别引入体积大的字体文件；想换字体就把目标字体名放到列表最前面。
- 正文大小只改 `body` 的 `font-size`；标题在 `.hero h1`、`.pagehead h1`、`.entry h3` 里单独设。

### 10.3 改间距与宽度

```css
:root { --maxw: 1180px; }   /* 内容最大宽度 */
.block { margin: ...; }     /* 每个区块之间 */
.entry { padding: ...; }    /* 每条记录之间 */
.figs { gap: 14px; }        /* 并排图片之间的缝 */
```

- 太挤就加大 `.block`、`.entry` 的 `margin` / `padding`，太松就反过来。
- 手机端的样式在文件末尾的 `@media (max-width: ...)` 里，改完把浏览器窗口缩到约 390px 看一眼。

### 10.4 加图片、视频、代码

| 想加什么 | 怎么写 |
| --- | --- |
| 图片 | 文件放进 `html/assets/img/<板块>/`（小写、短横线命名，长边 1600px 内），再写 `<figure class="shot"><img src="assets/img/<板块>/xxx.jpg" alt="说明" loading="lazy"><figcaption>图 1 · 说明</figcaption></figure>` |
| 竖版照片 | 在 `figure` 上加 `shot--tall`，按 3:4 显示，不裁掉内容 |
| 截图 / 方图 | 加 `shot--raw`，按原比例完整显示，不会被裁成 16:9 |
| 多图并排 | 外面套 `<div class="figs">`；只有一张时用 `<div class="figs figs--single">` |
| 视频 | mp4 放进同一目录，写 `<figure class="shot"><video controls preload="metadata"><source src="assets/img/.../demo.mp4" type="video/mp4"></video><figcaption>视频 1 · 说明</figcaption></figure>`；超过 20MB 先传 B 站再放链接 |
| 代码 | `<pre class="code" data-lang="cpp"><code>…</code></pre>`，`data-lang` 只影响右上角的语言角标 |

`<code>` 里的 `<`、`>` 要写成 `&lt;`、`&gt;`，否则会被浏览器当成标签解析掉。

### 10.5 加一周记录 / 新板块

- 加记录：复制一整个 `<article class="entry">`，改 `.entry-meta` 里的周次、日期、标签，再改 `h3` 和正文。
- 加板块：见第 4 节，记得 13 处导航要同步。
- 内容还没想好就先写 `<span class="fill">【待补】</span>`，页面上会显示成带虚线的重点，写完再替换。

### 10.6 本地预览与检查

```bash
npx serve .          # 打开 http://localhost:3000/html/index.html
```

- 改完按 F12，用元素检查工具点一下想改的地方，就能看到对应的选择器，回 `style.css` 搜同一个名字。
- 上传前至少看三样：图片是否全部显示、手机宽度（约 390px）有没有横向滚动条、控制台有没有 404。
