# 课程日志正文。构建脚本会把它包进统一页头页脚。
# 所有课程日志的日期都只写到“2026 秋 / 第 N 次课”，不编造具体日期。

WEEKS = [
    {
        "num": "00",
        "title": "我是谁：先把自己放进来",
        "card": "会写代码，但想把代码变成能摸到的东西。",
        "meta": "第 00 次课 · 2026 秋",
        "lead": "我是潘星宇，软件 3 班。会写代码，但在这门课之前，我很少把一个想法真的做成可以拿在手里的东西。",
        "body": r"""
<p>我选这门课的原因很直接：我想知道自己写的代码，能不能离开屏幕。不是做一个网页，也不是一个只能在电脑上跑的脚本，而是一个有重量、有尺寸、有手感的东西。</p>
<ul class="points">
  <li><span class="n">01</span><div><strong>我的起点</strong><p>会写代码，缺少硬件经验；知道 3D 打印这个词，但不知道一个模型从想法到打印要经过哪些判断。</p></div></li>
  <li><span class="n">02</span><div><strong>我想练什么</strong><p>不是某一种软件，而是从“有人需要”到“东西能用”的完整过程：需求、结构、制造、代码、测试。</p></div></li>
  <li><span class="n">03</span><div><strong>学期目标</strong><p>期末做一个我自己会用、也愿意拿给别人看的小工具。它不需要很大，但要真的解决问题。</p></div></li>
</ul>
<h2>第一个改变</h2>
<p>以前拿到一个想法，我的第一反应是打开编辑器。现在会先问：它有多大？谁拿得动？放在哪里？用什么做？这些问题听起来很朴素，但它们会直接决定一个想法最后是“看起来能做”，还是“真的能做”。</p>
<p>这也解释了为什么我最后选了夹桌式扫描支架：它很小，但它同时需要结构、打印、手机和一段图像处理脚本。每一项都不深，合在一起刚好能把我这学期学到的东西串起来。</p>
<div class="pullquote">先把东西做出来，再谈它是不是好作品。<cite>—— 这门课给我的第一个提醒</cite></div>
"""
    },
    {
        "num": "01",
        "title": "什么是创客：先做，再解释",
        "card": "开源、分享、自己动手；先让一个粗糙版本跑起来。",
        "meta": "第 01 次课 · 2026 秋",
        "lead": "创客不是“发明家”的同义词。它更像一种工作方式：把问题拆开，用手边的工具做出一个能运行的版本，再把过程交给别人。",
        "body": r"""
<p>第一节课让我记住的不是某个工具，而是“开源”和“分享”这两个词。以前我以为开源就是免费下载别人的东西；现在更愿意把它理解成：你把修改权也交出去，让别人能接着做。</p>
<ul class="points">
  <li><span class="n">01</span><div><strong>开源不是免费</strong><p>它允许别人打开、理解、修改。一个项目如果只能运行、不能修改，就很难真正变成别人的工具。</p></div></li>
  <li><span class="n">02</span><div><strong>分享是过程的一部分</strong><p>发布模型、记录失败、写清楚参数，和把东西做出来同样重要。别人能复现，作品才开始有公共价值。</p></div></li>
  <li><span class="n">03</span><div><strong>粗糙版本比完美设想有用</strong><p>先让它在桌上跑起来，再看哪里失败；这比在脑子里把每个细节想完美更接近真实。</p></div></li>
</ul>
<h2>这门课想要的东西</h2>
<p>我在课程里逐渐意识到，做一个“创客项目”不一定要有很新的技术。把一张纸拍正、把一根线理好、把一个夹子做得不刮桌子，这些事情都很小，但都需要设计。</p>
<p>中期项目是一个很典型的例子：它先有一个好玩的技术外壳，然后才去找使用场景。它让我开心，也让我在期末想反过来试一次：先问清楚一个人每天在做什么，再决定技术要不要出现。</p>
<div class="pullquote">做出来，才有资格被讨论。<cite>—— 关于原型的态度</cite></div>
"""
    },
    {
        "num": "02",
        "title": "Git：让过程可以被回看",
        "card": "空仓库里的第一条提交，决定了后面的项目怎么长出来。",
        "meta": "第 02 次课 · 2026 秋",
        "lead": "仓库不会自己长出项目。空仓库只会把所有“还没做”留在原地，直到你写出第一条提交。",
        "body": r"""
<p>这次做个人日志和 ScanFold 时，仓库一开始是空的。没有 README，没有目录，没有一条历史。第一件事不是写页面，而是决定这些东西怎么放：网站放哪里，硬件的模型放哪里，软件的测试放哪里。</p>
<div class="codebox"><span class="code-label">终端 / 从空仓库开始</span><pre><code>git init
git add .
git status
git commit -m "first: scaffold site, models and scan script"</code></pre></div>
<ul class="points">
  <li><span class="n">01</span><div><strong>第一条提交</strong><p>它不是“完成”，而是把起点固定下来。后面的每一次修改，都能和这个起点比较。</p></div></li>
  <li><span class="n">02</span><div><strong>提交信息写“为什么”</strong><p>“改了什么”看文件就知道；“为什么改”只有当时的自己知道。提交信息是写给未来自己的。</p></div></li>
  <li><span class="n">03</span><div><strong>目录结构也是作品的一部分</strong><p>把硬件、软件、网站、文档分开，别人打开仓库时才知道从哪里看起。</p></div></li>
</ul>
<h2>配置也会变成门槛</h2>
<p>本地身份、远程地址、HTTPS 证书、空仓库的默认分支——这些东西都不难，但如果不顺，你会误以为项目本身很难。把它们处理好之后，Git 才变回一个工具：它让我可以放心地改，因为我知道可以回退、可以比较、可以说明。</p>
<p>现在回头看，仓库里记录的不只是代码，还有我怎么从一个模糊的想法，走到一个能打开、能运行、能检查的交付物。</p>
<div class="pullquote">把过程也管起来，成品才不会只剩一个孤零零的文件。<cite>—— Git 这门课真正给我的东西</cite></div>
"""
    },
    {
        "num": "03",
        "title": "3D 设计：把约束写进参数",
        "card": "盘面、手机宽度、桌板厚度；先算清楚，再画形状。",
        "meta": "第 03 次课 · 2026 秋",
        "lead": "3D 设计不是先画一个漂亮的形状，而是先把打印机、手机和桌面的大小写清楚。",
        "body": r"""
<p>这次我用的不是鼠标拖出来的模型，而是一个参数化的 Python 建模脚本：改一个尺寸，零件跟着变，再重新导出 STL。它更像一段会生成实体的代码，和这门课的名字刚好对上。</p>
<div class="table-wrap"><table class="data-table">
  <thead><tr><th>参数</th><th>取值</th><th>它约束了什么</th></tr></thead>
  <tbody>
    <tr><td>桌板厚度</td><td>15–40 mm</td><td>C 形夹的开口和压脚行程</td></tr>
    <tr><td>手机宽度</td><td>65–95 mm</td><td>手机桥和两条侧轨的滑动范围</td></tr>
    <tr><td>打印机盘面</td><td>180 mm</td><td>立柱、横臂、手机桥都要分段或缩短</td></tr>
    <tr><td>立柱</td><td>2 × 140 mm</td><td>总高 402 mm，镜头高度约 288 mm</td></tr>
    <tr><td>悬臂</td><td>210 mm</td><td>手机能伸到纸面中心上方</td></tr>
    <tr><td>单边配合间隙</td><td>0.3 mm</td><td>套筒、接头、手机桥的插接</td></tr>
  </tbody>
</table></div>
<ul class="points">
  <li><span class="n">01</span><div><strong>先决定“什么会变”</strong><p>手机宽度、桌板厚度、盘面大小是会变的；墙厚、柱子的截面、螺母槽的位置相对稳定。</p></div></li>
  <li><span class="n">02</span><div><strong>把间隙单独写出来</strong><p>0.3 mm 不是审美，是给打印机的余量。它必须是一个参数，而不是散落在每个草图里的“差不多”。</p></div></li>
  <li><span class="n">03</span><div><strong>让零件可以重生成</strong><p>结构不是一次性画完的；改完参数，所有相关尺寸应该一起更新，而不是靠记忆去补。</p></div></li>
</ul>
<h2>参数化不是炫技</h2>
<p>它最大的好处是让我敢改。中期做外壳时，改一次尺寸就要重新画一遍；这次改立柱长度、改手机桥宽度，只要改变量，重新跑脚本，STL 和检查表一起更新。</p>
<p>当然，参数化不能代替实物测试。0.3 mm 的间隙只是一个假设，真正的手感要打印出来才知道。</p>
<div class="pullquote">参数不是装饰，它是我把物理约束写进代码的方式。<cite>—— 对“参数化建模”的理解</cite></div>
"""
    },
    {
        "num": "04",
        "title": "3D 打印：让零件躺在它该躺的地方",
        "card": "打印姿态、悬垂和床面；数字检查能做什么、不能做什么。",
        "meta": "第 04 次课 · 2026 秋",
        "lead": "打印姿态不是切片软件的选择题，是设计者要提前想好的事。",
        "body": r"""
<p>模型能在屏幕上闭合，不代表它能在床上站住。一个外壳如果在原先姿态下有一条很长的悬空边，切片软件会提醒你加支撑；但更好的做法是回去改设计，让零件换一个躺法。</p>
<ul class="points">
  <li><span class="n">01</span><div><strong>夹桌底座侧躺</strong><p>C 形截面落在床面，避免上夹臂悬空。代价是原来的 x 方向变成竖直方向，零件高度增加。</p></div></li>
  <li><span class="n">02</span><div><strong>第二段手臂翻面</strong><p>让原先朝下的插座朝上，减少内部桥接；翻面后零件几何不变，只是打印姿态变了。</p></div></li>
  <li><span class="n">03</span><div><strong>接头用套筒</strong><p>两段方管之间用内部套筒和 M3 螺丝连接，不把接头做成大悬臂；套筒单独打印，也好替换。</p></div></li>
</ul>
<h2>数字检查与真实打印之间</h2>
<p>我写了一个检查脚本，把每个零件单独导出成打印姿态，检查水密性、体积、包围盒、z_min 和 180 mm 床面限制。结果是 14 个打印件全部通过几何检查，最大件是 160 mm 的手机桥。</p>
<p>但我要把话说清楚：这只是数字检查。没有实物打印，就没有资格说“打印成功”。层间强度、孔的公差、套筒的松紧、夹子夹紧桌板后的形变，都还没有被验证。</p>
<figure class="figure">
  <img src="assets/img/final/clamp.jpg" alt="夹桌底座、底座和立柱下段的数字渲染图" loading="lazy">
  <figcaption><span>夹桌底座与立柱插座。数字渲染，不是实物照片。</span><span class="fig-tag">数字渲染 / 未打印</span></figcaption>
</figure>
<h2>如果明天能打印</h2>
<p>我会先打一个接头和一段柱子，确认 0.3 mm 间隙是否合适；再打夹体和底座，试夹 15 mm、30 mm、40 mm 三种桌板；最后才是横臂和手机桥。打印顺序应该从最影响装配的配合面开始，而不是从最大最好看的件开始。</p>
<div class="pullquote">先让零件躺对，再让切片软件说话。<cite>—— 这学期对打印姿态的理解</cite></div>
"""
    },
    {
        "num": "05",
        "title": "电子焊接：焊点是一个很小的承诺",
        "card": "先加热焊盘和引脚，再送锡；焊点要小、亮、圆润。",
        "meta": "第 05 次课 · 2026 秋",
        "lead": "一个焊点不亮，整块板都不说话。",
        "body": r"""
<p>焊接课让我第一次对“连接”这件事有手感：不是把线缠在一起，而是让两个金属表面真正成为一块。一个焊点从外面看只是一个小亮点，但它决定了整块板能不能工作。</p>
<ul class="points">
  <li><span class="n">01</span><div><strong>先加热，再送锡</strong><p>焊盘和引脚都要热，锡才会自己流进去；把锡先堆在烙铁上再碰过去，很容易做成虚焊。</p></div></li>
  <li><span class="n">02</span><div><strong>焊点要小、亮、圆润</strong><p>大而虚的焊点看起来结实，其实很脆；小、亮、像一个小圆锥的焊点更可靠。</p></div></li>
  <li><span class="n">03</span><div><strong>飞线是原型的胶带</strong><p>在面包板或飞线阶段，改线速度比“做得漂亮”重要；但它不应该成为最终交付的方式。</p></div></li>
</ul>
<div class="figure-row">
  <figure>
    <img src="assets/img/course/soldering-01.jpg" alt="绿色洞洞板上的焊接练习焊点" loading="lazy">
    <figcaption>焊接练习：绿色洞洞板上的几个练习焊点；不是中期项目的成品。</figcaption>
  </figure>
  <figure>
    <img src="assets/img/course/soldering-02.jpg" alt="另一角度拍摄的洞洞板焊接练习" loading="lazy">
    <figcaption>换一个角度看焊点：有的还挂着未剪的引脚，焊点大小也不完全一样。</figcaption>
  </figure>
</div>
<h2>为什么期末没有电子件</h2>
<p>中期项目主要用面包板，因为要反复改线；期末项目干脆把电子部分拿掉了。这不是逃避焊接，而是这次的问题不需要一块板：手机本身就是相机和计算平台，支架只需要把它的位置固定住。</p>
<p>但我对“可拆”和“可修”的看法变了：一个作品如果坏了不能修，它就不是一个工具。夹体和立柱用螺丝连接、套筒可以替换、手机桥可以单独取下——这些结构决定都是为了以后能修。</p>
<div class="pullquote">焊点是一个很小的承诺：你说它会通，它就必须通。<cite>—— 对连接的理解</cite></div>
"""
    },
    {
        "num": "06",
        "title": "嵌入式计算：代码让引脚有了动作",
        "card": "GPIO、状态机和睡眠电流；计算放在哪里，是设计问题。",
        "meta": "第 06 次课 · 2026 秋",
        "lead": "在单片机里，代码不是屏幕上的一行字，它是引脚上的电压。",
        "body": r"""
<p>嵌入式计算课把“程序”变成了一个看得见的东西：你写一行，引脚就变高、变低；你写一个延时，灯就亮得更久。对一个从纯软件背景来的人，这种因果关系很新鲜。</p>
<ul class="points">
  <li><span class="n">01</span><div><strong>GPIO 只有高低电平</strong><p>复杂的功能是从最简单的电平开始组合的；按钮去抖、灯的状态、传感器读数，底层都是时间和电平。</p></div></li>
  <li><span class="n">02</span><div><strong>状态机让行为可查</strong><p>“按下之后发生什么”如果能画成状态和出边，就不容易漏掉超时、重复触发和退出条件。</p></div></li>
  <li><span class="n">03</span><div><strong>低功耗是基本功</strong><p>睡眠电流比主循环更值得关注；一个电池产品如果只会“一直开着”，它就不是一个能带出门的产品。</p></div></li>
</ul>
<h2>期末的“计算”放在哪里</h2>
<p>期末项目没有加 MCU。手机本身是一台足够强的计算机：它负责拍照，脚本负责图像处理。我要用 3D 打印解决的是手机每次停在哪里、离纸多远的问题。少一个电子模块，少一层故障来源。</p>
<p>这是一种取舍，不是退步。如果下一版要加补光，我可能会加一块很小的板；但前提是它真的让扫描更好，而不是为了让项目“看起来更像硬件”。</p>
<div class="pullquote">不是每个项目都需要一块板；但每个项目都需要想清楚“计算”放在哪里。<cite>—— 期末项目的一个设计决定</cite></div>
"""
    },
    {
        "num": "07",
        "title": "中期项目：一台闹着玩的测谎仪",
        "card": "两个按钮、两个灯、一个面包板；它测的是谁先笑。",
        "meta": "第 07 次课 · 2026 秋",
        "lead": "它测不了谎，它测的是谁先愿意问出下一个问题。",
        "body": r"""
<p>中期做的是一个闹着玩的测谎仪：两个按钮、两个灯、一块面包板和一个能判断顺序的控制部分。一个人提问，一个人回答，另一个人按“真”或“假”，对应的灯亮起来。</p>
<figure class="figure">
  <img src="assets/img/midterm/midterm-02.jpg" alt="中期项目实拍：白色盒盖上的 TRUTH/LIE 刻字、两个灯孔和从后方露出的面包板" loading="lazy">
  <figcaption><span>中期实拍：盒盖、TRUTH/LIE 刻字、两个灯孔和面包板。照片里灯和按钮没有全部装回。</span><span class="fig-tag">实拍</span></figcaption>
</figure>
<ul class="points">
  <li><span class="n">01</span><div><strong>两个按钮</strong><p>一个代表“真”，一个代表“假”；按钮要能按到，而且不能装在盒子里面。</p></div></li>
  <li><span class="n">02</span><div><strong>两个灯</strong><p>一个写 TRUTH，一个写 LIE；结果要一眼看得见，而不是看串口输出。</p></div></li>
  <li><span class="n">03</span><div><strong>一块面包板</strong><p>它是原型，也是可修改的接口；外壳必须能打开、能让线进出、能让板子露出来一半。</p></div></li>
</ul>
<h2>它其实没有回答“真假”</h2>
<p>它没有测汗、没有测心率、没有测微表情。它只是一个课堂里的互动道具：让两个人在问问题的时候，多一个可以按的东西。它的价值在“现场”，不在“准确”。</p>
<p>我那时更在意“它能不能工作”，而不是“谁会需要它”。这个反思直接影响了期末：这次我先问自己“哪件事每天都在发生”，再决定做什么。我的答案是：把纸质作业和笔记拍下来，然后花很多时间把照片处理成一张能看的纸。</p>
<p><a class="arrow-link" href="midterm.html">看中期项目完整记录 →</a></p>
<div class="pullquote">好玩是入口，但只停在好玩，就还没有走到产品。<cite>—— 从 07 到 11 的转折</cite></div>
"""
    },
    {
        "num": "08",
        "title": "PCB 设计：把飞线收进一张板",
        "card": "封装、地、回路；打样前的检查比打样后的返工便宜。",
        "meta": "第 08 次课 · 2026 秋",
        "lead": "原理图是逻辑，PCB 是物理；中间隔着封装、布线、过孔和地。",
        "body": r"""
<p>PCB 设计课把“电路图”变成了一个要制造的东西。原理图里一根线，到了 PCB 上就变成有宽度、有位置、有回路路径的铜；一旦做错，改起来不是改一行代码，而是重新打样。</p>
<ul class="points">
  <li><span class="n">01</span><div><strong>先确认封装</strong><p>器件能不能焊上去，先看封装和焊盘，而不是看原理图符号对不对。</p></div></li>
  <li><span class="n">02</span><div><strong>地要短，回路要小</strong><p>电源和地去的时候，信号才有地方回；最小回路的习惯越早养成越好。</p></div></li>
  <li><span class="n">03</span><div><strong>打样前检查</strong><p>DRC 只能发现规则问题，不能发现“根本不该这样设计”；两者都要看。</p></div></li>
</ul>
<h2>期末为什么没有 PCB</h2>
<p>期末项目没有用 PCB，因为我没有电子部分。这不是对 PCB 的否定：如果下一版要加一个补光灯，我可能会做一块很小的板，USB 供电、MOS 管、几个 LED；但那是下一版，不是这一版。</p>
<p>PCB 课让我更理解“把一件事收进一个可制造的边界”有多难。3D 打印也一样：打印件不是越自由越好，它也要被盘面、层高、支撑和装配顺序约束。</p>
<div class="pullquote">PCB 把想清楚的事情，变成一张可以制造的图。<cite>—— 对 PCB 的理解</cite></div>
"""
    },
    {
        "num": "09",
        "title": "激光切割：二维的刀，切出三维的装配",
        "card": "材料有厚度，设计也要有厚度；不是所有结构都该用 3D 打印。",
        "meta": "第 09 次课 · 2026 秋",
        "lead": "激光切的是二维轮廓，但装配关系仍然是三维的。",
        "body": r"""
<p>激光切割课让我第一次认真看“板厚”这件事。一个榫头如果按 3 mm 的板设计，实际板厚是 2.8 mm，它可能就松了；如果实际是 3.2 mm，它可能就塞不进去。二维图纸上看起来只是两条线，装配时却是手感。</p>
<ul class="points">
  <li><span class="n">01</span><div><strong>材料有厚度</strong><p>榫卯、卡扣、插槽都要按实际板厚补偿；不能只按中线画。</p></div></li>
  <li><span class="n">02</span><div><strong>参数靠试</strong><p>功率、速度、焦距、材料，任何一个变了都要重新看；切穿和切糊之间常常只差一点点。</p></div></li>
  <li><span class="n">03</span><div><strong>工艺有形状语言</strong><p>薄板适合底板、支架、外壳；不适合一次做出三个方向的滑动。3D 打印适合夹、转、滑，但也要付出打印时间和悬垂的代价。</p></div></li>
</ul>
<h2>这次为什么是 3D 打印</h2>
<p>期末的夹桌底座、立柱和横臂需要三个方向的连接：夹、转、滑。用激光切割也能做，但会变成一堆板子、榫头和螺丝；3D 打印可以把这些连接直接长在一个零件里。这不是说 3D 打印更好，而是说这次的结构更像“零件”而不是“板子”。</p>
<div class="pullquote">工具没有高低，只有合不合适。<cite>—— 工艺选择的体会</cite></div>
"""
    },
    {
        "num": "10",
        "title": "设计思维：先说人话，再谈方案",
        "card": "“做一个支架”是方案，“他每次把纸拍歪”才是问题。",
        "meta": "第 10 次课 · 2026 秋",
        "lead": "“做一个支架”是方案，“他每次把纸拍歪”才是问题。",
        "body": r"""
<p>设计思维课里，最难的不是画流程图，而是忍住不先说方案。我们很容易一听到问题就开始想“我可以做一个什么”，但用户真正卡住的地方，往往和我们第一反应不一样。</p>
<ul class="points">
  <li><span class="n">01</span><div><strong>共情不是问“你想要什么”</strong><p>而是看他现在怎么做、在哪一步停下来、为什么不用更简单的办法。</p></div></li>
  <li><span class="n">02</span><div><strong>定义问题要写出现状与目标</strong><p>不是“做一个扫描仪”，而是“在 10 秒内把一张 A4 拍正”；有了目标，方案才有比较的标准。</p></div></li>
  <li><span class="n">03</span><div><strong>原型越快，越早发现错</strong><p>测试不是最后一步；一个能被拿在手里看的粗糙原型，比十页方案更容易暴露问题。</p></div></li>
</ul>
<h2>我做得还不够的地方</h2>
<p>中期项目我先有技术、再找场景；期末想反过来，但也没有做正式的用户访谈。这里的“用户”首先是我自己：一个每天要拍纸质作业、笔记和收据的学生。这是这个项目最大的未完成。</p>
<p>下一步不是加功能，而是找 3 个每天需要拍纸的同学，看他们怎么拍、拍完怎么处理、会不会真的把支架放在桌上。如果他们不用，问题可能不在支架，而在我定义的问题里。</p>
<div class="pullquote">先说人话，再谈方案。<cite>—— 设计思维课最有用的一句话</cite></div>
"""
    },
    {
        "num": "11",
        "title": "期末项目：把桌面变成扫描仪",
        "card": "折页 ScanFold：夹桌式俯拍支架 + 一份会找边的扫描脚本。",
        "meta": "第 11 次课 · 2026 秋",
        "lead": "折页 ScanFold 把“拍纸”这件事拆成两半：一半交给打印结构，一半交给代码。",
        "body": r"""
<p>期末项目叫折页 ScanFold：一套夹在桌边的 3D 打印俯拍支架，加上一个 Python 扫描脚本。支架把手机固定在纸张上方，脚本把拍到的照片拉正、去阴影、导出成纸。</p>
<figure class="figure">
  <img src="assets/img/final/inuse.jpg" alt="折页 ScanFold 使用场景数字渲染：夹桌支架、手机和 A4 纸张" loading="lazy">
  <figcaption><span>使用场景：夹桌、立柱、横臂、手机桥、A4 纸。数字渲染，不是实物照片。</span><span class="fig-tag">数字渲染 / 未打印</span></figcaption>
</figure>
<ul class="points">
  <li><span class="n">01</span><div><strong>夹桌，不占桌面</strong><p>C 形夹适配 15–40 mm 桌板；底座、立柱、横臂都可以拆开。</p></div></li>
  <li><span class="n">02</span><div><strong>手机桥适配 65–95 mm</strong><p>两条侧轨沿长槽滑动；手机竖装，摄像头下方留空。</p></div></li>
  <li><span class="n">03</span><div><strong>镜头高度约 288 mm</strong><p>按 1× 主摄的保守视场估算，A4 的四边都有余量。</p></div></li>
  <li><span class="n">04</span><div><strong>脚本负责纸</strong><p>找四角、透视拉正、白平衡、去阴影、300 dpi，可合并多页 PDF。</p></div></li>
</ul>
<p><a class="arrow-link" href="final.html">看期末项目完整记录 →</a></p>
<div class="pullquote">从代码到实物，中间隔着的不是一个模型，而是一连串具体的选择。<cite>—— 学期末的体会</cite></div>
"""
    },
]

INDEX = r"""
<section class="hero container">
  <div class="hero-copy">
    <p class="kicker">从代码到实物 / 期末项目 / COM2026</p>
    <h1 class="hero-title"><span>折页</span><em>ScanFold</em></h1>
    <p class="hero-lead">一台夹在桌边的手机扫描仪。</p>
    <p class="hero-text">手举着手机拍纸，每次都要重新找角度。折页把手机固定在桌边，把“拍正”交给结构，把“变白、变平、变清晰”交给脚本。</p>
    <div class="hero-actions">
      <a class="btn btn-primary" href="final.html">看期末项目 <span>↗</span></a>
      <a class="btn btn-ghost" href="course.html">看完整课程日志</a>
    </div>
    <div class="hero-note">
      <span class="chip">3D 打印结构</span>
      <span class="chip green">Python 扫描脚本</span>
      <span class="chip pending">数字样机 · 未实物打印</span>
    </div>
  </div>
  <figure class="hero-figure" data-reveal>
    <img src="assets/img/final/hero.jpg" alt="折页 ScanFold 手机俯拍支架的数字渲染图" fetchpriority="high">
    <figcaption><span>折页 ScanFold / 数字样机渲染</span><span class="stamp">非实物照片</span></figcaption>
  </figure>
</section>

<div class="container">
  <div class="status-panel" data-reveal>
    <p><strong>当前状态：</strong>数字样机、14 个打印件、扫描脚本和合成测试完成；实物打印还没有进行。</p>
    <a class="arrow-link" href="final.html#unfinished">为什么、还差什么 ↓</a>
  </div>
</div>

<section class="container">
  <div class="section-head" data-reveal>
    <div>
      <p class="section-label">Current project / 期末</p>
      <h2>把纸拍成一张纸</h2>
    </div>
    <a class="arrow-link" href="final.html">完整记录 ↗</a>
  </div>
  <div class="project-band" data-reveal>
    <figure>
      <img src="assets/img/final/inuse.jpg" alt="折页 ScanFold 在桌面上的使用场景数字渲染" loading="lazy">
      <figcaption>使用场景数字渲染：夹桌支架、手机和 A4 纸；不是实物照片。</figcaption>
    </figure>
    <div class="project-copy">
      <span class="section-label">ScanFold / 折页</span>
      <p class="big">支架负责位置，脚本负责纸。</p>
      <p>手机竖装后，镜头停在纸面上方约 288 mm。两条侧轨把 65–95 mm 宽的手机夹在中间，摄像头区域留空；横臂可以折下，立柱可以拆成两段。</p>
      <ul class="clean-list">
        <li><strong>夹桌式</strong>不占桌面，适配 15–40 mm 桌板；C 形夹的压脚可调。</li>
        <li><strong>可折叠</strong>横臂通过打印铰链折下；立柱与底座用套筒和螺丝连接。</li>
        <li><strong>可扫描</strong>Python 脚本找四角、透视拉正、去阴影、输出 300 dpi 和 PDF。</li>
      </ul>
      <a class="arrow-link" href="final.html">看结构、打印检查和扫描测试 →</a>
    </div>
  </div>
</section>

<section class="container">
  <div class="section-head" data-reveal>
    <div>
      <p class="section-label">Course log / 12 次课</p>
      <h2>十二次课，最后收敛成一件东西</h2>
    </div>
    <p>从“什么是创客”到“把桌面变成扫描仪”，中间是模型、打印、焊接、嵌入、PCB、激光和设计思维。点击任何一章看完整记录。</p>
  </div>
  <div class="log-grid" data-reveal>
    {{LOG_CARDS}}
  </div>
</section>

<section class="container">
  <div class="lie-grid" data-reveal>
    <figure>
      <img src="assets/img/midterm/midterm-02.jpg" alt="中期项目实拍：白色盒盖、TRUTH/LIE 刻字、两个灯孔和面包板" loading="lazy">
      <figcaption>中期实拍：盒盖与面包板；照片里灯和按钮没有全部装回。</figcaption>
    </figure>
    <div>
      <p class="section-label">Midterm / 07</p>
      <h2>一台闹着玩的测谎仪</h2>
      <p>它测不了谎，它测的是谁先愿意问出下一个问题。中期项目让我先做了一个“好玩”的东西，然后在期末学会问：谁会在什么时候需要它？</p>
      <p><a class="arrow-link" href="midterm.html">看中期项目记录 →</a></p>
    </div>
  </div>
</section>

<section class="container">
  <div class="callout" data-reveal>
    <p class="callout-title">关于这份记录，三个诚实的标记</p>
    <p><strong>数字渲染</strong>：产品图和场景图来自 STL，不是实物照片。<strong>合成测试</strong>：扫描测试使用脚本生成的纸张照片，不是手机实拍。<strong>未实物打印</strong>：14 个打印件已经通过水密性、床面和视野检查，但还没有真正上机。</p>
  </div>
</section>
"""

COURSE = r"""
<div class="course-hero container">
  <p class="kicker">Course log / 2026 秋</p>
  <h1>十二次课，<br>一条从看懂到做出来的路。</h1>
  <div class="course-intro">
    <p class="lead">每一页只记我真正带走的东西：一个概念、一次失败、一个后来用上的判断。期末项目不是突然出现的，它从这些课里一点点长出来。</p>
    <p class="small muted">从 00 到 11，课程日志按时间排列。07 是中期测谎仪，11 是期末折页。</p>
  </div>
</div>
<div class="container">
  <div class="stages" data-reveal>
    <div class="stage"><span>01 / 看</span><h3>看见</h3><p>什么是创客、Git、把过程当成作品。</p></div>
    <div class="stage"><span>02 / 拆</span><h3>拆开</h3><p>3D 设计、3D 打印、焊接、嵌入式。</p></div>
    <div class="stage"><span>03 / 试</span><h3>试错</h3><p>中期项目、PCB、激光切割、设计思维。</p></div>
    <div class="stage"><span>04 / 收</span><h3>交付</h3><p>期末折页：把前面所有东西收进一个工具。</p></div>
  </div>
  <div class="timeline" data-reveal>
    {{TIMELINE}}
  </div>
  <div class="callout ok">
    <p class="callout-title">这门课最后留在手里的东西</p>
    <p>不是一个单独很厉害的技能，而是做东西的顺序：先看人，再写约束；先做粗糙原型，再谈完成；先把过程写下来，再谈结果。</p>
  </div>
</div>
"""
