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
├─ html/                   发布目录 ── 交作业交这里
│  ├─ index.html           首页：姓名、11 周网格、中期项目、附录、工具链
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
│  ├─ bom.html             附录 · 物料与成本
│  ├─ issues.html          附录 · 问题日志
│  ├─ style.css            全站样式（CSS 变量控制主题）
│  ├─ main.js              目录生成、阅读进度、主题切换、代码复制、图片灯箱
│  └─ assets/
│     ├─ covers/           11 张周次封面（SVG，可替换）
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

```bash
# 在仓库根目录执行
python -m http.server 8000 --directory html
# 浏览器打开 http://localhost:8000/
```

不用服务器直接双击 `html/index.html` 也能看，只是相对路径的图片在部分浏览器下可能被限制。

## 修改内容

正文都在 `tools/pages/` 里，一个文件对应一页：

```bash
python tools/build.py     # 重新生成 html/
python tools/check.py     # 检查标签、链接、残留占位符
```

也可以直接改 `html/*.html`，但下次运行 `build.py` 会被覆盖。
只改 `html/` 里的 `style.css`、`main.js`、`assets/` 不受影响。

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
| 2026-12-18 | 新增「物料与成本」「问题日志」两个附录页；3D 打印周加入打印作品照片；每一周补「独立完成与感受」一节 |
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
| 附录：物料清单与成本 | `bom.html` |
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
