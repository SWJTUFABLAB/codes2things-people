<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>PCB 设计 · 猫猫外形 PCB</title>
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

<h1>PCB 设计 · 猫猫外形 PCB</h1>
<p class="meta">作者：刘杏清 · 日期：2026-12-19 · 课程：从代码到实物（实践项目）</p >

<h2>1. 项目简介</h2>
<p>
  这一页记录一次 PCB 设计的全过程：先用 Fusion 360 画出猫猫脸的外形轮廓，导出 DXF；
  再把 DXF 导入 PCB 设计软件（嘉立创 EDA），沿着轮廓摆元件、布线，最后看到蓝色的 3D 预览板。
  外形是一块「猫猫形状」的异形板——耳朵、脸颊、胡子都做成了板子的边缘和丝印。
</p >

<h2>2. 完整流程</h2>
<table>
  <tr><th>#</th><th>步骤</th><th>做什么</th></tr>
  <tr><td>1</td><td>画外形</td><td>Fusion 360 里用草图勾勒猫猫脸轮廓</td></tr>
  <tr><td>2</td><td>导出 DXF</td><td>把草图存为 DXF 文件</td></tr>
  <tr><td>3</td><td>导入 DXF</td><td>PCB 软件 → 导入 DXF → 选图层 → 放入</td></tr>
  <tr><td>4</td><td>布局</td><td>摆接口 U1、电阻 R1/R2、LED 等元件</td></tr>
  <tr><td>5</td><td>布线</td><td>连接焊盘 → 铺铜 → DRC 检查</td></tr>
  <tr><td>6</td><td>3D 预览 / 出图</td><td>看 3D 效果 → 导出 Gerber 文件去打样</td></tr>
</table>

<h2>3. 设计过程</h2>

<h3>3.1 Fusion 360 里画猫猫轮廓</h3>
<p>
  新建草图，用样条曲线和圆弧勾出两只耳朵、圆脸、胡子和嘴巴，做成一条封闭的轮廓线。
  画好之后把草图导出为 DXF 文件（单位 mm），这是后面 PCB 外形的“模具”。
</p >
<figure>
  <img src="images/01_outline_sketch.jpg" alt="Fusion 360 里的猫猫轮廓草图">
  <figcaption>图 1：Fusion 360 里画的猫猫轮廓草图</figcaption>
</figure>

<h3>3.2 在 PCB 软件里导入 DXF</h3>
<p>
  打开 PCB 设计软件，新建一个 PCB。点「导入 DXF」，在弹窗里选好刚才的猫猫 DXF 文件：
  单位 mm，线宽 0.254 mm，图层选 <b>顶层丝印层</b>（如果做板框则选板框层）。
  导入后猫猫图案就出现在板子上，再把它对准到板框的位置。
</p >
<figure>
  <img src="images/02_dxf_import.jpg" alt="PCB 软件里的导入 DXF 对话框">
  <figcaption>图 2：把猫猫 DXF 导入 PCB 软件（导入 DXF 对话框）</figcaption>
</figure>

<h3>3.3 布局、布线与 3D 预览</h3>
<p>
  看到板子上已经能放元件了：一个 3 脚的接口 U1、电阻 R1 / R2、几个 LED 指示灯。
  把元件摆到猫猫的眼睛、胡子等位置上，接着用走线把该连的地方连起来，最后打开 3D 预览——
  一块蓝色的猫猫形 PCB 就出现在屏幕上了。蓝油阻焊、白色丝印，可爱又直观。
</p >
<figure>
  <img src="images/03_pcb_3d.jpg" alt="蓝色猫猫外形 PCB 的 3D 预览">
  <figcaption>图 3：蓝色猫猫外形 PCB 的 3D 预览</figcaption>
</figure>

<h2>4. PCB 制作知识</h2>

<h3>4.1 PCB 是什么</h3>
<p>
  PCB（Printed Circuit Board，印制电路板）是电子元器件的“家”：它用铜箔走线代替电线，
  把电阻、LED、接口这些元件连接起来，同时给它们提供机械支撑。
</p >

<h3>4.2 一块 PCB 的常见层</h3>
<table>
  <tr><th>层</th><th>英文</th><th>作用</th></tr>
  <tr><td>顶层铜</td><td>Top Layer</td><td>正面走线和焊盘</td></tr>
  <tr><td>底层铜</td><td>Bottom Layer</td><td>双面板背面的走线</td></tr>
  <tr><td>阻焊层</td><td>Solder Mask</td><td>盖住不需要上锡的地方，防短路（我们这块是蓝色）</td></tr>
  <tr><td>丝印层</td><td>Silkscreen</td><td>印白字、位号、图案（猫猫的胡子和脸就是它）</td></tr>
  <tr><td>板框层</td><td>Board Outline</td><td>定义板子的外形（异形板就靠它）</td></tr>
  <tr><td>钻孔层</td><td>Drill</td><td>过孔、插件孔的钻孔文件</td></tr>
</table>

<h3>4.3 设计时的关键参数</h3>
<table>
  <tr><th>项目</th><th>常用值</th><th>说明</th></tr>
  <tr><td>线宽</td><td>0.2 ~ 0.5 mm（信号线）</td><td>太细容易断，太粗占地方</td></tr>
  <tr><td>线间距</td><td>≥ 0.2 mm</td><td>离太近会短路</td></tr>
  <tr><td>过孔</td><td>0.3 mm 孔径 / 0.6 mm 外径</td><td>换层时打的小孔</td></tr>
  <tr><td>板厚</td><td>1.6 mm</td><td>常见的标准厚度</td></tr>
  <tr><td>铜厚</td><td>1 oz</td><td>铜箔的厚度，越大越能走大电流</td></tr>
  <tr><td>板子颜色</td><td>蓝色阻焊 + 白色丝印</td><td>就是 3D 预览里看到的配色</td></tr>
</table>

<h3>4.4 从设计到实物</h3>
<ol>
  <li><b>原理图</b>：先画出电路连接关系；</li>
  <li><b>PCB 布局</b>：把元件一个个摆到板子上；</li>
  <li><b>布线</b>：用铜线把焊盘连起来，能铺铜就铺铜；</li>
  <li><b>DRC 检查</b>：看有没有漏连、间距不够的地方；</li>
  <li><b>导出 Gerber</b>：把每一层导出成文件（GTL / GBL / GTS / GBS / GTO / GBO + 钻孔文件）；</li>
  <li><b>打样</b>：把 Gerber 上传给制板厂，几天后拿到空板；</li>
  <li><b>焊接</b>：把元件焊上去，贴片件用锡膏回流，直插件用烙铁焊。</li>
</ol>

<h2>5. 心得体会</h2>
<p>
  这次最有趣的是「异形板」：以前以为 PCB 只能是方的，原来可以把外形画成猫猫。
  从 Fusion 360 的一条草图，到 DXF，再到 PCB 软件的 3D 预览，看见自己的画变成一块真正的板子，
  整个过程特别有成就感。也第一次知道了丝印层、阻焊层、板框层这些层的区别。
</p >

<footer>
  PCB 设计 · 猫猫外形 PCB · 刘杏清 · 2026
</footer>

</body>
</html>