- [3D 建模与打印 →](3d-print/)
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>3D 建模与打印 · 姓名戒指</title>
<style>
  body { font-family: -apple-system, "Microsoft YaHei", "PingFang SC", sans-serif;
         max-width: 900px; margin: 0 auto; padding: 24px; line-height: 1.7; color: #222; }
  h1 { border-bottom: 3px solid #4a7cf7; padding-bottom: 8px; }
  h2 { border-left: 5px solid #4a7cf7; padding-left: 10px; margin-top: 48px; }
  h3 { margin-top: 28px; }
  img { max-width: 100%; border-radius: 8px; }
  figure { margin: 16px 0; }
  figcaption { color: #666; font-size: 14px; text-align: center; }
  table { border-collapse: collapse; width: 100%; margin: 12px 0; }
  th, td { border: 1px solid #ccc; padding: 6px 10px; text-align: left; }
  th { background: #f2f6ff; }
  pre { background: #f5f5f5; padding: 12px; overflow-x: auto; border-radius: 6px; }
  .meta { color: #666; }
  footer { margin-top: 60px; border-top: 1px solid #ddd; padding-top: 12px; color: #888; }
</style>
</head>
<body>

<h1>3D 建模与打印 · 姓名戒指</h1>
<p class="meta">作者：刘杏清 · 日期：2026-12-19 · 课程：从代码到实物（实践项目）</p >

<h2>1. 项目简介</h2>
<p>
  这是一个从“草图”到“实物”的 3D 建模与打印练习：用 Autodesk Fusion 360 画草图、拉伸圆环，
  把自己的名字做成环形浮雕，再用 Fusion 的渲染功能出图；最后导出 STL 交给 3D 打印机，
  打出一个红色的蜘蛛侠摆件，熟悉切片和打印参数。
</p >

<h2>2. 工具与设备</h2>
<table>
  <tr><th>项目</th><th>内容</th></tr>
  <tr><td>建模软件</td><td>Autodesk Fusion 360（教育版授权）</td></tr>
  <tr><td>建模方式</td><td>草图 → 拉伸 → 文字浮雕（Emboss）→ 渲染</td></tr>
  <tr><td>切片软件</td><td>Bambu Studio</td></tr>
  <tr><td>3D 打印机</td><td>实验室 FDM 打印机，0.4 mm 喷嘴</td></tr>
  <tr><td>材料</td><td>PLA（红色）</td></tr>
</table>

<h2>3. 建模过程</h2>

<h3>3.1 草图：输入名字</h3>
<p>
  在 Fusion 360 里新建草图，先画一个矩形作为文字区域，用「文字」工具输入姓名「刘杏清」，
  调整字号和字体，让三个字正好排在矩形中间。这一步是后面浮雕字的基础。
</p >
<figure>
  <img src="images/01_sketch.jpg" alt="Fusion 360 草图里输入姓名文字">
  <figcaption>图 1：在草图里用「文字」工具输入姓名</figcaption>
</figure>

<h3>3.2 圆环与文字浮雕</h3>
<p>
  画两个同心圆并拉伸成圆环，再把草图文字投影到圆环的外表面，用 Emboss（浮雕）功能
  做出 0.6 mm 的凸起文字。第一次拉伸方向反了，字凹进去了，改成反向拉伸就对了。
  接着给边缘加了小圆角，让戒指看起来不那么生硬。
</p >
<figure>
  <img src="images/02_ring.jpg" alt="带名字浮雕的圆环模型">
  <figcaption>图 2：圆环 + 文字浮雕模型</figcaption>
</figure>
<figure>
  <img src="images/03_emboss.jpg" alt="姓名浮雕细节">
  <figcaption>图 3：名字浮雕的细节</figcaption>
</figure>

<h3>3.3 材质渲染</h3>
<p>
  在 Fusion 的渲染工作区里给模型换上金色（黄铜）材质，打一盏侧光，
  等了几分钟渲染出图，看起来像一枚真正的金属印章戒指。
</p >
<figure>
  <img src="images/04_render.jpg" alt="Fusion 360 金色渲染图">
  <figcaption>图 4：Fusion 360 渲染效果</figcaption>
</figure>

<h2>4. 3D 打印</h2>
<p>
  把模型导出成 STL，用 Bambu Studio 切片：层高 0.2 mm、填充 15%、开启支撑。
  打印机在实验室，耗时大约 35 分钟。另外还用同一台打印机打了一个红色蜘蛛侠摆件，
  层高 0.16 mm、填充 20%，用来练习切片参数和拆支撑。
</p >
<figure>
  <img src="images/05_spiderman.jpg" alt="3D 打印的红色蜘蛛侠摆件">
  <figcaption>图 5：3D 打印的红色蜘蛛侠摆件</figcaption>
</figure>

<h2>5. 遇到的问题</h2>
<table>
  <tr><th>问题</th><th>怎么解决的</th></tr>
  <tr><td>文字拉伸方向反了，变成凹进去</td><td>把拉伸方向改反向，得到凸起的浮雕字</td></tr>
  <tr><td>文字离圆环边缘太近，浮雕会溢出</td><td>回到草图缩小字号并居中</td></tr>
  <tr><td>第一次打印首层不粘</td><td>清洁热床、重新调平并加了裙边</td></tr>
  <tr><td>蜘蛛侠的腿太细，拆支撑时断了一条</td><td>降低打印速度、改用细一点的支撑间距</td></tr>
</table>

<h2>6. 心得</h2>
<p>
  从草图的一条线到最后拿在手里的实物，中间每一步都能看到图纸变成真的东西。
  Fusion 360 的草图约束比想象中难，但也让我明白了「尺寸驱动」的建模思路；
  第一次打印失败也提醒我，切片参数和模型摆放都很重要。
</p >

<footer>
  OPTIONAL · 3D 建模与打印 · 刘杏清 · 2026
</footer>

</body>
</html>