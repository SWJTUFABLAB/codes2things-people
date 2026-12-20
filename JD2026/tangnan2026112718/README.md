# 创客课程作品页 · 唐楠

大功率半导体科学与工程 1 班 · 西南交通大学

## 怎么看这个页面

下载或克隆仓库后，双击根目录的 `index.html` 即可打开——不需要联网，也没有任何外部依赖。

## 内容

这是创客（Maker）课程的个人作品页：记录每次动手的过程、中期项目「能远程按开关的机械小手」，
以及期末小组项目「OLED 天气时钟」（ESP-01S 联网对时 + 心知天气 + SSD1306 显示）。

- 页面首页：`index.html`
- 源码仓库：<https://gitee.com/swjtu191039/semiconductor-project-swjtu.tn>

## 目录结构

```
index.html                  页面本体（所有文字内容都在这里）
assets/
  css/style.css             样式
  js/content.js             图集与视频的数据（新增照片改这里）
  js/main.js                交互：筛选、灯箱、代码块、滚动动效
  img/                      网页实际使用的图片（已压缩，长边 1600px）
  img/final/                期末项目（OLED 天气时钟）实拍照片
  img/thumbs/               图集缩略图（长边 700px）
  originals/                原始大图，留档用，网页不引用
code/
  fusion360_motor_arm.py    Fusion 360 参数化建模脚本（底座 + 摆臂）
logs/                       每次动手后的原始工作日志
docs/                       个人介绍、中期项目简介等原始文本
```

## 以后怎么加内容

**新增一个章节**：分两步。
1. 在「课程记录」目录里找到对应编号的卡片，把 `<div class="chapter-card" data-state="pending">`
   改成 `<a class="chapter-card reveal" href="#ch-xx" data-state="done">`，状态文字改成「已记录」。
2. 在「章节记录」里复制一个 `<article class="chapter-block reveal" id="ch-xx">` 块，改编号、
   标题和正文；右边的图换成自己的照片即可。
   原始文本同时放进 `logs/` 或 `docs/`，两处保持一致。

**加一张照片**：
1. 把图片放到 `assets/img/`，长边压到 1600px 左右；再复制一张长边 700px 的到 `assets/img/thumbs/`。
2. 打开 `assets/js/content.js`，在 `photos` 数组里加一条：

```js
{
  id: "midterm-4",
  cat: "中期项目",                     // 分类：中期项目 / 3D 打印 / PCB 设计 / 焊接
  caption: "一句话说明这张照片拍的是什么",
  thumb: "./assets/img/thumbs/midterm-4.jpg",
  src: "./assets/img/midterm-4.jpg"
}
```

**加一个视频**：视频不要放进仓库（体积太大）。先传到视频平台，拿到嵌入地址，
再改 `content.js` 里的 `videos`，把 `embed` 填成 iframe 的 `src`（bilibili 用
`//player.bilibili.com/player.html?bvid=xxx` 这种形式），`note` 改成发布平台或日期即可。

**改期数、改目标等状态文字**：都在 `index.html` 顶部的「项目状态」卡片里。

## 本地预览

直接双击 `index.html` 就能看，但代码块和灯箱效果最好用本地服务打开：

```
python -m http.server 8000
```

然后浏览器访问 <http://localhost:8000>。

## 关于素材体积

原始照片合计约 16MB（含几张 3–5MB 的手机原图），直接放网页会让手机打开很慢。
网页用的是压缩版（`assets/img/`），原始文件保留在 `assets/originals/` 不参与加载。

## 许可

MIT，见 `LICENSE`。