# 造物手记 / A Maker's Grimoire

王梓睿的创客学习日志。十次课，十个切口：从 Git 的一次提交、3D 打印的第一层、焊锡的一点点用量，到一台还没转起来的自水平云台。

- **站点入口：** [`html/index.html`](html/index.html)
- **Git 仓库：** <https://gitee.com/wang-ziruiguoguo/maker-log>
- **本地预览：** 下载或克隆仓库后，直接用浏览器打开 `html/index.html`（仓库根目录的 `index.html` 会自动跳转）
- **关于 Gitee Pages：** Gitee Pages 当前没有对普通个人账号开放入口，所以这个项目以 Gitee 仓库的形式提交；如果之后 Pages 恢复，仓库根目录已经准备好跳转页
- **课程要求：** 入口文件为 `/html/index.html`，页面与代码均在本仓库中

## 页面结构

```text
maker-log/
├── index.html                  # 根路径跳转，方便 Gitee Pages / 本地打开
├── html/
│   ├── index.html              # 首页：关于、爱好、课程索引、写在最后
│   ├── lessons/
│   │   ├── 01-about.html
│   │   ├── 02-what-is-a-maker.html
│   │   ├── 03-git.html
│   │   ├── 04-3d-printing.html
│   │   ├── 05-soldering.html
│   │   ├── 06-embedded.html
│   │   ├── 07-midterm.html
│   │   ├── 08-pcb-design.html
│   │   ├── 09-design-thinking.html
│   │   └── 10-final-project.html
│   ├── css/main.css
│   ├── js/main.js
│   └── assets/
│       ├── fonts/              # 本地字体文件（SIL OFL）
│       ├── img/
│       ├── docs/
│       └── video/
├── CREDITS.md
└── README.md
```

## 如何更新

站点是纯静态 HTML，不需要构建。直接修改 `html/` 下的文件，然后把改动提交到 Gitee 即可。

```bash
git clone https://gitee.com/wang-ziruiguoguo/maker-log.git
cd maker-log

# 修改页面后
git status
git add html/
git commit -m "docs: 补上期末项目的进展"
git push
```

常用的提交信息：

- `docs: 更新期末项目记录`
- `assets: 补充一张过程照片`
- `fix: 修正课程页面里的链接`
- `style: 调整移动端排版`

## 视觉

暖纸、墨色、深夜蓝与黄铜金。星图、炼金圆环和机械仪器是这一版隐藏的语气：每篇课程页的页首和正文纸面里也叠了同一套星盘与星图，但每个页面仍保留原来的阅读节奏。把魔法当成科学还没被解释的那一部分，但每一步仍要回到动手、测量和记录。

## 当前状态

- 嵌入式计算（06）：课堂内容以 ESP32 基础为主——Arduino IDE、Blink、GPIO 和串口；中期云台作为后续应用链接到 07。
- 中期项目（07）：结构、固件和文档已完成到可记录的程度；电机尚未转起来，问题仍在驱动 / 接线侧排查。
- 期末项目（10）：VacDry 迷你真空除湿干燥机，团队「就是干」（王梓睿、胡林、黎和金、李熙喆）；页面整理了设计卡、原理、搭建照片、团队合影、20 秒热熔胶固定底座的现场视频与可下载的制作手册。
- 其它附录：首页末尾的「写在最后」，记录关于失败、AI 和课程的一点想法。

## 关于 AI

课程没有限制 AI 的使用。这个站点在页面结构、样式、交互和部分文字整理上使用了 AI 辅助；3D 设计和中期云台的结构迭代也使用了 AI 辅助。页面里的项目照片、视频和过程资料来自本人或团队；期末项目页面依据「就是干」小组提供的设计卡、照片、视频与制作手册整理。爱好板块引用的海报、新闻照片与钢琴照片已在 [CREDITS.md](CREDITS.md) 中列明来源。

## 字体与素材

- 字体：Instrument Serif、Space Grotesk、DM Mono，均为 SIL Open Font License，许可证文本在 `html/assets/fonts/` 下。
- 图片来源：本人的课程照片、三维模型截图、项目过程图（云台装配图、接线图和打印件图由项目过程生成）、VacDry 小组的 Hackathon 设计卡、现场照片与团队合影；另有爱好板块的外部图片——电影海报（TMDb / Cinemeta）、比赛照片（Xinhua）、钢琴照片（Unsplash）。
- 文档：VacDry 制作手册（DOCX）随项目一起放在 `html/assets/docs/` 下。
- 星图背景与炼金圆环为本仓库原创 SVG。
- 更详细的署名与授权说明见 [CREDITS.md](CREDITS.md)。
