<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>期末黑客松项目 · 个人 HTML Log</title>
<style>
:root {
--blue: #4a7cf7;
--deep: #1f3b8f;
--ink: #222;
--muted: #6b7280;
--line: #d8e0f5;
--bg-soft: #f5f8ff;
--amber: #a15c07;
--amber-bg: #fff7e6;
}
* { box-sizing: border-box; }
html { scroll-behavior: smooth; }
body {
font-family: -apple-system, BlinkMacSystemFont, "Microsoft YaHei", "PingFang SC", "Segoe UI", sans-serif;
max-width: 900px; margin: 0 auto; padding: 24px 20px 60px;
line-height: 1.75; color: var(--ink); background: #fff;
}
a { color: var(--blue); }
.back { font-size: 14px; margin: 0 0 18px; }
.kicker { font-size: 13px; letter-spacing: .08em; color: var(--blue); font-weight: 700; margin: 0; }
h1 { font-size: 34px; margin: 4px 0 6px; border-bottom: 3px solid var(--blue); padding-bottom: 10px; }
.lead { margin: 8px 0 4px; color: #444; }
.meta { color: var(--muted); font-size: 14px; margin: 0; }
nav.anchor { display: flex; flex-wrap: wrap; gap: 8px; margin: 20px 0 8px; }
nav.anchor a {
border: 1px solid var(--line); background: var(--bg-soft); border-radius: 999px;
padding: 4px 12px; font-size: 14px; text-decoration: none;
}
h2 { border-left: 5px solid var(--blue); padding-left: 10px; margin: 56px 0 14px; font-size: 26px; }
h3 { margin: 26px 0 8px; font-size: 18px; }
.hint { color: var(--muted); font-size: 14px; margin: 0 0 16px; }
.todo {
display: inline-block; background: var(--amber-bg); color: var(--amber);
border: 1px dashed #e3b04b; border-radius: 4px; padding: 0 6px; font-size: 12px;
}
.todo-line { color: #9aa3b2; font-style: italic; }
dl.facts { margin: 12px 0; }
dl.facts .fact { display: flex; gap: 12px; padding: 8px 0; border-bottom: 1px dashed var(--line); }
dl.facts dt { flex: 0 0 180px; font-weight: 700; color: var(--deep); }
dl.facts dd { margin: 0; flex: 1; }
table { border-collapse: collapse; width: 100%; margin: 12px 0; font-size: 15px; }
th, td { border: 1px solid #ccc; padding: 6px 10px; text-align: left; vertical-align: top; }
th { background: #f2f6ff; }
blockquote.pov {
margin: 12px 0; padding: 14px 18px; border-left: 4px solid var(--blue);
background: var(--bg-soft); border-radius: 0 8px 8px 0; font-size: 17px;
}
.timeline { position: relative; border-left: 3px solid var(--line); margin: 24px 0 0 6px; padding-left: 26px; }
.entry { position: relative; margin: 0 0 40px; }
.entry::before {
content: ""; position: absolute; left: -35px; top: 4px; width: 13px; height: 13px;
border-radius: 50%; background: var(--blue); border: 3px solid #fff; box-shadow: 0 0 0 2px var(--line);
}
.entry-head { display: flex; flex-wrap: wrap; align-items: center; gap: 10px; }
.slot { font-size: 20px; font-weight: 700; color: var(--deep); }
.chip { font-size: 12px; border: 1px solid var(--line); border-radius: 999px; padding: 1px 10px; color: var(--muted); }
ul.notes { margin: 8px 0; padding-left: 20px; }
ul.notes li { margin: 4px 0; }
figure.ph { margin: 12px 0; }
.ph-box {
border: 2px dashed #b9c6e6; border-radius: 8px; background: var(--bg-soft);
color: #8b96ac; padding: 28px 12px; text-align: center; font-size: 14px;
}
.ph-box code { font-size: 12px; }
figcaption { color: #666; font-size: 13px; text-align: center; margin-top: 6px; }
pre { background: #f6f8fa; border: 1px solid #dfe4ee; border-radius: 8px; padding: 14px; overflow-x: auto; }
code { font-family: Consolas, "Courier New", monospace; }
.qa { border: 1px solid var(--line); border-radius: 8px; padding: 4px 18px 10px; margin: 14px 0; }
.qa h3 { margin-top: 14px; }
footer { margin-top: 60px; border-top: 2px solid var(--line); padding-top: 4px; }
.foot { color: var(--muted); font-size: 13px; }
@media (max-width: 640px) {
dl.facts .fact { display: block; }
dl.facts dt { flex: none; }
h1 { font-size: 28px; }
}
</style>
</head>
<body id="top">

<p class="back"><a href="../">← 返回个人 HTML Log 目录</a></p>

<header>
<p class="kicker">5.5 个人 HTML Log 线上日志 · 期末答辩支撑材料</p>
<h1>期末黑客松项目</h1>
<p class="lead">我的「研发黑匣子」——从第一张草图到最后一根杜邦线，全程如实记录。</p>
<p class="meta">刘杏清 · 半导体3班 · 最后更新：2026-12-19</p>
</header>

<nav class="anchor" aria-label="本页目录">
<a href="#project-profile">01 · Project Profile</a>
<a href="#design-log">02 · Design Log</a>
<a href="#tech-stack">03 · Tech Stack &amp; Code</a>
<a href="#reflections">04 · Reflections</a>
</nav>

<main>

<!-- ============ 01 PROJECT PROFILE ============ -->
<section id="project-profile">
<h2>01 · Project Profile</h2>
<p class="hint">课程要求：项目名称、团队成员及个人在项目中的贡献、一句话产品定义（POV）。</p>

<dl class="facts">
<div class="fact"><dt>项目名称</dt><dd>湿法清洗槽（Wet Bench）· 半导体湿法清洗槽缩比模型（现成盒版）</dd></div>
</dl>

<h3>团队成员及个人在项目中的贡献</h3>
<table>
<thead>
<tr><th>成员</th><th>角色 / 分工</th><th>个人在项目中的贡献</th></tr>
</thead>
<tbody>
<tr><td>A</td><td>盒子与试水手</td><td>选透明盒、量壁厚、验漏、全程安全检查</td></tr>
<tr><td>B</td><td>建模打印手</td><td>Fusion 360 画并 3D 打印 4 个自制件：晶圆片架、可调水位夹、管卡、液位标尺</td></tr>
<tr><td>C</td><td>水电手</td><td>水路 + 接线（水泵、硅胶管、供电、信号线）</td></tr>
<tr><td>D（我）</td><td>程序手</td><td>装 Arduino 环境、上传 wet_bench.ino、串口标定 LEVEL / TD 阈值</td></tr>
<tr><td>E</td><td>讲解记录手</td><td>展板、全过程拍照、答辩主讲</td></tr>
</tbody>
</table>

<h3>一句话产品定义（POV）</h3>
<blockquote class="pov">
对于半导体工艺课程的师生来说，我们的湿法清洗槽是一个桌面级湿法清洗（RCA）流程演示装置，
它用 M03 水位传感器控制水泵、TD 水质传感器驱动 OLED 与蜂鸣器，把「自动注水 → 水位到停泵 → 浸泡 20 秒 → 水质监测」的清洗环节跑在眼前。
与只看课件的讲法不同，我们用 3D 打印自制的晶圆片架、水位夹、管卡和标尺搭出可动手演示的实物原型。
</blockquote>
<p class="hint">POV 句式：对于【谁】来说，【产品】是一个【什么品类】，它能【解决什么】。与【现有做法】不同，我们的【独特之处】。</p>

<h3>工作原理（答辩版）</h3>
<p>按开始键 → 开泵注水（M03 到线停泵）→ 浸泡 20 秒（模拟 DI 冲洗）→ TD 测电导率、与阈值比较：<b>读数低于阈值 → DI WATER OK</b>（离子达标，蜂鸣器响一声）；<b>读数高于阈值 → RINSE NEEDED</b>（离子超标，响三声提醒换水）。</p>
<figure><img src="images/principle-flow.png" alt="工作原理流程图" style="max-width:100%;border-radius:8px"><figcaption>工作原理流程图：按开始键 → 开泵注水（M03 到线停泵）→ 浸泡 20 秒 → TD 测电导率 → DI WATER OK / RINSE NEEDED</figcaption></figure>
<figure><img src="images/walk-layout-35mm.svg" alt="走线图 35mm 修正版" style="max-width:100%;border-radius:8px"><figcaption>湿法清洗槽 · 俯视摆放与走线图（35mm 修正版，水电分离）</figcaption></figure>
</section>

<!-- ============ 02 DESIGN LOG ============ -->
<section id="design-log">
<h2>02 · Design Log</h2>
<p class="hint">课程要求：周六上午、周六下午、周日早晨的设计迭代记录（文字 + 失败的草图 / 照片）。</p>

<div class="timeline">

<article class="entry" id="sat-am">
<div class="entry-head">
<span class="slot">周六上午</span>
<span class="chip">Design Iteration 01</span>
</div>
<ul class="notes">
<li><b>想法：</b>从 5 个候选（晶圆旋涂机 / 湿法清洗槽 / 厚度测量仪 / 真空吸持台）里选「湿法清洗槽 · 现成盒版」——机械最少、不用电机，靠水槽 + 水泵 + 水位 M03 / 水质 TD 传感器。</li>
<li><b>做了什么：</b>5 人分工（A 盒子与试水 · B 建模打印 · C 水电 · D 程序手（我）· E 讲解记录）；领料清单按采购总表序号列好。</li>
<li><b>失败 / 收获：</b><span class="todo">待补充</span></li>
</ul>
<figure class="ph">
<div class="ph-box">失败草图 / 照片 · 待补充<br><code>images/sat-am-01.jpg</code></div>
<figcaption>周六上午 · 失败的草图 / 照片</figcaption>
</figure>
</article>

<article class="entry" id="sat-pm">
<div class="entry-head">
<span class="slot">周六下午</span>
<span class="chip">Design Iteration 02</span>
</div>
<ul class="notes">
<li><b>想法：</b>按 5 人分工表开工：我（D 程序手）开始装开发环境。</li>
<li><b>做了什么 · 白天：</b>
<ul class="notes">
<li>Arduino IDE 2.3.11 已装；库：Adafruit GFX Library 2.0.1 + Adafruit BusIO 1.17.4 + Adafruit SSD1306 2.5.18；esp32 开发板包已装 → 选 ESP32S2 Dev Module + 选端口。</li>
<li>材料核对：ESP32-S2、M03、TD、OLED（128×64）、蜂鸣器、12V 水泵、5V 继电器、XL1509、限位开关、杜邦线都对得上；自备 12V 电源、透明收纳盒。</li>
<li><b>16:00–19:13</b> 硬件接线：16:50 剥线/接端子，19:13 给 ESP32-S2 排针插线、接继电器/传感器/OLED。</li>
<li><b>19:36</b> 多条线要接同一接口 → 改用面包板分线。</li>
</ul>
</li>
<li><b>做了什么 · 晚间：代码烧录与调试（按实际顺序）：</b>
<ol class="notes">
<li><b>上传报错</b>：Upload error: Cannot configure port… exit status 1 —— 一度以为是板子坏了。
<figure><img src="images/sat-pm-06.jpg" alt="Upload error 截图" style="max-width:100%;border-radius:8px"><figcaption>Upload error（exits status 1）</figcaption></figure></li>
<li><b>串口没读数</b> → 重读操作流程，发现 <b>USB CDC On Boot 没设 Enabled</b> → 改 Enabled，串口正常显示（LEVEL=4095 TD=4095）。
<figure><img src="images/sat-pm-07.jpg" alt="串口监视器 LEVEL=4095 TD=4095" style="max-width:100%;border-radius:8px"><figcaption>串口监视器：LEVEL=4095 TD=4095</figcaption></figure></li>
<li><b>TD 一直 4095</b> → 5V 改 3.3V 无改善 → 检查接线：<b>丝印 AO 那排排针没焊、没接</b> → 先试另外三个孔不行 → 用<b>杜邦线直接接 AO 孔</b>才正常读数。</li>
<li><b>M03 也一直 4095</b> → 查资料：<b>电容/接触式检测</b>（干=4095 / 水碰≈110 两档，不是连续水位计）→ 成功测出 LEVEL / TD。</li>
<li><b>改阈值上传</b>：LEVEL 2102 / TD 1940 填进代码 → 上传成功。
<figure><img src="images/sat-pm-08.jpg" alt="代码阈值 2102/1940" style="max-width:100%;border-radius:8px"><figcaption>代码里的实测阈值：LEVEL 2102 / TD 1940</figcaption></figure>
<figure><img src="images/sat-pm-09.jpg" alt="上传成功" style="max-width:100%;border-radius:8px"><figcaption>上传成功（Writing… Hash of data verified）</figcaption></figure></li>

</ol>
</li>
<li><b>失败 / 收获：</b>接线比预想耗时（16:00–19:13，3 小时多）；19:36 多条线同接口 → 换面包板；20:18 接口已插满接不进 → 只能剪断换线。<br><b>困难：</b>接线复杂，实际板子丝印与 AI 给的教程不同，只能照实物丝印逐脚核。</li>
</ul>
<figure><img src="images/sat-pm-01.jpg" alt="15:35 材料合照" style="max-width:100%;border-radius:8px"><figcaption>15:35 · 领到的材料合照</figcaption></figure>
<figure><img src="images/sat-pm-02.jpg" alt="16:50 接线中" style="max-width:100%;border-radius:8px"><figcaption>16:50 · 剥线 / 接端子</figcaption></figure>
<figure><img src="images/sat-pm-03.jpg" alt="19:13 接线中" style="max-width:100%;border-radius:8px"><figcaption>19:13 · 给 ESP32-S2 插线、接继电器/传感器/OLED</figcaption></figure>
<figure><img src="images/sat-pm-04.jpg" alt="19:36 面包板接线" style="max-width:100%;border-radius:8px"><figcaption>19:36 · 多条线接同一接口 → 改用面包板</figcaption></figure>
<figure><img src="images/sat-pm-05.jpg" alt="20:18 剪线返工" style="max-width:100%;border-radius:8px"><figcaption>20:18 · 接口插不下另一根线 → 剪断换线</figcaption></figure>
</article>

<article class="entry" id="sun-am">
<div class="entry-head">
<span class="slot">周日早晨</span>
<span class="chip">Design Iteration 03</span>
</div>
<ul class="notes">
<li><b>想法：</b>接着昨晚的两个遗留问题做最后联调：蜂鸣器不响、OLED 的 TD 读数不对。</li>
<li><b>做了什么：</b>
<ul class="notes">
<li><b>① 水位到后蜂鸣器没响：</b>代码只在 <b>FILL 到阈值</b>那一下 <code>buzz(1)</code>，要先按开始键（进 FILL）；若泵停、OLED 显示 SOAK 仍不响 → 查蜂鸣器接线（2 脚 +→GPIO10、−→GND；3 针 VCC→5V / I/O→GPIO10）。</li>
<li><b>② 串口 TD 读数正常、OLED 的 TD 一直 3700 不变：</b><code>render()</code> 里的二次 <code>analogRead(PIN_TD)</code> 和串口不是同一次采样 → 改成 loop 读一次、串口+OLED 共用的 <code>lastLv / lastTd</code>（wet_bench.ino 已改）。</li>
<li><b>组装与测试：</b>10:29 物料摆桌准备组装；13:22 把电路/面包板/水泵装进纸箱（电控箱），水槽放右侧，按走线图做水电分离（电子板垫高）。</li>
</ul>
</li>
<li><b>失败 / 收获：</b>两个问题都定位到了：蜂鸣器是流程/接线问题；OLED 是两次采样不同步。随后进入组装与测试。</li>
</ul>
<figure><img src="images/sun-am-01.jpg" alt="10:29 组装前桌面" style="max-width:100%;border-radius:8px"><figcaption>10:29 · 组装前：物料摆开（水槽、电路、水泵、面包板）</figcaption></figure>
<figure><img src="images/sun-am-02.jpg" alt="13:22 装进纸箱" style="max-width:100%;border-radius:8px"><figcaption>13:22 · 组装：电路/水泵装进纸箱电控箱，水槽在右（水电分离）</figcaption></figure>
</article>

</div>
</section>

<!-- ============ 03 TECH STACK & CODE ============ -->
<section id="tech-stack">
<h2>03 · Tech Stack &amp; Code</h2>
<p class="hint">课程要求：硬件清单，核心嵌入式代码片段（或 GitHub 链接）。</p>

<h3>硬件清单</h3>
<table>
<thead>
<tr><th>#</th><th>元件 / 模块</th><th>型号 / 规格</th><th>数量</th><th>用途</th></tr>
</thead>
<tbody>
<tr><td>3</td><td>ESP32 开发板</td><td>ESP32-S2</td><td>1</td><td>主控</td></tr>
<tr><td>5</td><td>水位传感器</td><td>M03</td><td>1</td><td>测水位 → 控制水泵</td></tr>
<tr><td>6</td><td>水质传感器</td><td>TD</td><td>1</td><td>测水质 → OLED / 蜂鸣</td></tr>
<tr><td>19</td><td>OLED 显示屏</td><td>0.96" I2C 128×64</td><td>1</td><td>显示水位和水质</td></tr>
<tr><td>21</td><td>有源蜂鸣器</td><td>5V</td><td>1</td><td>到位 / 报警</td></tr>
<tr><td>45</td><td>小型水泵</td><td>12V，7mm 接口</td><td>1</td><td>注水</td></tr>
<tr><td>46/47</td><td>硅胶水管</td><td>7mm / 4mm</td><td>约 40cm</td><td>水路</td></tr>
<tr><td>48</td><td>继电器模块</td><td>5V</td><td>1</td><td>ESP32 控 12V 水泵</td></tr>
<tr><td>53</td><td>M3 螺丝 + 螺母</td><td>—</td><td>少量</td><td>固定夹子 / 顶丝</td></tr>
<tr><td>54</td><td>3D 打印耗材</td><td>PLA</td><td>1</td><td>打印 4 个自制件</td></tr>
<tr><td>56</td><td>亚克力板（可选）</td><td>3mm</td><td>—</td><td>剪 2~3 片小圆片当“晶圆”</td></tr>
<tr><td>63/64</td><td>降压模块</td><td>XL1509（调 5V）</td><td>1</td><td>12V→5V 供电</td></tr>
<tr><td>65/66/67/68</td><td>杜邦线 / 电线 / DC 端子 / 船型开关</td><td>—</td><td>若干</td><td>接线与总开关</td></tr>
<tr><td>10/11</td><td>限位开关</td><td>机械 / 光电</td><td>1</td><td>当“开始”按键</td></tr>
<tr><td>—</td><td>透明直壁收纳盒（自备）</td><td>16×12×8cm</td><td>1</td><td>槽体（不打孔）</td></tr>
</tbody>
</table>

<h3>接线整合表（按器件 · 已逐项核对）</h3>
<p class="hint">每个器件接几条、接到谁。同一网络走面包板轨分线（不要往同一针里塞多根），共 39 个接点 ≈ 19–20 根杜邦线。详版：<code>接线整合表.md</code></p>
<table>
<thead><tr><th>器件</th><th>接线数</th><th>接的另一端</th></tr></thead>
<tbody>
<tr><td>12V 电源适配器</td><td>2</td><td>+ → 船型开关1；− → GND 轨</td></tr>
<tr><td>船型开关</td><td>2</td><td>1 ← 12V+；2 → 继电器 COM + XL1509 IN+</td></tr>
<tr><td>XL1509 可调降压</td><td>4</td><td>IN+ ← 开关2；IN− → GND；OUT+ → 5V 轨；OUT− → GND</td></tr>
<tr><td>5V 继电器模块</td><td>5</td><td>VCC ← 5V；GND → GND；IN ← GPIO4；COM ← 开关2；NO → 水泵+（NC 空）</td></tr>
<tr><td>小型水泵 12V</td><td>2</td><td>+ ← 继电器 NO；− → GND（12V−）</td></tr>
<tr><td>ESP32-S2 开发板</td><td>10 脚</td><td>5V/VBUS ← 5V；GND → GND；3V3 → OLED VCC+M03 VCC；GPIO1 ← M03 O；GPIO2 ← TD AO；GPIO4 → 继电器 IN；GPIO5 ← 开始键；GPIO8 → OLED SDA；GPIO9 → OLED SCL；GPIO10 → 蜂鸣器</td></tr>
<tr><td>水位传感器 M03</td><td>3</td><td>VCC ← 3V3；GND → GND；O → GPIO1</td></tr>
<tr><td>水质传感器 TD</td><td>3</td><td>VCC ← 5V；GND → GND；AO → GPIO2</td></tr>
<tr><td>OLED 0.96" I2C</td><td>4</td><td>VCC ← 3V3；GND → GND；SDA → GPIO8；SCL → GPIO9</td></tr>
<tr><td>有源蜂鸣器</td><td>2</td><td>信号 + ← GPIO10；− → GND（3 针模块：VCC→5V、GND→GND、I/O→GPIO10）</td></tr>
<tr><td>限位机械开关（开始键）</td><td>2</td><td>一端 → GPIO5；另一端 → GND</td></tr>
<tr><td>限位光电开关</td><td>0（备用）</td><td>不接；要用再接 VCC 3V3 / GND / OUT→空闲 GPIO</td></tr>
</tbody>
</table>
<ul class="notes">
<li><b>已核对：</b>引脚与 wet_bench.ino 一致（PIN_LEVEL 1 / PIN_TD 2 / PIN_RELAY 4 / PIN_START 5 / PIN_BUZZER 10 / OLED_SDA 8 / OLED_SCL 9）；7 个信号脚不重复；GND 共地 11 处；12V 只在 12V+→开关→继电器COM→NO→水泵+→12V− 走，不进 5V/ESP32。</li>
<li><b>已改的错：</b>旧文档“蜂鸣器→GPIO7”是笔误 → <b>GPIO10</b>。蜂鸣器为 3 针模块：VCC→5V / I/O→GPIO10；2 脚：+→GPIO10、−→GND。</li>
<li><b>注意：</b>M03 用 3V3 供电（模拟输出别超 3.3V）；TD 用 5V 时先量 AO ≤3.3V；共用 GND/5V/3V3 走面包板轨分线；12V 水泵主回路不走面包板。</li>
</ul>
<h3>软件 / 技术栈</h3>
<ul class="notes">
<li><b>开发环境：</b>Arduino IDE 2.x + esp32 开发板包（Espressif）</li>
<li><b>库：</b>Adafruit GFX Library、Adafruit SSD1306（OLED 驱动）</li>
<li><b>代码：</b>wet_bench.ino —— 状态机：待机 → 注水（继电器→水泵）→ 水位到阈值停泵 → 浸泡 20s → 读 TD → OLED 显示 DI WATER OK / RINSE NEEDED → 蜂鸣</li>
<li><b>标定：</b>串口 115200 看 LEVEL= / TD= 读数，改 LEVEL_THRESHOLD、TD_THRESHOLD 后重传</li>
</ul>

<h3>核心嵌入式代码片段</h3>
<pre><code>// wet_bench.ino · 核心状态机（完整版见 wet_bench.ino）
#define PIN_LEVEL  1   // M03 水位
#define PIN_TD     2   // TD 水质
#define PIN_RELAY  4   // 继电器 -> 水泵
#define PIN_START  5
#define PIN_BUZZER 10

int LEVEL_THRESHOLD = 2102;  // (4095+110)/2
int TD_THRESHOLD    = 1940;  // (3680+200)/2

enum Stage { IDLE, FILL, SOAK, READ, RESULT };

case FILL:   // 水位到阈值 -> 停泵、响一声
if (lv &lt;= LEVEL_THRESHOLD) { relay(false); buzz(1); stage = SOAK; timer = now; }   // M03 干=4095 / 湿≈110: 低=到水位
break;
case SOAK:   // 浸泡 20 秒
if (now - timer &gt;= 20000) stage = READ;
break;
case READ:   // 读 TD 水质 -> OLED 显示
lastOk = (readAvg(PIN_TD) &lt;= TD_THRESHOLD);
buzz(lastOk ? 1 : 3);  stage = RESULT;
break;</code></pre>
<p class="hint">完整代码：<code>wet_bench.ino</code>（D · 程序手）</p>

<h3>GitHub 链接</h3>
<p><span class="todo">待补充</span></p>
</section>

<!-- ============ 04 REFLECTIONS ============ -->
<section id="reflections">
<h2>04 · Reflections</h2>
<p class="hint">课程要求：遇到了什么硬核 Bug？最后是如何妥协或解决的？个人的思考？</p>

<div class="qa">
<h3>① 遇到了什么硬核 Bug？</h3>
<p>接线复杂：实际板子上的丝印与 AI 给的教程不一样——按教程对不上线，只能照着实物丝印一脚一脚重新核对。另：烧录后串口无读数——重看流程才发现 USB CDC On Boot 没设 Enabled；TD 一直 4095——5V 改 3.3V 无改善，才发现丝印 AO 那排排针没焊、没接，要用杜邦线接 AO 才有读数；M03 也一直 4095——查资料发现是电容/接触式检测（干=4095、水碰≈110 两档），不是连续水位计。还遇到：水位到后蜂鸣器没响（要先进 FILL 才会 buzz）；串口 TD 正常但 OLED 的 TD 一直 3700 不变——render() 二次 analogRead 不同步。</p>
</div>
<div class="qa">
<h3>② 最后如何妥协 / 解决？</h3>
<p>改用面包板分线（19:36），并按实物丝印逐脚重新核对接线（教程只当参考）。20:18 对插不进去的接口只能剪断换线重接。后来：USB CDC On Boot 设 Enabled；用杜邦线直接接没焊排针的 AO 孔；M03 的代码改成 <code>lv &lt;= LEVEL_THRESHOLD</code>，并填入实测阈值 LEVEL 2102 / TD 1940。蜂鸣器：代码只在 FILL 到阈值那一下 <code>buzz(1)</code>（要先按开始）；OLED TD 3700 的问题：改成 loop 读一次、lastLv/lastTd 与串口共用。</p>
</div>
<div class="qa">
<h3>③ 个人思考</h3>
<p>反思：多条线要接同一个接口、接线步骤又没放在一起做，到后面才发现接口已经插满、另一根线插不进去，只能剪断换线。以后应先把「引脚 → 线色」表列好，把共用同一接口的线一次性规划（用面包板分线、先接公共 GND/5V 轨），按统一顺序接，不能走一步看一步。<br>另一个感受：<b>软硬件的开发最好协同</b>——改代码时要检查接线接口是否有问题；如果没全程参与硬件，很难清楚问题、很难排查到底是哪一根线，重新一个个辨认会非常耗费时间。幸好我全程参与了硬件制作。</p>
</div>
</section>

</main>

<footer>
<h2>更新记录</h2>
<table>
<thead><tr><th>日期</th><th>更新内容</th></tr></thead>
<tbody>
<tr><td>2026-12-19</td><td>搭建页面骨架：Project Profile / Design Log / Tech Stack &amp; Code / Reflections 四个板块（内容待持续补充）</td></tr>
<tr><td>2026-12-19</td><td>记录期末硬件开发要求（半导体设备实物原型 · 3D 打印/激光切割自制件 · ESP32 + ≥2 传感器或执行器联动）· 选题讨论中</td></tr>
<tr><td>2026-12-19</td><td>扩充选题池：补充封装 / 前道 / 检测测试方向的候选选题</td></tr>
<tr><td>2026-12-19</td><td>确定选题「湿法清洗槽（Wet Bench）· 现成盒版」；5 人分工，我负责 D · 程序手；已写 D 任务卡 + wet_bench.ino</td></tr>

<tr><td>2026-12-19</td><td>开发板由 ESP32S3 改为 ESP32-S2：wet_bench.ino 注释、D 任务卡、硬件清单、板子选择（ESP32S2 Dev Module）已同步；引脚不变</td></tr>
<tr><td>2026-12-19</td><td>Design Log 周六下午 + Reflections 写入困难：接线复杂、实际丝印与 AI 教程不同（并记下改用面包板）</td></tr>
<tr><td>2026-12-19</td><td>Design Log 周六下午 + Reflections ③ 写入返工反思：多线同接口、步骤没放一起 → 接口插不下 → 剪断换线</td></tr>
<tr><td>2026-12-19</td><td>新增「工作原理（答辩版）」：流程图 + 文字流程（按开始键→开泵→20秒→TD 测电导率→DI WATER OK / RINSE NEEDED）</td></tr>
<tr><td>2026-12-19</td><td>新增「接线整合表（按器件）」：每个器件接线数/对方表 + 网络汇总 + 逐项核对（改正 蜂鸣器→GPIO10 等）</td></tr>
<tr><td>2026-12-20</td><td>M03 实测：干=4095（高）、手指/水碰感应区≈110（低）→ wet_bench.ino 水位比较改为 lv &lt;= LEVEL_THRESHOLD，阈值取中间 ~2000</td></tr>
<tr><td>2026-12-20</td><td>已填实测阈值：LEVEL_THRESHOLD = (4095+110)/2 = 2102（干=4095/水碰≈110，<= 判到水位）；TD_THRESHOLD = (3680+200)/2 = 1940</td></tr>
<tr><td>2026-12-20</td><td>补记晚间代码调试过程（USB CDC On Boot、AO 排针没焊用杜邦线接、M03 电容式改 &lt;=、实测阈值 2102/1940）+ 个人思考「软硬件要协同」</td></tr>
<tr><td>2026-12-20</td><td>Design Log 周六下午重排为小点结构，按叙述插入 4 张调试截图（sat-pm-06..09：上传报错→串口 4095→阈值代码→上传成功）</td></tr>
<tr><td>2026-12-20</td><td>补记后续小坑：蜂鸣器不响（只在 FILL buzz(1)）；OLED TD 一直3700→render 改用 loop 的 lastLv/lastTd 共用；并重新生成正式版 README/index</td></tr>
<tr><td>2026-12-20</td><td>把「后续两个小坑」从周六下午移到周日早晨（Design Iteration 03）</td></tr>
<tr><td>2026-12-20</td><td>周日早晨新增「组装与测试」：10:29 物料摆桌、13:22 装进纸箱（水电分离）→ 新增 sun-am-01/02 图</td></tr>
<tr><td>2026-12-20</td><td>新增 35mm 修正版走线图（walk-layout-35mm.svg）：原 45mm 标注全改 35mm，放在工作原理下</td></tr></tbody>
</table>
<p class="foot">本页为「5.5 个人 HTML Log 线上日志」的期末黑客松项目部分 · 持续记录中</p>
<p><a href="#top">↑ 回到顶部</a></p>
</footer>

</body>
</html>
