# 从代码到实物 · HTMLLog（Likai）

课程个人学习日志网站。纯手写 HTML / CSS / JavaScript，无框架、无构建依赖、无外部 CDN，
把 `html/` 目录拷到任何静态服务器（或直接双击页面）都能看。

- 入口文件：`html/index.html`（符合课程要求的 `/html/index.html`）
- 根目录的 `index.html` 只是一张自动跳转页，方便直接部署整个仓库
- 课程：JD2026《从代码到实物：DIY 半导体设备》

## 目录结构

```
codes2things-htmllog/
├─ index.html              跳转页（部署在仓库根目录时用）
├─ preview.cmd / preview.ps1   一键本地预览（127.0.0.1:8765）
├─ publish.cmd / publish.ps1   一键生成 + 检查 + 提交 + 推送
├─ html/                   发布目录 ── 交作业交这里
│  ├─ index.html           首页：姓名、12 周网格、中期/期末项目、附录、工具链
│  ├─ about.html           0 · 关于我
│  ├─ maker.html           1 · 什么是创客
│  ├─ git.html             2 · Git 项目管理
│  ├─ 3d-design.html       3 · 3D 设计
│  ├─ 3d-printing.html     4 · 3D 打印
│  ├─ soldering.html       5 · 电子焊接
│  ├─ embedded.html        6 · 嵌入式计算
│  ├─ midterm.html         7 · 中期项目（光控步进电机）
│  ├─ pcb.html             8 · PCB 设计
│  ├─ laser-cutting.html   9 · 激光切割
│  ├─ design-thinking.html 10 · 设计思维
│  ├─ final-project.html   11 · 期末项目（MSL 暴露计时保管箱）
│  ├─ bom.html             附录 · 物料清单
│  ├─ issues.html          附录 · 问题日志
│  ├─ style.css            全站样式（CSS 变量控制主题）
│  ├─ main.js              目录生成、阅读进度、主题切换、代码复制、图片灯箱
│  └─ assets/
│     ├─ covers/           12 张周次封面（SVG，可替换）
│     ├─ img/              项目照片 / 接线图 / 截图
│     └─ favicon.svg
├─ tools/                  源码片段与生成脚本（不参与发布）
│  ├─ base.html            公共头尾模板
│  ├─ pages/               每个页面的正文片段
│  ├─ build.py             组装 → html/
│  ├─ covers.py            生成周次封面 SVG
│  └─ check.py             检查标签闭合 / 死链 / 占位符
└─ README.md
```

## 本地预览

- 双击仓库根目录的 **`preview.cmd`**：会自动起本地服务器并打开浏览器，地址是 `http://127.0.0.1:8765/`；
- 或者手动运行（这台机器没有系统 Python，要用 DSH 自带的）：

```bash
"C:\Users\A\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe" -m http.server 8000 --directory html
```

不用服务器直接双击 `html/index.html` 也能看，只是部分浏览器下相对路径的图片会受限。

## 自己编辑

要改的是 `tools/pages/` 里的“页面源文件”，改完后一键发布。文件对应关系：

| 想改什么 | 文件 |
| --- | --- |
| 首页（姓名、周次卡片、附录入口） | `tools/pages/index.html` |
| 各周记录 | `tools/pages/about.html`、`maker.html`、`git.html`、`3d-design.html`、`3d-printing.html`、`soldering.html`、`embedded.html`、`midterm.html`、`pcb.html`、`laser-cutting.html`、`design-thinking.html` |
| 期末项目 | `tools/pages/final-project.html` |
| 物料清单 / 问题日志 | `tools/pages/bom.html`、`tools/pages/issues.html` |
| 导航栏、页脚、站点名 | `tools/base.html` |
| 样式 / 交互 | `html/style.css`、`html/main.js`（不会被重新生成覆盖） |
| 图片 | `html/assets/img/` |

1. 用记事本或 VS Code 打开对应文件，直接改文字；
2. 双击根目录的 **`publish.cmd`**——它会自动重新生成 `html/`、检查错误、提交并推送到 Gitee，还会问你一句提交说明（直接回车用默认）；
3. 想先看效果，双击 **`preview.cmd`**。

**加一张图**：把图片放进 `html/assets/img/`，在 `tools/pages/` 对应页面的正文里加：

```html
<figure>
  <img src="assets/img/你的图片.jpg" width="1200" height="900" alt="一句话描述" loading="lazy">
  <figcaption><b>图 9</b> 图注</figcaption>
</figure>
```

**注意**：也可以直接改 `html/*.html`，但下次运行 `publish.cmd`（会触发 `build.py`）时，这些改动会被 `tools/pages/` 里的源文件重新生成覆盖。所以长期只改 `tools/pages/` 最稳。

> 脚本里已经写好了这台机器 DSH 自带 Python 的路径；如果换电脑，把 `publish.ps1` / `preview.ps1` 开头的 `$py` 改成你自己的 Python 路径即可。

## 提交到 Gitee

仓库：<https://gitee.com/likaiqqqqqq/sukura>（分支 `master`，站点在 `html/`）。
本机已经配好 SSH 密钥，推送不需要密码。

```bash
cd "D:\deepseek 工作台\_sukura"      # 本地克隆
git pull                              # 开工前先同步
# ……改内容……
git add -A
git commit -m "docs: 补完第 6 周嵌入式计算"
git push
```

## 每周更新流程

每周写完当周内容后做四步，commit 的日期就是真实的提交日期：

```bash
cd "D:\deepseek 工作台\_sukura"
git pull
git add -A
git commit -m "week 06: 嵌入式计算（光控步进电机分步验证）"
git push
```

推送如果卡在认证（这台机器的 Git 偶尔会调到 MSYS 的 ssh），用 Windows 自带的 OpenSSH：

```powershell
$env:GIT_SSH="C:/Windows/System32/OpenSSH/ssh.exe"
git push
```

## 更新记录

| 日期 | 内容 |
| --- | --- |
| 2026-12-13 | 站点搭建：11 周页面、样式与交互；第 6 周嵌入式计算、第 7 周中期项目（光控步进电机） |
| 2026-12-18 | 新增「物料清单」「问题日志」两个附录页；3D 打印周加入打印作品照片；每一周补「独立完成与感受」一节 |
| 2026-12-19 | 中期页加入验收合影与「验收现场」一节，执行件统一叫花形转子 |
| 2026-12-19 | 恢复并完成期末项目页：MSL 暴露计时保管箱，含问题与心情记录、8 张现场照片与验收合影 |
| 2026-12-19 | 物料页改为不含价格的「物料清单」，补上真空泵与聚乙烯小盒子 |
| 2026-12-19 | 中期页补充验收当天‘电机不转’的真实案例（环境光导致阈值失配） |
| 2026-12-19 | 期末页明确项目只做两天，最后一张为第一天的集体照；成品照待补 |
| 2026-12-20 | 期末页加入第二天早上出发去做项目的照片 |
| 2026-12-20 | 期末页加入第二天的面包板、接线照片，以及学校免费三明治（重点标注） |
| 2026-12-20 | 期末页新增「成果演示」视频（约 41 秒，HEVC 转 H.264） |
| 2026-12-20 | 期末页加入 Hackathon 项目设计卡，团队更新为五人分工（付城瑞 / 李楷 / 林昊旻 / 郑少卿 / 武子博） |
| 之后 | 每周更新一次，提交信息以 `week NN:` 开头，日期为真实提交日期 |

## 发布

**方式一：Gitee Pages**

仓库 → 服务 → Gitee Pages → 分支 `master`、目录 `/html` → 启动（可能需要实名认证）。

**方式二：GitHub Pages**

1. 把仓库推到 GitHub；
2. Settings → Pages → Source 选 `Deploy from a branch`，分支 `main` / 目录 `/ (root)`；
3. 访问 `https://<用户名>.github.io/<仓库名>/html/`。

**方式三：并入课程汇总仓库**

把 `html/` 里的全部文件复制到 `codes2things-people/JD2026/<学号>/` 下，
访问 `https://swjtufablab.github.io/codes2things-people/JD2026/<学号>/`。

## 课程要求对照

| PPT 要求 | 对应页面 |
| --- | --- |
| 个人简介 / 关于我 | `about.html` |
| 什么是创客 | `maker.html` |
| Git | `git.html` |
| 3D 设计、3D 打印 | `3d-design.html`、`3d-printing.html` |
| 电子焊接 | `soldering.html` |
| 嵌入式计算 | `embedded.html` |
| 中期创客项目（团队、过程、成果） | `midterm.html` |
| PCB 设计 | `pcb.html` |
| 激光切割（参考站点里的额外板块） | `laser-cutting.html` |
| 设计思维 | `design-thinking.html` |
| 期末创新项目（创意、过程、问题、成果、合影） | `final-project.html` |
| 附录：物料清单（中期 + 期末，含真空泵 / 聚乙烯小盒子） | `bom.html` |
| 附录：问题日志（现象 / 原因 / 解决 / 教训） | `issues.html` |

## 设计说明

- 版式：编辑式排印 + 卡片网格，正文最大 68 字符宽，长文可读；
- 配色：暖纸底 + 墨色字，强调色为松绿（`#0f6b5c`）与铜橙（`#b45a1e`）；
- 交互：无框架，`main.js` 里实现了阅读进度、自动目录与滚动高亮、代码复制、图片灯箱、深浅色切换；
- 无障碍：跳转链接、焦点样式、`prefers-reduced-motion`、图片 `alt`、语义化标签；
- 打印：`@media print` 去掉导航和装饰，正文可直接打印成 PDF。

## 内容说明

内容按 2026 年秋季学期的实际进度整理，图片与数据来自本学期的制作记录。
换图时把文件放进 `html/assets/img/`，替换页面里的 `<img src>` 即可；改 `tools/pages/` 之后记得重跑 `tools/build.py`。
