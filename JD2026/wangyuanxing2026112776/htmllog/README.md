# HTMLLog · 从代码到实物：造你所想（2026 秋）

王袁杏（学号 `2026112776`，JD2026 · DIY半导体设备 · 半导体班）的课程个人日志仓库。

纯手写静态 HTML + CSS + 少量原生 JS，**零外部依赖**。当前托管在 Gitee 仓库 `my-project` 的 `htmllog/` 目录（Gitee Pages 已下线，仓库页面只显示源码；克隆或下载到本地后双击 `index.html` 即可看到渲染效果）。
包含 12 个课程模块页（`0.html` – `11.html`）、中期创客项目「会回应的棉花娃娃」的完整记录，以及期末创新项目页面。

---

## 一、先看效果

- 直接双击 `index.html` 用浏览器打开即可（无需服务器、无需联网）。
- 或者在本目录执行 `python -m http.server 8080`，访问 `http://localhost:8080/`。

页面特性：响应式（手机 / 平板 / 电脑）、深色模式切换（右上角月亮按钮，记忆在浏览器本地）、自动生成页内目录并随滚动高亮、图片点击放大灯箱、滚动渐入动画。

---

## 二、目录结构

```
htmllog/
├── index.html          首页：个人名片、12 个模块入口、中期项目展示、期末项目入口
├── 0.html ~ 11.html    12 个模块页，编号与课程示例一致
│   ├── 0  个人简介           ├── 6  嵌入式计算
│   ├── 1  什么是创客         ├── 7  中期创客项目 ★ 已按真实项目写好
│   ├── 2  Git 项目管理       ├── 8  PCB 设计
│   ├── 3  3D 设计            ├── 9  激光切割
│   ├── 4  3D 打印            ├── 10 设计思维
│   └── 5  电子焊接           └── 11 期末创新项目（进行中，待补全）
├── style.css           全站样式（颜色变量在文件开头，改主题很方便）
├── main.js             主题切换 / 移动端导航 / 目录高亮 / 图灯箱 / 滚动显现
├── assets/
│   └── img/            图片目录：当前为 SVG 占位图，替换成真实照片即可
├── .nojekyll           告诉 GitHub Pages 不要用 Jekyll 处理（防止下划线文件被忽略）
├── .gitignore
└── README.md
```

---

## 三、发布到 GitHub Pages（约 3 分钟）

1. 在 GitHub 新建一个**公开（Public）**仓库，例如 `htmllog`（不要勾选 Add README，保持空仓库）。
2. 在本目录打开终端，依次执行：

   ```bash
   git init
   git add .
   git commit -m "init: HTMLLog 课程个人日志"
   git branch -M main
   git remote add origin https://github.com/<你的用户名>/htmllog.git
   git push -u origin main
   ```

3. 进入仓库 **Settings → Pages**：Source 选 **Deploy from a branch**，Branch 选 `main`，目录选 `/(root)`，点击 Save。
4. 等待 1–2 分钟，访问 `https://<你的用户名>.github.io/htmllog/`。之后每次改完内容：

   ```bash
   git add .
   git commit -m "log: 补充模块 08 PCB 设计"
   git push
   ```

5. 把上面的访问链接填进课程通知里的 Git 仓库链接收集表。

> 如果希望放到 `codes2things-people` 这类子路径下，也不需要改任何路径——站内全部是相对链接。

---

## 三-b、Gitee 托管说明（当前使用）

这份日志目前存放在 Gitee 账号 `wangyuanxingcongdaimadaoshiwu` 的 `my-project` 仓库里，位于 `htmllog/` 子目录（与仓库原有文件互不影响），课程要求提交的 Git 仓库链接即：

- 仓库地址：<https://gitee.com/wangyuanxingcongdaimadaoshiwu/my-project>
- 日志目录：<https://gitee.com/wangyuanxingcongdaimadaoshiwu/my-project/tree/master/htmllog>
- 首页文件：<https://gitee.com/wangyuanxingcongdaimadaoshiwu/my-project/blob/master/htmllog/index.html>

**为什么打开链接看到的是代码？** Gitee 仓库页面只展示源码，不会把 HTML 渲染成网页；而 Gitee Pages 静态托管服务已于 2024 年 5 月下线（官方答复「暂无恢复计划」），所以 Gitee 这边无法像课程示例的 `swjtufablab.github.io` 那样直接给出可浏览网址。这套日志零外部依赖，**查看方式**：

1. 在仓库页点进 `htmllog/index.html` 右上角的「克隆/下载」把仓库下载为 ZIP，或 `git clone https://gitee.com/wangyuanxingcongdaimadaoshiwu/my-project.git`；
2. 解压后双击 `htmllog/index.html`（手机/电脑浏览器均可），即可看到完整排版、图片与翻页；
3. 若之后想要一个在线网址，可随时把 `htmllog/` 推到 GitHub 并按其 Pages 功能发布（步骤见上一节「三、发布到 GitHub Pages」）。

之后每次更新日志：

1. 把改好的文件同步进 `my-project` 仓库的 `htmllog/` 目录（本地替换后 `git add htmllog && git commit && git push`，或在 Gitee 网页端「上传文件」覆盖）；
2. 站内全部是相对链接，放在 `htmllog/` 子目录下不用改任何路径。

---

## 四、把模板改成你自己的内容

### 1. 个人信息（只出现一次的地方）

| 位置 | 需要确认的内容 |
| --- | --- |
| `index.html` | 姓名、学号、教学班、进度数字 `8 / 12` 与进度条 `--p: 67%` |
| 每个 `N.html` 的 `<header>` / `<footer>` | `王袁杏 · 2026112776`、`JD2026（半导体）` |
| `0.html` | 专业班级、兴趣方向、邮箱、技能自评 |
| `index.html#about` 与 `#final` | 期末项目名称、GitHub 仓库链接 |

### 2. 待填写内容

全文搜索 **`class="fill"`**（或直接搜 `【`），会高亮出所有还没填的位置：

- **模块 0–6、8–10**：已写好完整知识要点、通用流程与常见问题，只需要把【】里的日期、作品名、工具、参数、个人体会换成你的真实经历；如某段叙述和你实际做的不一样，直接改写或删掉，**内容真实比文采重要**。
- **模块 11（期末项目）**：目前是带引导的框架，Hackathon 结束后按实际过程补齐：团队分工、创意过程、物料清单、制作 timeline、问题与 QA、成果演示、结课思考。

### 3. 替换图片（最重要）

目前 `assets/img/` 里全部是风格统一的 SVG 占位图，**提交前请替换为真实照片/截图**：

| 占位文件 | 建议放什么 | 建议尺寸 |
| --- | --- | --- |
| `avatar.svg` | 个人头像（可保留 SVG 或换成照片） | 600×600 |
| `midterm-team.svg` | 中期团队合照（**通知明确要求**） | 4:3，1600×1200 |
| `midterm-process-1..4.svg` | 方案草图、建模打印、电路接线、联调现场 | 4:3 |
| `midterm-result.svg` | 成果展示：娃娃底座 | 4:3 |
| `midterm-demo-poster.svg` | 演示视频封面 | 16:9，1280×720 |
| `cad-model.svg` / `print-piece.svg` / `solder-work.svg` / `pcb-board.svg` / `laser-piece.svg` | 对应模块作品照 | 4:3 |
| `final-team.svg` / `final-demo.svg` / `final-demo-poster.svg` | 期末团队与成果 | 4:3 / 16:9 |

两种替换方式，任选其一：

- **保留 SVG 文件名**：把照片导出为同名的 `.svg` 是不现实的——更推荐方式 B；
- **推荐**：把照片命名为英文小写（如 `midterm-team.jpg`）放进 `assets/img/`，然后在该页把 `src="assets/img/midterm-team.svg"` 改成 `src="assets/img/midterm-team.jpg"`。图片记得压缩到 300 KB 以内（可用 squoosh.app 等工具）。

> 也可以干脆用同名 `.jpg` 覆盖，但 HTML 里的 `src` 后缀要同步改。**文件名只用英文、数字、连字符**，避免中文和空格（GitHub Pages 对大小写和编码敏感）。

### 4. 替换演示视频

`7.html` 和 `11.html` 底部各有一张视频封面占位图，紧跟着一段注释掉的 `<figure><video>…` 代码。做法：

1. 把视频放到 `assets/video/midterm-demo.mp4`（或 `final-demo.mp4`），大小建议 10 MB 以内；
2. 打开对应 HTML，删掉占位的 `<img src="assets/img/…-demo-poster.svg">` 那个 `<figure>`；
3. 把注释里的 `<figure><video>…` 取消注释（删掉 `<!--` 和 `-->`）；
4. 也可以不改代码，直接把封面图换成视频截图，在 `figcaption` 里放视频链接（B 站 / 腾讯视频等）。

### 5. 状态与进度

- 模块卡片状态：`status--done`（已完成，绿）/ `status--doing`（进行中，琥珀）/ `status--todo`（待更新，灰）。
- 首页进度条：改 `index.html` 中的 `8 / 12` 和 `style="--p: 67%"`（百分比 = 完成数 ÷ 12）。

---

## 五、提交前检查清单（对照课程通知）

- [ ] 仓库为 **Public**，已推送到 Gitee；下载/克隆后双击 `htmllog/index.html` 能正常打开（若另开了 GitHub Pages 亦然）
- [ ] 首页 `index.html` 能进入全部 12 个模块页，上一页 / 下一页跳转正常
- [ ] 所有 `【】` 占位文字都已替换，没有残留的“待填写”
- [ ] **中期创客项目（7.html）** 已包含：团队介绍与分工、**团队合照**、物料清单、**制作过程**、问题与解决、成果演示、协作记录（通知要求：截至提交时应已包括中期创客项目的制作过程；有团队时应记录团队合作过程以及团队照片）
- [ ] 图片全部替换为真实照片，且为英文小写文件名、无裂图
- [ ] 从手机宽度检查一遍，没有横向滚动条、文字没有溢出
- [ ] 提交前用 `git status` 确认没有多余临时文件，提交说明写清楚改了什么
- [ ] 把 Gitee 仓库链接填写到课程飞书收集表

---

## 六、设计说明（可选读）

- 配色：暖纸底 `#f5f1e8` + 松石绿 `#0f4c4a` + 陶橙 `#d95d2a`，深色模式自动适配；所有颜色集中定义在 `style.css` 顶部 `:root` 与 `[data-theme="dark"]`，改几个变量即可整站换肤。
- 字体：全部使用系统字体（中文苹方 / 微软雅黑 / 思源黑体，标题衬线，编号等宽），**不依赖 Google Fonts**，国内打开也很快。
- 可访问性：语义化标签、跳转正文链接、键盘可操作的图片放大（Tab + Enter）、`prefers-reduced-motion` 降级、打印样式。
- 兼容性：现代浏览器（Chrome / Edge / Safari / Firefox）；IE 不支持。

---

*从代码到实物：造你所想 · 2026 秋 · 王袁杏*
