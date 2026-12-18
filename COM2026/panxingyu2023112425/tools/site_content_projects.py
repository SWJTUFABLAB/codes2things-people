# 期中、期末与总结的正文。
# 这些页面由 build_site.py 统一包进页头页脚。

MIDTERM = r"""
<div class="page-head container">
  <div class="chapter-watermark">07</div>
  <p class="kicker">Midterm / 中期创客项目</p>
  <div class="entry-meta"><span>闹着玩的测谎仪</span><span class="dot"></span><span>课堂互动装置</span><span class="dot"></span><span>2026 秋</span></div>
  <h1>一台闹着玩的测谎仪</h1>
  <p class="lead">它测不了谎。它测的是谁先愿意问出下一个问题。</p>
</div>

<div class="narrow">
  <div class="status-panel">
    <p><strong>素材状态：</strong>已补入 2 张实拍照片；照片记录的是盒盖与面包板，灯、按钮和控制部分没有全部拍进来。互动视频仍待补。</p>
    <a class="arrow-link" href="#midterm-material">看还缺什么 ↓</a>
  </div>
</div>

<article class="narrow article-body">
  <h2>它其实怎么工作</h2>
  <p>这是一个很小的课堂互动装置：两个按钮、两个灯、一块面包板，以及一块在中间做判断的控制部分。设计上，一个人提问，一个人回答，另一个人按“真”或“假”；对应的灯亮起来，现场就有了一个可以围绕它继续对话的东西。</p>
  <p>它没有测汗、没有测心率、没有测微表情。它不负责辨认真假，它负责让两个人愿意互相问一个问题。这个定位很重要——如果把它当成仪器，它是不合格的；如果把它当成一个互动道具，它刚刚好。</p>
  <div class="figure-row">
    <figure>
      <img src="assets/img/midterm/midterm-01.jpg" alt="中期项目实拍：白色盒盖正面，TRUTH/LIE 凹刻字与两个灯孔" loading="lazy">
      <figcaption>盒盖正面：TRUTH / LIE 是凹刻字，两个圆孔是灯位；照片里灯还没有装回。</figcaption>
    </figure>
    <figure>
      <img src="assets/img/midterm/midterm-02.jpg" alt="中期项目实拍：盒盖与从后方露出的面包板、红绿跳线" loading="lazy">
      <figcaption>背面接线：面包板从盒盖后方露出，红 / 绿跳线接入；按钮没有全部拍进来。</figcaption>
    </figure>
  </div>
  <div class="callout">
    <p class="callout-title">照片记录到哪里</p>
    <p>照片能证明盒盖、刻字、灯孔和面包板的存在；灯、按钮、控制部分没有全部装回，所以这里的“怎么工作”是设计意图，不是“已经完成”的证据。</p>
  </div>

  <h2>外壳要服从的四条约束</h2>
  <ul class="points">
    <li><span class="n">01</span><div><strong>要能打开</strong><p>面包板和线是原型的一部分，后面还可能改接线；外壳不能是一次性封死的。</p></div></li>
    <li><span class="n">02</span><div><strong>面包板要露出来</strong><p>按钮要能按，飞线要能插；不是把整块板藏进盒子就结束了。</p></div></li>
    <li><span class="n">03</span><div><strong>灯要看得见</strong><p>结果是给现场的人看的，不是给串口监视器看的；灯孔和字需要一起考虑。</p></div></li>
    <li><span class="n">04</span><div><strong>要能站在桌上</strong><p>它会被拿起来、放下、传给下一个人；外壳底部的稳定性也是需求。</p></div></li>
  </ul>
  <p>这些约束和“做一个漂亮盒子”是两回事。它们会直接决定开口位置、盖子的连接方式和零件数量。中期的很多时间花在“怎么让它还能改”上，而不是“怎么让它看起来像成品”。</p>

  <h2>它其实是一个社交道具</h2>
  <p>我后来意识到，这个项目的核心不是测量，而是节奏：什么时候提问，什么时候按按钮，对方什么时候笑，什么时候开始认真回答。技术在这里是舞台道具，不是裁判。</p>
  <p>这也暴露了我的一个问题：我先有了一个“好玩的技术外壳”，然后才去找使用场景。好玩没错，但如果没有“谁会用、在什么时候用”，它就只能停在课堂里。</p>
  <div class="pullquote">好玩是入口，但只停在好玩，就还没有走到产品。<cite>—— 中期的复盘</cite></div>

  <h2>从 07 到 11</h2>
  <p>期末项目我换了一个问法：不是“我能做一个什么”，而是“我每天被什么事卡住”。答案是把纸质作业、笔记和票据拍下来，然后花很多时间把照片处理成一张能看的纸。</p>
  <p>于是有了折页 ScanFold：一个夹在桌边的俯拍支架，加上一个会找四角、拉正、去阴影的扫描脚本。它仍然是一个小工具，但这次我先知道了它要解决哪一个具体动作。</p>
  <p><a class="arrow-link" href="final.html">看期末项目：折页 ScanFold →</a></p>

  <h2 id="midterm-material">素材状态</h2>
  <div class="callout pending">
    <p class="callout-title">已补入与还缺的</p>
    <p>已补入：2 张实拍照片（盒盖 / 面包板）。还缺：灯、按钮和控制部分全部装好时的完整照片与互动视频；如果有接线图或程序片段，也可以一起补上。</p>
  </div>
</article>
"""

FINAL = r"""
<div class="final-hero container">
  <div>
    <p class="kicker">Final project / 折页 ScanFold</p>
    <h1>折页<em>ScanFold</em></h1>
    <p class="lead">一台夹在桌边的手机扫描仪。</p>
    <p>它处理的是“每次把纸拍正、拍平、拍清楚”这件小事：支架把手机固定在同一个位置，脚本把照片变回一张纸。</p>
    <div class="hero-actions">
      <a class="btn btn-primary" href="#need">从需求看起 <span>↓</span></a>
      <a class="btn btn-ghost" href="#unfinished">它还没完成什么</a>
    </div>
    <div class="hero-note">
      <span class="chip">3D 打印 / 14 个件</span>
      <span class="chip green">Python / OpenCV</span>
      <span class="chip pending">未实物打印</span>
    </div>
  </div>
  <figure class="project-figure">
    <img src="assets/img/final/inuse.jpg" alt="折页 ScanFold 使用场景数字渲染：桌面、A4 纸、夹桌支架和手机" fetchpriority="high">
    <figcaption><span>数字样机与合成纸张的渲染图，不是实物照片。</span><span class="stamp">未实物打印</span></figcaption>
  </figure>
</div>

<div class="container">
  <div class="status-panel">
    <p><strong>当前状态：</strong>数字样机、14 个打印件、扫描脚本和合成测试已完成；实物打印、真实纸张照片和正式用户访谈还没有进行。</p>
    <a class="arrow-link" href="#unfinished">为什么、还差什么 ↓</a>
  </div>
</div>

<div class="container">
  <div class="stat-grid">
    <div class="stat"><b>402 mm</b><span>整机高度（含夹体）</span></div>
    <div class="stat"><b>288 mm</b><span>镜头离纸面（估算）</span></div>
    <div class="stat"><b>210 mm</b><span>横臂前伸</span></div>
    <div class="stat"><b>14</b><span>打印件</span></div>
  </div>
</div>

<article class="narrow article-body final-body">
  <h2 id="need">01 / 我要解决的不是“拍下来”</h2>
  <p>把一张纸拍下来很容易。难的是拍成一张“纸”：纸张占满画面、四边平行、字是黑的、纸是白的、阴影不在字的中间。手举着手机时，距离、角度和光线每次都不一样；拍完还要裁边、拉正、调亮，最后才能变成一份能发出去的文件。</p>
  <p>我首先把自己当用户：一个每天要拍纸质作业、笔记和票据的软件 3 班学生。我的桌面不大，手机上已经有一个很好的摄像头，缺的不是第二个扫描仪，而是一个让手机每次都停在同一个位置的支点。</p>
  <ul class="points">
    <li><span class="n">01</span><div><strong>拍歪</strong><p>手举着拍，手机很难和纸面平行；透视一歪，后面的文字就会一边大一边小。</p></div></li>
    <li><span class="n">02</span><div><strong>拍乱</strong><p>桌面、阴影、反光都会进画面；纸张的边不总是那么好找。</p></div></li>
    <li><span class="n">03</span><div><strong>拍完还要处理</strong><p>裁边、拉正、白平衡、去阴影、合并 PDF；这是一串重复操作，应该交给脚本。</p></div></li>
  </ul>
  <p>这不是一次正式的用户访谈。这是我自己的日常动作；下一版最该补的，就是找 3 个同样每天拍纸的同学，看他们实际怎么拍、拍完怎么处理。</p>
  <div class="pullquote">不是做一个扫描仪，是让手机每次停在同一个位置。<cite>—— 项目的定义</cite></div>

  <h2>02 / 方案比选：为什么是夹桌式</h2>
  <div class="table-wrap"><table class="data-table">
    <thead><tr><th>方案</th><th>优点</th><th>问题</th></tr></thead>
    <tbody>
      <tr><td>手持拍摄</td><td>成本最低，随时可用</td><td>高度和角度每次不同；拍完还要大量修正</td></tr>
      <tr><td>斜放手机支架</td><td>轻，便宜</td><td>只能斜着看，不能俯拍纸面</td></tr>
      <tr><td>桌面俯拍架</td><td>稳定，镜头正对纸</td><td>占桌面；底座大，宿舍桌上很难长期放着</td></tr>
      <tr><td>夹桌式 + 脚本</td><td>不占桌面，能折叠；手机负责拍照和计算</td><td>结构复杂；仍需要手机和桌面配合</td></tr>
    </tbody>
  </table></div>
  <p>夹桌式的好处是它把“支撑”放到了桌面边缘，而不是桌面上。它不需要一块大底板，也不要求我的书桌永远空出一块地方；不用时可以把横臂折下，把立柱拆成两段。</p>
  <p>我没有加 MCU、没有做 App、没有上云。手机本身就是相机和计算平台，支架只需要负责“位置”；图像处理放在电脑上的 Python 脚本里。少一个模块，少一层故障，也少一次充电。</p>

  <h2>03 / 结构：一组可以拆开的结构</h2>
  <p>结构分成四段：夹桌底座、两段立柱、两段横臂和手机桥。除了手机桥上的侧轨，其他零件都用 M3 螺丝和内部套筒连接；夹桌底座用一根 M8 螺杆和打印旋钮压紧。</p>
  <figure class="figure">
    <img src="assets/img/final/clamp.jpg" alt="夹桌底座、底座和立柱下段的数字渲染" loading="lazy">
    <figcaption><span>夹桌底座：C 形夹、M8×50 螺杆、压脚和打印旋钮。数字渲染，不是实物照片。</span><span class="fig-tag">数字渲染</span></figcaption>
  </figure>
  <ul class="points">
    <li><span class="n">01</span><div><strong>夹桌底座</strong><p>开口净空 48 mm，压脚厚 7 mm，标称适配 15–40 mm 桌板。夹体侧躺打印，C 形截面落在床面。</p></div></li>
    <li><span class="n">02</span><div><strong>两段立柱</strong><p>每段 140 mm，外截面 34×24 mm，内部用 60 mm 套筒和 M3 螺丝连接；总高 280 mm。</p></div></li>
    <li><span class="n">03</span><div><strong>折叠横臂</strong><p>横臂分两段，总前伸 210 mm；肘部是打印铰链，用 M5 螺栓锁紧，不用时向下折。</p></div></li>
    <li><span class="n">04</span><div><strong>手机桥</strong><p>桥宽 160 mm，两条侧轨沿 40 mm 长槽滑动，适配 65–95 mm 宽的手机；手机竖装，摄像头区域留空。</p></div></li>
  </ul>
  <figure class="figure">
    <img src="assets/img/final/phone-mount.jpg" alt="手机桥、两条侧轨和手机的数字渲染" loading="lazy">
    <figcaption><span>手机桥与侧轨：手机从下方托住，屏幕朝上，摄像头朝下；桥下留出拍摄通道。</span><span class="fig-tag">数字渲染</span></figcaption>
  </figure>
  <p>手机放在两块侧轨的底托上，桥从手机顶边上方跨过；屏幕朝上，摄像头朝下。侧轨只托住手机两边，不遮住屏幕中间，也不挡镜头。这个姿态比“夹住手机两端”更适合俯拍，因为手机的重心落在桥下方，镜头和纸之间没有横梁。</p>

  <h2>04 / 关键数字</h2>
  <div class="table-wrap"><table class="data-table">
    <thead><tr><th>项目</th><th>数值</th><th>说明</th></tr></thead>
    <tbody>
      <tr><td>整机高度</td><td>402 mm</td><td>从夹体底部到铰链最高点</td></tr>
      <tr><td>镜头离纸面</td><td>约 288 mm</td><td>按手机底部镜头位置估算</td></tr>
      <tr><td>横臂前伸</td><td>210 mm</td><td>从立柱中心到手机桥中心</td></tr>
      <tr><td>手机宽度</td><td>65–95 mm</td><td>侧轨滑动范围</td></tr>
      <tr><td>夹桌厚度</td><td>15–40 mm</td><td>压脚和桌面之间的净空</td></tr>
      <tr><td>立柱长度</td><td>2 × 140 mm</td><td>两段方管 + 内部套筒</td></tr>
      <tr><td>单边间隙</td><td>0.3 mm</td><td>套筒、接头和手机桥的插接</td></tr>
      <tr><td>打印盘面</td><td>180 mm</td><td>A1 mini 参考；全部零件可放</td></tr>
    </tbody>
  </table></div>
  <figure class="figure">
    <img src="assets/img/final/fov.svg" alt="手机俯拍视野估算图" loading="lazy">
    <figcaption><span>按 1× 主摄、60°(竖) × 45°(横) 的保守视场估算；覆盖 238.6 × 332.6 mm。</span><span class="fig-tag">估算</span></figcaption>
  </figure>
  <p>288 mm 这个高度不是量出来的，是算出来的：在 A4 的 297 mm 长度之外再留一点余量。按保守视场，A4 的四边都能落进画面；如果手机主摄更广，余量会更大。真实使用仍要以取景框为准。</p>

  <h2>05 / 打印计划</h2>
  <p>一共 14 个打印件：夹体、底座、下柱、上柱、柱接头、铰链座、两段横臂、臂接头、手机桥、左右侧轨、压脚、旋钮。最大件是 160 mm 的手机桥，所有零件都在 180 mm 盘内。</p>
  <div class="table-wrap"><table class="data-table">
    <thead><tr><th>建议</th><th>取值</th></tr></thead>
    <tbody>
      <tr><td>材料</td><td>PLA（或 PETG；PETG 更韧，但夹体需要重新调间隙）</td></tr>
      <tr><td>喷嘴 / 层高</td><td>0.4 mm / 0.2 mm</td></tr>
      <tr><td>墙 / 填充</td><td>3 圈 / 15–20%；夹体和底座 5 圈 / 30%</td></tr>
      <tr><td>支撑</td><td>目标免支撑；夹体侧躺、第二段横臂翻面</td></tr>
      <tr><td>打印盘</td><td>180 × 180 × 180 mm（A1 mini 参考）</td></tr>
      <tr><td>实体体积</td><td>513.99 cm³（全部零件相加）</td></tr>
      <tr><td>100% 实心质量</td><td>约 637 g；实际墙/填充会更低，尚未切片</td></tr>
    </tbody>
  </table></div>
  <div class="table-wrap"><table class="data-table">
    <thead><tr><th>标准件</th><th>数量</th><th>用途</th></tr></thead>
    <tbody>
      <tr><td>M3 螺丝 + 螺母</td><td>14</td><td>6×25、4×30、2×35、2×40；底座、柱接头、铰链座、臂接头、侧轨</td></tr>
      <tr><td>M4×50 + 螺母</td><td>1</td><td>第二段横臂与手机桥</td></tr>
      <tr><td>M5×55 + 螺母 + 垫圈</td><td>1</td><td>顶部铰链</td></tr>
      <tr><td>M8×50 + 螺母</td><td>1</td><td>夹桌螺杆；配打印旋钮</td></tr>
      <tr><td>防滑 / 毛毡垫</td><td>4</td><td>桌板上下、手机侧轨</td></tr>
    </tbody>
  </table></div>
  <div class="callout pending">
    <p class="callout-title">还没有实物打印</p>
    <p>以上是打印计划和几何检查，不是打印结果。层间强度、孔的公差、夹紧力、悬臂会不会晃，都还没有被真实打印机和真实手机验证。</p>
  </div>

  <h2>06 / 数字验证</h2>
  <p>我把每个零件单独导出成打印姿态，用 trimesh 做了几何检查：水密性、体积、包围盒、z_min 和 180 mm 盘面限制。14 个零件全部通过；但这只排除了明显的几何错误，不等于实物成功。</p>
  <div class="table-wrap"><table class="data-table">
    <thead><tr><th>检查</th><th>结果</th><th>边界</th></tr></thead>
    <tbody>
      <tr><td>水密性</td><td>14 / 14</td><td>网格闭合，不代表层间强度</td></tr>
      <tr><td>床面限制</td><td>14 / 14</td><td>最大件 160 mm；按 180 mm 盘</td></tr>
      <tr><td>打印姿态</td><td>全部 z_min = 0</td><td>仍需按材料/打印机复核</td></tr>
      <tr><td>视野</td><td>238.6 × 332.6 mm</td><td>按 1× 保守视场；实际看取景框</td></tr>
      <tr><td>夹桌范围</td><td>15–40 mm</td><td>压脚厚 7 mm，净空 48 mm</td></tr>
      <tr><td>手机宽度</td><td>65–95 mm</td><td>侧轨行程由桥上的长槽限制</td></tr>
    </tbody>
  </table></div>
  <div class="callout">
    <p class="callout-title">数字检查不能替代什么</p>
    <p>它不能证明夹紧力足够，也不能证明悬臂不会在手机重量下慢慢下垂；更不能证明螺纹、套筒和侧轨的手感。它们必须在真实打印机和真实手机上试。</p>
  </div>

  <h2>07 / 扫描脚本</h2>
  <p>支架负责把手机放到固定的位置，脚本负责把剩下的重复劳动拿走：找到纸张四角、把透视拉正、把白平衡和阴影处理掉、导出 300 dpi，再把多页合成 PDF。</p>
  <figure class="figure">
    <img src="assets/img/final/pipeline.svg" alt="扫描脚本的处理流程：拍照、找四角、拉正、去阴影、输出、PDF" loading="lazy">
    <figcaption><span>处理流程：从一张手机照片到一个 A4 扫描件，再到多页 PDF。</span><span class="fig-tag">软件</span></figcaption>
  </figure>
  <div class="codebox"><span class="code-label">终端 / 运行</span><pre><code>pip install -r software/requirements.txt
python software/scan.py photos/ --preset a4 --pdf</code></pre></div>
  <h3>合成测试</h3>
  <p>我用脚本生成了 3 张“手机俯拍桌面”的合成图：轻微倾斜、较大透视、强侧光阴影。每张图上的纸张四角是已知的，所以可以计算检测误差。</p>
  <div class="table-wrap"><table class="data-table">
    <thead><tr><th>样例</th><th>四角找到</th><th>角点误差（平均）</th><th>白区 CV</th><th>用时</th></tr></thead>
    <tbody>
      <tr><td>01-straight</td><td>是</td><td>3.18 px</td><td>0.0273</td><td>2.25 s</td></tr>
      <tr><td>02-perspective</td><td>是</td><td>8.84 px</td><td>0.0272</td><td>2.18 s</td></tr>
      <tr><td>03-shadow</td><td>是</td><td>3.44 px</td><td>0.0290</td><td>2.18 s</td></tr>
    </tbody>
  </table></div>
  <p class="small muted">输入 1600×2200 px；输出 2480×3508 px（A4 / 300 dpi）。白区 CV 越小，纸面越均匀。测试输入是合成的，不是手机实拍。</p>
  <figure class="figure">
    <img src="assets/img/final/scan-compare.jpg" alt="合成样例的原始照片与脚本输出对比" loading="lazy">
    <figcaption><span>左：合成桌面照片；右：脚本输出。真实纸张照片仍待补测。</span><span class="fig-tag">合成测试</span></figcaption>
  </figure>
  <figure class="figure">
    <img src="assets/img/final/scan-debug.jpg" alt="角点检测叠图" loading="lazy">
    <figcaption><span>角点检测叠图：橙色四边形是脚本找到的纸张边界。</span><span class="fig-tag">合成测试</span></figcaption>
  </figure>
  <div class="callout pending">
    <p class="callout-title">真实照片还没测</p>
    <p>如果你拍的是有阴影、有反光、纸张边缘被手挡住或桌面颜色与纸张接近的照片，结果可能会比合成测试差。真实照片测试是下一步最优先的事情。</p>
  </div>

  <h2>08 / 取舍：为什么不做那么多</h2>
  <p>这个项目可以有更多功能：加一条补光灯、加一个距离传感器、做一个手机 App、把电池放进立柱。但我刻意没有做。每一件“更多”的东西都会把调试面扩大：灯会反光，传感器会增加线，App 要配网，电池要充电。</p>
  <p>这个项目的关键不是“功能多”，而是把位置固定住、把纸处理干净。把这两件事做稳定，比加五个功能更像一个工具。下一版真正值得加的，是一盏不反光的补光，而不是一个更复杂的机械臂。</p>
  <div class="pullquote">少做一点，才能把一条链路走完。<cite>—— 期末项目的取舍原则</cite></div>

  <h2>09 / 成本与 DIY 价值</h2>
  <p>按 100% 实心体积，14 个打印件约 637 g PLA；实际 3 墙 + 15–20% 填充会低于这个数，但还没切片，所以我不报一个装作精确的克数。按常见的 PLA 价格和标准件成本，物料在 30–40 元量级（不含打印工时和设备折旧）。</p>
  <p>这个项目的 DIY 价值在于：它不依赖特殊零件。一台 180 mm 的 FDM 打印机、一卷 PLA、几套 M3/M4/M5/M8 螺丝、一部手机、一台能跑 Python 的电脑，就可以重做。模型参数在 <code>hardware/build_models.py</code> 里，换手机宽度、换立柱高度、换纸型，都可以改参数重生成。</p>
  <div class="download-grid">
    <a class="download" href="hardware/README.md"><span>Hardware</span><strong>打印说明与 BOM</strong><small>STL、装配、紧固件</small></a>
    <a class="download" href="software/README.md"><span>Software</span><strong>扫描脚本</strong><small>安装、用法、测试</small></a>
    <a class="download" href="software/samples/output/all-pages.pdf"><span>Sample</span><strong>合成测试 PDF</strong><small>3 页 · 300 dpi</small></a>
  </div>

  <h2 id="unfinished">10 / 还没完成的事</h2>
  <div class="callout pending">
    <p class="callout-title">数字样机不是实物</p>
    <p>没有实物打印，就没有照片、没有装配手感、没有真实的“它稳不稳”。网站里的产品图全部是数字渲染；扫描测试全部是合成纸张；用户首先是我自己，没有正式访谈。这三条都是真的。</p>
  </div>
  <p>如果我还有一周，我会按这个顺序补：先打接头和立柱，确认 0.3 mm 间隙；再打夹体和底座，试 15/30/40 mm 桌板；然后打印横臂和手机桥，装上自己的手机拍照；最后找 2–3 个同学试用，记录他们第一次把手机放上去时卡在哪里。只有这些做完，我才会说“它能用”。</p>
  <p>现在能说的是：它的几何关系是清楚的，软件的流程是通的，测试是可复现的；实物还没有。</p>

  <h2>11 / Mini Maker Faire 演示</h2>
  <ul class="points">
    <li><span class="n">01</span><div><strong>一分钟看懂</strong><p>把手机放上手机桥，拉一下侧轨，让观众看到它是怎么“夹住”手机的；再指一下镜头和纸的距离。</p></div></li>
    <li><span class="n">03</span><div><strong>三分钟体验</strong><p>让观众自己把一张纸放到镜头下，拍一张，再用脚本跑出拉正的结果；允许他故意把纸放歪。</p></div></li>
    <li><span class="n">05</span><div><strong>五分钟解释</strong><p>讲清楚为什么夹桌、为什么不做电子、为什么用 3D 打印而不是激光切割；最后展示 14 个件的数字检查和还没有做的实物打印。</p></div></li>
  </ul>
  <p>现场最可能被问到的三个问题是：“为什么不直接买个扫描仪？”“为什么不加灯？”“它真的稳吗？”我的回答分别是：手机已经是相机和电脑，这个项目做的是位置；灯会引入反光，下一版会考虑；稳定性正是还没有实物验证的部分，我不打算用渲染图代替这个答案。</p>

  <h2>12 / 复盘</h2>
  <p>这次最大的进步不是建模更复杂，而是我开始把“能不能做”拆成“谁需要、放在哪里、怎么固定、怎么验证”。中期项目让我知道好玩可以让人走近；期末项目让我知道，只有好玩还不够。</p>
  <p>最大的不足也很清楚：我没有实物，没有真实用户，没有在真实打印机上试过间隙。它们不是“以后再说”的细节，而是这个项目从数字样机变成工具之前必须跨过去的部分。</p>
  <div class="pullquote">从代码到实物，中间隔着的不是一个模型，而是一连串具体的选择。<cite>—— 2026 秋 · 从代码到实物</cite></div>
</article>
"""

SUMMARY = r"""
<div class="page-head container">
  <div class="chapter-watermark">终</div>
  <p class="kicker">Reflection / 课程总结</p>
  <div class="entry-meta"><span>2026 秋</span><span class="dot"></span><span>潘星宇 · 2023112425 · 软件 3 班</span></div>
  <h1>把顺序改过来。</h1>
  <p class="lead">这门课没有把我变成硬件工程师；它改变的是我做东西的顺序。</p>
</div>

<article class="narrow article-body">
  <p>学期初，我拿到一个想法会先打开编辑器；学期末，我会先问：谁会用？在什么场景？东西有多大？谁拿得动？用什么做？这些问题的答案，最后会变成参数、零件、代码和测试。</p>
  <div class="summary-grid">
    <div class="summary-card"><span>01 / Order</span><h3>先写约束，再动手</h3><p>盘面、手机宽度、桌板厚度、打印间隙，这些不是“以后调”，而是设计的起点。</p></div>
    <div class="summary-card"><span>02 / Process</span><h3>把过程也交付</h3><p>模型、代码、测试、失败和截图，都是作品的一部分；只交一个 STL 或一个网页，别人很难复现。</p></div>
    <div class="summary-card"><span>03 / People</span><h3>先找一个人，再找技术</h3><p>中期是先有技术再找场景；期末先写一个人每天在做什么，再决定要不要加 MCU。</p></div>
  </div>

  <h2>如果重来一次</h2>
  <ul class="next-list">
    <li><strong>更早开始打印</strong><p>不是等模型完美才打，而是先打接头和立柱，让公差在真实的打印机上说话。</p></li>
    <li><strong>更早找人试用</strong><p>不是等网站做完才问，而是拿着纸和手机先问 3 个同学：你会怎么拍？</p></li>
    <li><strong>保留更少的功能</strong><p>不要因为“还能加”就加；每个功能都要有一个明确的场景，否则只是调试面。</p></li>
  </ul>

  <h2>还没做好的</h2>
  <ul class="next-list">
    <li><strong>没有实物打印</strong><p>STL 通过了水密性和床面检查，但层间强度、夹紧力、悬臂刚度、实际手感都没有验证。</p></li>
    <li><strong>没有真实用户测试</strong><p>用户首先是我自己；还需要看别人怎么放手机、放纸、处理失败。</p></li>
    <li><strong>没有真实照片测试</strong><p>扫描脚本目前只在合成图上验证；真实阴影、反光、手遮挡会带来新的问题。</p></li>
  </ul>

  <h2>下一版</h2>
  <p>先把实物打出来，再拍真实纸张，再找 3 个同学。做完这三件事，再谈补光和更复杂的结构。这个顺序比加功能重要。</p>
  <p><a class="arrow-link" href="final.html">回到期末项目：折页 ScanFold →</a></p>
  <div class="pullquote">先做能用的一版，再把它讲清楚。<cite>—— 这门课留给我的一句话</cite></div>
</article>
"""
