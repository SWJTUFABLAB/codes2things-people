- [5：半导体制造工艺讲座与企业参观](company-visit/)
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>半导体制造工艺讲座与企业参观 · HTMLLog</title>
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

<h1>半导体制造工艺讲座与企业参观</h1>
<p class="meta">作者：刘杏清 · 日期：2026-11-26 · 课程：从代码到实物（实践项目）</p >

<h2>1. 活动简介</h2>
<p>
  2026 年 11 月 26 日，我们随西南交大师生来到<b>成都高投芯未半导体有限公司</b> / <b>成都森未科技有限公司</b> 参观。
  先在报告厅听了一场半导体制造工艺讲座（封装工艺流程、一颗芯片的结构与材料），
  之后到展厅看了晶圆实物和厂区沙盘模型。
</p >

<h2>2. 讲座一：封装工艺流程</h2>
<p>讲座把芯片封装的流程一步步拆开讲：</p >
<table>
  <tr><th>步骤</th><th>英文</th><th>做什么</th></tr>
  <tr><td>1 运输</td><td>FOSB shipping</td><td>晶圆装进 FOSB 晶圆盒，从上一道工序运到封装厂</td></tr>
  <tr><td>2 晶圆背面减薄</td><td>Back Grinding</td><td>把晶圆背面磨薄到指定厚度</td></tr>
  <tr><td>3 晶圆切割</td><td>Wafer dicing</td><td>用刀片或激光把整片晶圆切成一颗颗晶粒（die）</td></tr>
  <tr><td>4 晶粒贴片</td><td>Die Attach</td><td>把晶粒粘到基板上（银胶 / 贴片胶）</td></tr>
  <tr><td>5 引线键合</td><td>Wire Bonding</td><td>用金线把晶粒的焊盘连到基板</td></tr>
  <tr><td>6 注塑塑封</td><td>Molding</td><td>用 EMC 塑封料把晶粒包起来保护</td></tr>
  <tr><td>7 印字</td><td>Marking</td><td>在封装表面打上型号、批号等标识</td></tr>
  <tr><td>8 植球</td><td>Solder ball Mount</td><td>在 BGA 焊盘上放上焊球</td></tr>
  <tr><td>9 切单</td><td>Singulation</td><td>把连在一起的芯片切成一颗颗成品</td></tr>
</table>
<figure>
  <img src="images/01_packaging_flow.jpg" alt="封装工艺流程讲座幻灯片">
  <figcaption>图 1：讲座上的「封装工艺流程」</figcaption>
</figure>

<h2>3. 讲座二：一颗芯片的结构与材料</h2>
<p>
  另一页幻灯片拆开了一颗芯片的“内部”：上面是<b>晶粒（Die）</b>，用<b>金线（Au wire）</b>连到下面的
  <b>基板（Substrate）</b>，外面用<b>塑封料（EMC）</b>包住；晶粒和基板之间是<b>银胶或贴片胶（Epoxy / DAF）</b>；
  基板上有<b>通孔（Via hole）</b>和 <b>BGA 焊盘</b>，最底下是<b>焊球（Solder ball）</b>。
</p >
<p>
  每种材料还对应着自己的热膨胀系数、热导率和工艺设备：
</p >
<table>
  <tr><th>材料</th><th>CTE</th><th>热导率</th><th>引入它的工艺</th><th>设备</th></tr>
  <tr><td>DAF</td><td>30/100，145°C</td><td>有要求</td><td>Wafer mount</td><td>晶圆贴膜机</td></tr>
  <tr><td>Die</td><td>2.6</td><td>/</td><td>Wafer dicing</td><td>机械刀片机 / 激光隐切机</td></tr>
  <tr><td>Epoxy</td><td>40/100，145°C</td><td>有要求</td><td>Die attach</td><td>贴片机</td></tr>
  <tr><td>Substrate</td><td>PPG 和 Cu 不同</td><td>有要求</td><td>Die attach</td><td>贴片机</td></tr>
  <tr><td>Au wire</td><td>14.2</td><td>高</td><td>Wire bonding</td><td>引线键合机</td></tr>
  <tr><td>EMC</td><td>15/50，150°C</td><td>有要求</td><td>Molding</td><td>注塑机</td></tr>
  <tr><td>Solder ball</td><td>22</td><td>高</td><td>SBM</td><td>植球机</td></tr>
</table>
<p>
  一颗小小的芯片背后要牵涉电子工程、电磁场与电磁波、结构物理、金属材料、高分子材料、工业工程这么多学科，
  讲了才知道“封装”远不是把芯片装起来那么简单。
</p >
<figure>
  <img src="images/02_chip_structure.jpg" alt="一颗芯片的结构与材料讲座幻灯片">
  <figcaption>图 2：讲座上的「一颗芯片的结构与材料」</figcaption>
</figure>

<h2>4. 实地参观：成都芯未</h2>

<h3>4.1 公司大厅</h3>
<p>
  一进门就是大厅的欢迎大屏：「芯启新程 探秘芯未半导体 · 热烈欢迎西南交大师生到此参观」，
  墙上是 成都高投芯未半导体有限公司 和 成都森未科技有限公司 的牌子。
</p >
<figure>
  <img src="images/03_lobby.jpg" alt="公司大厅欢迎大屏">
  <figcaption>图 3：公司大厅的欢迎大屏</figcaption>
</figure>

<h3>4.2 晶圆展柜</h3>
<p>
  展厅的玻璃柜里摆着两片晶圆：圆圆的硅片上是一格一格的芯片，灯光下泛着彩虹色。
  讲解员说这就是历经道道工艺做出来的晶圆，之后才会被切割、封装。
</p >
<figure>
  <img src="images/04_wafers.jpg" alt="玻璃展柜里的两片晶圆">
  <figcaption>图 4：展柜里的晶圆</figcaption>
</figure>

<h3>4.3 厂区沙盘</h3>
<p>
  最后看了厂区的沙盘模型：整栋厂房和周边道路、绿化、太阳能板做得清清楚楚，
  让我们对“一家半导体工厂长什么样”有了直观印象。
</p >
<figure>
  <img src="images/05_model.jpg" alt="厂区沙盘模型">
  <figcaption>图 5：厂区沙盘模型</figcaption>
</figure>

<h2>5. 参观收获</h2>
<p>
  这次参观把课本上的“封装”变成了眼前的工序和设备：从一片晶圆到一颗芯片，要经过减薄、切割、贴片、
  键合、塑封……每一步都是材料和设备在配合。听完讲座再看展厅的晶圆和沙盘，才对整个产业链有了更完整的概念。
</p >

<footer>
  半导体制造工艺讲座与企业参观 · HTMLLog · 刘杏清 · 2026
</footer>

</body>
</html>