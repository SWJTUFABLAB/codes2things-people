- [电子焊接实践 →](soldering/)
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>电子焊接实践 · 爱心 LED 套件</title>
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
  .meta { color: #666; }
  footer { margin-top: 60px; border-top: 1px solid #ddd; padding-top: 12px; color: #888; }
</style>
</head>
<body>

<h1>电子焊接实践 · 爱心 LED 套件</h1>
<p class="meta">作者：刘杏清 · 日期：2026-12-19 · 课程：从代码到实物（实践项目）</p >

<h2>1. 项目简介</h2>
<p>
  这是我第一次拿起电烙铁。先从给 ESP32-S2 Mini 焊排针（直插）练手，
  再焊接一块爱心 LED 套件——蓝色 PCB 上排着 16 颗<b>贴片 LED</b>（LED1 ~ LED16）和一整圈<b>贴片电阻</b>。
  从清点元件、点锡膏、放元件，到最后通电亮起一颗红色的爱心。
</p >

<h2>2. 材料与工具</h2>
<table>
  <tr><th>名称</th><th>规格 / 说明</th></tr>
  <tr><td>ESP32-S2 Mini v1.0</td><td>紫色开发板，先焊排针（直插件）</td></tr>
  <tr><td>2.54 mm 排针</td><td>4 条，用于开发板</td></tr>
  <tr><td>爱心 LED 套件</td><td>蓝色 PCB，16 颗贴片 LED（LED1~LED16）+ 贴片电阻 + 排母</td></tr>
  <tr><td>焊锡膏</td><td>针筒装，用细针头点涂到贴片焊盘上</td></tr>
  <tr><td>热风枪 / 加热台</td><td>贴片元件回流加热用</td></tr>
  <tr><td>镊子</td><td>尖头，用来夹贴片元件</td></tr>
  <tr><td>焊锡丝、电烙铁</td><td>给直插件（排针）用</td></tr>
  <tr><td>蓝色外壳框</td><td>爱心板装进框里当摆件</td></tr>
</table>

<h2>3. 焊接过程</h2>

<h3>3.1 ESP32-S2 Mini 焊排针（直插）</h3>
<p>
  先把排针插在泡沫上固定，把开发板对着孔位套上去，先焊对角两个脚把位置钉住，
  确认板子平整垂直，再把整排焊完。焊完翻到背面看，焊点要圆润发亮。
</p >
<figure>
  <img src="images/01_esp32_pins.jpg" alt="ESP32-S2 Mini 和排针">
  <figcaption>图 1：ESP32-S2 Mini 和待焊的排针</figcaption>
</figure>
<figure>
  <img src="images/02_header_soldered.jpg" alt="焊好排针的 ESP32-S2 Mini">
  <figcaption>图 2：焊好排针的 ESP32-S2 Mini</figcaption>
</figure>

<h3>3.2 爱心板：贴片元件焊接</h3>
<p>
  这块蓝色爱心板上的电阻和 LED 都是<b>贴片元件（SMD）</b>：没有长引脚，元件只有米粒大小，
  焊盘直接做在 PCB 表面。做法是：先用针筒把焊锡膏挤在贴片焊盘上 → 用镊子把贴片元件
  挨个夹到焊盘上摆正 → 再用热风枪（或加热台）加热，让锡膏融化回流，元件就固定住了。
  LED 要看清极性方向，贴反了就不会亮。
</p >
<figure>
  <img src="images/03_heart_pcb.jpg" alt="爱心 LED 套件的蓝色贴片 PCB">
  <figcaption>图 3：爱心 LED 套件的蓝色 PCB，表面都是贴片焊盘</figcaption>
</figure>
<figure>
  <img src="images/04_solder_paste.jpg" alt="用针筒给贴片焊盘点锡膏">
  <figcaption>图 4：用针筒把锡膏点到贴片焊盘上</figcaption>
</figure>
<figure>
  <img src="images/05_frame.jpg" alt="爱心板装进蓝色外框">
  <figcaption>图 5：装进蓝色外框的爱心板</figcaption>
</figure>

<h3>3.3 通电</h3>
<figure>
  <img src="images/06_heart_lit.jpg" alt="通电后亮起的红色爱心">
  <figcaption>图 6：通电后成功亮起的红色爱心</figcaption>
</figure>

<h2>4. 贴片元件的特点与难点</h2>
<table>
  <tr><th>难点</th><th>说明 / 怎么对付</th></tr>
  <tr><td>元件太小</td><td>贴片电阻、LED 只有米粒大，镊子一夹就滑，风一吹就跑 → 用尖头镊子，先点锡膏粘住定位</td></tr>
  <tr><td>锡膏量难控制</td><td>挤多了会连锡短路，挤少了虚焊、接触不良 → 一点一点补</td></tr>
  <tr><td>元件有极性</td><td>贴片 LED 贴反了不亮 → 对着丝印方向逐个检查</td></tr>
  <tr><td>回流时跑位 / 立碑</td><td>加热不均时元件会被吸到一边 → 加热要均匀，用镊子轻轻扶住</td></tr>
  <tr><td>贴上容易检查难</td><td>焊点被元件挡住 → 通电前用眼睛和放大镜逐个看一遍</td></tr>
</table>

<h2>5. 翻车与抢救</h2>
<table>
  <tr><th>问题</th><th>解决</th></tr>
  <tr><td>第一次焊排针时，锡丝把孔堵住了</td><td>只好自己上淘宝重新买锡丝和吸锡器</td></tr>
  <tr><td>焊锡膏不够多，导致接触不良，部分电阻没焊好</td><td>补加焊锡膏重新上锡，请美延学姐帮忙补焊</td></tr>
  <tr><td>焊完通电，有的灯不亮</td><td>逐个检查贴片电阻有没有虚焊，重新加热</td></tr>
</table>
<p>
  最惊险的是贴片焊锡膏挤得不够多，接触不良，部分电阻没焊好，通电时有的灯不亮。
  在<b>美延学姐的妙手回春</b>下——帮我补上锡膏、重新加热、逐个检查焊点——
  爱心终于成功亮了起来。
</p >

<h2>6. 心得体会</h2>
<p>
  贴片焊接比直插焊接难多了：元件米粒大、没有引脚，全靠锡膏和镊子。
  第一次知道“锡膏多一点少一点都不行”。失败也不可怕，补锡、重焊、再测一次，
  那颗红爱心亮起来的时候还是很开心。
</p >

<footer>
  电子焊接实践 · 爱心 LED 套件 · 刘杏清 · 2026
</footer>

</body>
</html>