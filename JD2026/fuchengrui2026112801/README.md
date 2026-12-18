# 付城瑞 · 个人日志站（JD2026）

「从代码到实物：DIY 半导体设备」课程个人日志（HTMLLog），2026 秋季学期。

- 入口：`index.html`
- 兼容入口：`html/index.html`（课程要求的 `/html/index.html`，自动跳转到首页）
- 目录约定：`JD2026/fuchengrui2026112801/`（放进课程汇总仓库时）

同一份内容有两种用法：

1. **独立仓库**（个人 Gitee 仓库，根目录即站点）：直接推根目录；
2. **课程汇总仓库**：整个文件夹放进 `codes2things-people/JD2026/`，线上地址
   <https://swjtufablab.github.io/codes2things-people/JD2026/fuchengrui2026112801/>。

## 结构

```
├─ index.html             课程目录（14 节卡片）
├─ 00-about.html             关于我
├─ 01-what-is-maker.html     什么是创客
├─ 02-git.html               Git 与版本管理
├─ 03-3d-design.html         3D 设计
├─ 04-3d-printing.html       3D 打印
├─ 05-soldering.html         电子焊接
├─ 06-embedded-computing.html 嵌入式计算
├─ 07-midterm-project.html   中期创客项目（光控风扇）
├─ 08-esp32.html             ESP32 入门
├─ 09-learn-embedded.html    学习嵌入式
├─ 10-pcb-design.html        PCB 设计
├─ 11-design-thinking.html   设计思维
├─ 12-final-project.html     期末创新项目
├─ 13-ending.html            写在最后
├─ style.css              单文件样式（浅色/深色/打印/移动端）
└─ html/index.html        入口跳转
```

## 特点

- 纯静态：只有 HTML + 1 个 CSS，无 JavaScript、无外部字体、无 CDN，断网可打开。
- 响应式：桌面双栏目录、手机单栏；手机端表格自动转成竖向卡片，不横向滚动。
- 深色模式跟随系统；打印时自动去掉导航。
- 所有链接均为相对路径，整个目录可以随意搬动或改名。

## 本地预览

直接双击 `index.html`；或用任意静态服务器：

```bash
python -m http.server 8000
# 浏览器打开 http://127.0.0.1:8000/
```

## 更新

```bash
git add -A
git commit -m "docs: 完成第 N 节"
git push
```

（Gitee Pages 服务已停用，无法生成 `.gitee.io` 网址；需要在线预览请走课程汇总仓库的 GitHub Pages。）
GitHub Pages：Settings → Pages，分支 `main`、目录 `/(root)`，约 1 分钟生效。
