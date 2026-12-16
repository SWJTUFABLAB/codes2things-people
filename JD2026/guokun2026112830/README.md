# 从代码到实物 · 个人 HtmlLog

西南交通大学 2026 秋「从代码到实物」课程的个人开发日志站点。

- 中期项目：ESP32 三轴舵机机械臂
- 期末项目：半导体晶圆传输机械臂（WaferHand）+ AI 视觉检测

## 站点结构

```
.
├── index.html      首页：个人简介、两个项目入口、时间线
├── midterm.html    中期开发日志（方案对比、打印翻车、接线排查、固件）
├── final.html      期末项目设计卡 + 开发日志
├── style.css       全站样式（暗色技术风，响应式）
└── assets/         图片资源（按项目分子目录）
```

## 本地预览

直接双击 `index.html`，或在目录里执行：

```bash
python -m http.server 8080
```

然后访问 `http://localhost:8080`。

## 部署到 GitHub Pages

1. 在 GitHub 新建仓库，名字建议 `codes2things`，公开（Public）。
2. 在本目录执行：

```bash
git init
git add .
git commit -m "init: HtmlLog site"
git branch -M main
git remote add origin https://github.com/Azathothex/codes2things.git
git push -u origin main
```

3. 仓库 `Settings → Pages`：
   - Source 选 `Deploy from a branch`
   - Branch 选 `main`，目录选 `/ (root)`
   - 保存后等待 1~2 分钟

4. 访问地址：

```
https://azathothex.github.io/codes2things/
```

## 如何更新日志

在 `midterm.html` 或 `final.html` 的「开发记录」里，复制一段：

```html
<div class="entry">
  <div class="date">2026-12-16 · 装配</div>
  <h3>标题</h3>
  <p>做了什么、遇到什么问题、怎么解决。</p>
  <div class="ph">照片位：说明</div>
</div>
```

把 `.ph` 占位换成图片：

```html
<img src="assets/midterm/base-assembly.jpg" alt="底座装配" style="width:100%;border-radius:12px">
```

图片建议压缩到 300KB 以内，命名用小写英文和连字符。

## 内容原则

- 记录真实过程：失败、返工、误判都保留，这比只放成功结果更有价值
- 每篇包含：日期、目标、做法、现象、结论
- 关键技术点写清楚“为什么”，而不是只写“做了什么”
