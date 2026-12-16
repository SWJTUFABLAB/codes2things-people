# 用 HTML 做一个汇报视频（独立方案，可直接转发）

> 不装剪映、不做 PPT：**一个 HTML 文件 = 一部视频**，浏览器全屏播放，OBS 录屏即成片。
> 适合：汇报/答辩/课程作业的 3~6 分钟讲解视频，需要大量排版、动效、数据展示的场合。
> 本文档独立可用，和任何具体项目无关。

---

## 一、为什么选这条路

| 对比 | PPT 导出视频 | 剪映剪辑 | **HTML + 录屏** |
|---|---|---|---|
| 改一个字要多久 | 重排版再导出 | 拖时间轴 | 改代码一个数字，刷新即见 |
| 节奏调整 | 逐页改 | 逐个关键帧拖 | **改 `TOTAL` 一个数，全片自动等比** |
| 有没有素材依赖 | 模板库 | 素材库 | **零素材**：图形 Canvas 画、音效振荡器合成 |
| 能不能让 AI 直接干 | 半能干 | 不能 | **完全能干**：描述清楚就能出成品 |
| 版本管理 | 二进制没法 diff | 同理 | 文本，可 diff 可回滚 |

代价：需要写（或者说，让 AI 写）代码，坐标要一格一格调。但调的是数字，不是拖鼠标。

---

## 二、三步走

```
① 先要"分镜表"（不写代码）      ② 生成单个 HTML 文件        ③ OBS 录屏 → 成片
   每段：起止秒 + 核心文案          Canvas 2D + 统一时间轴       1080p30 + 桌面音频
   + 一句话结论                     一遍录完，无需剪辑
```

**关键纪律**：先分镜表，后代码。跳过这一步，AI 会给你一堆漂亮的片段但时间轴全乱。

---

## 三、最小可跑模板（复制即用）

新建 `video.html`，同目录放一个 `bgm.mp3`（没有也能播，只是静音）。双击打开 → 空格播放 → F 全屏。

```html
<!doctype html>
<html><head><meta charset="utf-8"><title>演示动画</title>
<style>
  html,body{margin:0;height:100%;background:#000;overflow:hidden}
  #stage{position:fixed;left:50%;top:50%;transform:translate(-50%,-50%);background:#0b1020}
  /* 开屏提示：开播后永久隐藏，不会进录屏 */
  #boot{position:fixed;left:50%;top:50%;transform:translate(-50%,-50%);
        color:#e8eef8;font:700 46px/1.9 "Microsoft YaHei",sans-serif;
        pointer-events:none;text-shadow:0 0 30px rgba(78,161,255,.6)}
  #boot small{display:block;font:400 20px/1.8 "Microsoft YaHei",sans-serif;color:#5a6a8a}
</style></head>
<body>
<canvas id="stage" width="1920" height="1080"></canvas>
<audio id="bgm" src="bgm.mp3" loop preload="auto"></audio>
<div id="boot">按 空格 开始<small>空格 暂停 / R 重头 / F 全屏</small></div>
<script>
/* ========== 全局 ========== */
const W = 1920, H = 1080;
const cv = document.getElementById('stage'), ctx = cv.getContext('2d');
const bootEl = document.getElementById('boot'), bgm = document.getElementById('bgm');

const TOTAL = 180;          // ★ 总时长（秒）——全片唯一时间基准，改这一个数全片等比
let T = 0, playing = false, lastTs = 0, sfxIdx = 0;

/* ========== 工具 ========== */
const clamp = (v,a,b) => Math.min(b, Math.max(a, v));
const ease  = p => p * p * (3 - 2 * p);
/* 在 [s, s+d] 秒内显示，两端 e 秒淡入淡出 */
const alpha = (t, s, d, e = .4) => {
  const f = Math.min(e, d / 2);
  if (t < s || t > s + d) return 0;
  return clamp(Math.min((t - s) / f, (s + d - t) / f), 0, 1);
};
function txt(s, x, y, size, color, a = 1, weight = 400, align = 'center') {
  if (a <= 0) return;
  ctx.save(); ctx.globalAlpha = a;
  ctx.font = `${weight} ${size}px "Microsoft YaHei",sans-serif`;
  ctx.fillStyle = color; ctx.textAlign = align; ctx.textBaseline = 'middle';
  ctx.fillText(s, x, y); ctx.restore();
}
function bar(x, y, w, h, color, a = 1) {
  if (a <= 0) return;
  ctx.save(); ctx.globalAlpha = a; ctx.fillStyle = color;
  ctx.fillRect(x, y, w, h); ctx.restore();
}

/* ========== 音效：振荡器合成，不用素材 ========== */
let ac = null;
function tone(freq, dur = .4, type = 'sine', vol = .2) {
  if (!ac) return;
  const o = ac.createOscillator(), g = ac.createGain();
  o.type = type; o.frequency.value = freq;
  o.connect(g); g.connect(ac.destination);
  g.gain.setValueAtTime(vol, ac.currentTime);
  g.gain.exponentialRampToValueAtTime(.0001, ac.currentTime + dur);
  o.start(); o.stop(ac.currentTime + dur + .02);
}
/* 时间点(秒) → 音效；低音到高音递进 = 段落推进感 */
const SFX = [
  { t: 0.3, fn: () => tone(523, .5, 'sine', .18) },
  { t: 12,  fn: () => tone(659, .4, 'sine', .16) },
  { t: 30,  fn: () => tone(784, .6, 'sine', .18) },
];

/* ========== 场景：一段一个函数，只根据 t 决定画什么 ========== */
function s1(t) {                       // 0 ~ 12s
  const a = alpha(t, 0.3, 11);
  txt('第一部分：问题是什么', W/2, H*.4, 64, '#e8eef8', a, 700);
  txt('一句话说明它为什么值得解决', W/2, H*.52, 32, '#8fa3c8', alpha(t, 1.5, 10));
}
function s2(t) {                       // 12 ~ 30s
  const a = alpha(t, 12.3, 17);
  txt('第二部分：核心做法', W/2, H*.22, 52, '#e8eef8', a, 700);
  // 三栏卡片：坐标写死，改数字就行
  [['①','采集','传感器/输入'], ['②','判断','算法/规则'], ['③','反馈','输出/动作']]
    .forEach(([i, h, s], k) => {
      const x = W*.22 + k * W*.28, ca = alpha(t, 13 + k * 1.2, 14);
      bar(x - 200, H*.42, 400, 220, 'rgba(78,161,255,.08)', ca);
      txt(i, x, H*.46, 40, '#4ea1ff', ca, 700);
      txt(h, x, H*.55, 36, '#e8eef8', ca, 600);
      txt(s, x, H*.63, 26, '#8fa3c8', ca);
    });
}
function s3(t) {                       // 30 ~ 180s
  const a = alpha(t, 30.3, 149);
  txt('第三部分：数据/结论', W/2, H*.3, 56, '#e8eef8', a, 700);
  txt('把最有说服力的一个数字放这里', W/2, H*.45, 34, '#3ddc84', a, 600);
  txt('结尾一行：与开头呼应的一句话', W/2, H*.8, 40, '#e8eef8', alpha(t, 158, 20), 700);
}

/* ========== 主循环 ========== */
function frame(ts) {
  if (playing) {
    T += (ts - lastTs) / 1000; lastTs = ts;
    if (T >= TOTAL) { T = TOTAL; playing = false; }
    while (sfxIdx < SFX.length && T >= SFX[sfxIdx].t) { SFX[sfxIdx].fn(); sfxIdx++; }
  }
  ctx.fillStyle = '#0b1020'; ctx.fillRect(0, 0, W, H);   // ★ 每帧清屏重绘，禁止累积画
  if (T < TOTAL) {
    if (T < 12) s1(T); else if (T < 30) s2(T); else s3(T);
  } else {
    /* 结束画面：留 2 秒黑场即可 */
  }
  // ★ 这里绝不能画进度条 / 时间码 / 按键提示 —— 它们会进录屏
  if (bootEl && bootEl.style.display !== 'none' && (playing || T > 0))
    bootEl.style.display = 'none';
  requestAnimationFrame(frame);
}

/* ========== 控制 ========== */
document.addEventListener('keydown', e => {
  if (e.code === 'Space') {
    if (!ac) ac = new (window.AudioContext || window.webkitAudioContext)();
    if (ac.state === 'suspended') ac.resume();
    playing = !playing; lastTs = performance.now();
    if (playing) {
      bgm.currentTime = T; bgm.play().catch(() => {});
    } else bgm.pause();
  }
  if (e.key === 'r' || e.key === 'R') { T = 0; sfxIdx = 0; bgm.currentTime = 0; }
  if (e.key === 'f' || e.key === 'F') document.documentElement.requestFullscreen?.();
});
requestAnimationFrame(frame);
</script>
</body></html>
```

跑通这段之后，你只需要做一件事：**按分镜表改 `s1/s2/s3` 里的文字和坐标，把 `TOTAL` 改成真实总长**。

---

## 四、提示词模板（按阶段，直接复制）

### 4.1 第一轮：只要分镜表，不要代码

```
我要做一个 X 分钟的汇报演示视频。不用 PPT 和剪映，用单个 HTML 文件实现：
Canvas 2D 逐帧渲染 + 统一时间轴，浏览器全屏播放，OBS 录屏即成片。

主题：<一句话主题>
受众：<老师/同学/评委>
内容要点：<3~5 条，按你希望观众记住的顺序>

要求：
1) 现在先不要写代码，只给分镜表：每段的起止秒、屏幕上的核心文案（不超过 15 字/行）、
   这一段要传达的一句话、用什么视觉元素（文字/卡片/数字/流程框/对比栏）
2) 全片总时长 X 秒，节奏上开头 15 秒内必须点出"为什么值得关心"
3) 结尾必须和开头呼应（同一个词或同一个意象再出现一次）
4) 每段时长与信息量匹配：讲道理的段落短（5~10s），数据/对比段可长（10~20s）
```

### 4.2 第二轮：按分镜生成代码

```
按上面的分镜表实现成单个 HTML 文件。硬性要求：
1) 单文件、零外部依赖（不引 CDN、不引字体文件），双击可开
2) 画布 1920×1080，const TOTAL = <总秒数>，所有出现/消失用 alpha(t, start, dur)
3) 每段一个函数 s1(t)/s2(t)/...，函数内部只根据 t 决定画什么，段与段互不依赖
4) 每帧清屏重绘，不做累积绘制
5) 键盘：空格播放/暂停、R 重头、F 全屏；开屏提示开播后永久隐藏
6) 画面里禁止出现：进度条、时间码、按键提示、鼠标（这些会进录屏）
7) 音效不用素材，WebAudio 振荡器合成；BGM 用同目录 bgm.mp3 loop，缺失时静默不报错
8) 字体统一 "Microsoft YaHei"；中文长句手动拆行（Canvas 不自动换行）
9) 直接给完整文件，不要省略号
```

### 4.3 微调（最常用）

```
只改第 2 段：把三张卡片的副标题分别改成 A/B/C，卡片整体下移 40px。
其他一个字都不要动。改完告诉我改了哪几行。
```

改动的三原则：**指定段落、指定内容、其余不动**。含糊说"优化一下"会让 AI 把整个文件重写，你就丢了对节奏的控制。

### 4.4 校验（每次改完必做）

```
用 node 校验这个 HTML 里的 <script> 语法：
node -e "const fs=require('fs');const s=fs.readFileSync('video.html','utf8');
const m=s.match(/<script>([\s\S]*?)<\/script>/);new Function(m[1]);console.log('SYNTAX_OK')"
再打印：TOTAL 秒数、场景函数个数、音效时间点个数。
```

### 4.5 让它别瞎写的一句话（放在每次对话开头）

> “凡是你没有从我给的文本或代码里读到的内容，标注‘未确认’，不要按经验补全。”

---

## 五、录屏（OBS，10 分钟设置一次，之后一直用）

1. 官网 `obsproject.com` 装 OBS Studio → 首次向导选**“仅为录制使用”**、1080p、30fps
2. 来源 `+` → **显示器采集** → 右键属性 → **取消勾选“捕获光标”**
3. 设置 → 视频：基础/输出分辨率都 `1920×1080`，FPS `30`
4. 设置 → 音频：**桌面音频**选默认扬声器；**麦克风禁用**（否则键盘声、室友声全进去）
5. 设置 → 输出 → 录像：格式 `mp4`，编码器优先 `NVENC H.264`（没有就 `x264`），CBR `12000 Kbps`

录制流程：

1. 浏览器打开 HTML → 按 `F` 全屏（**别用 F11**，会带地址栏）
2. 先停在开屏提示，回 OBS 点**开始录制**
3. 回浏览器**点一下页面**（浏览器要求用户手势才允许出声）→ 按空格
4. 播完（画面黑场）**再等 2 秒** → OBS 停止录制

---

## 六、避坑清单（按踩坑概率排序）

| # | 坑 | 对策 |
|---|---|---|
| 1 | 录到的画面里有进度条、时间码、按键提示 | 这些**一个都不要画**；开屏提示用 DOM 覆盖层，开播即隐藏 |
| 2 | 录完 4:20 的片子实际 4:33 | 播放结束后立刻停录；核对 `TOTAL` 与实际时长差 < 2s |
| 3 | 录出来没声音 | 混音器里桌面音频必须是活的；浏览器必须先点一下页面才允许播放音频 |
| 4 | 画面模糊 / 有黑边 | Windows 显示缩放改 100%；画布坐标本来就是 1920×1080，别让 CSS 缩放它 |
| 5 | 中文显示成方块 | 字体写 `"Microsoft YaHei"`（Windows 自带）；不要用需要联网加载的字体 |
| 6 | 长句冲出画布 | Canvas **不自动换行**，超过 15 字手动拆成两行 `txt()` 调用 |
| 7 | 画面元素越叠越乱 | 每帧必须 `fillRect` 清屏；任何"累积绘制"都是 bug |
| 8 | 改一段时长后其他段全乱 | 每段用绝对时间 `[s1,s2)` 判断，不要用"上一段结束后 + 偏移"的累加写法 |
| 9 | 音效和画面对不上 | 音效表写成 `{t: 秒, fn}` 数组，主循环里 `T >= t` 触发——**只信 T，不信 setTimeout** |
| 10 | 暂停再播放后音画不同步 | `bgm.currentTime = T` 对齐；播放计时只认 `performance.now()` 差值 |

---

## 七、交付前自检

- [ ] 时长与 `TOTAL` 一致（±2 秒）
- [ ] 关键转场处有音效、BGM 全程不断
- [ ] 画面无进度条/时间码/鼠标/按键提示
- [ ] 所有中文完整显示、无出框、无遮挡
- [ ] 开头 15 秒内说清"这是什么、为什么值得关心"
- [ ] 结尾与开头呼应（同一个词/意象再出现一次）
- [ ] 全程无"未确认"内容混进去（数字、结论都要有出处）

---

## 八、进阶（选做）

- **多素材拼接**：成片里留 40s 黑屏占位，后期用 ffmpeg 挖掉替换真实录屏（`-map` + 滤镜挖洞，音频轨不动保持 BGM 连续）
- **渐变背景 / 粒子**：Canvas 每帧画淡色渐变即可，别用大图素材
- **字幕**：直接在 HTML 里写，比后期加省事一百倍
- **参数化主题色**：所有颜色收进 `const C = {bg, main, accent, sub}` 一处改全片换肤
