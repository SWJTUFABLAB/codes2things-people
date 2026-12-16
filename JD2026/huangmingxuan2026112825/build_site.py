# -*- coding: utf-8 -*-
"""生成课程个人日志网站（HTMLLog 格式）。

仿照 swjtufablab.github.io/codes2things-people 的示例站点：
纯 HTML + 一个只管配色的 style.css，首页列出 12 条日志，每条一个页面。

章节按课程模板写（日期 / 要点 / 过程 / 遇到的问题与解决 / 心得），
中期作业「菜鱼狗四足机器人」单独放在第 7 章。

运行：python build_site.py
"""
import html
import os

ROOT = os.path.dirname(os.path.abspath(__file__))

COURSE = "“从代码到实物：造你所想” 课程个人日志"
WHO = "黄铭轩 · 集成电路 · COM2026"
FOOT = "黄铭轩 · 集成电路 · COM2026 · 本页为课程个人日志，内容随课程推进更新"

TITLES = [
    "0：个人简介",
    "1：什么是创客",
    "2：Git项目管理",
    "3：3D设计",
    "4：3D打印",
    "5：电子焊接",
    "6：嵌入式计算",
    "7：中期创客项目",
    "8：PCB设计",
    "9：激光切割",
]

# ---------------------------------------------------------------- 小工具


def p(*parts):
    return "<p>" + "".join(parts) + "</p>"


def ul(items):
    return "<ul>\n" + "\n".join("  <li>%s</li>" % i for i in items) + "\n</ul>"


def ol(items):
    return "<ol>\n" + "\n".join("  <li>%s</li>" % i for i in items) + "\n</ol>"


def fields(pairs):
    """课程模板的字段列表：<li>日期：…</li>"""
    return ul(["<b>%s：</b>%s" % (k, v) for k, v in pairs])


def figure(src, cap, width="100%"):
    return (
        '<figure>\n  <img src="%s" alt="%s" style="max-width:%s">\n'
        "  <figcaption>%s</figcaption>\n</figure>" % (src, html.escape(cap), width, cap)
    )


def table(*args):
    """table(headers, rows) 或 table(title, headers, rows)。"""
    title = None
    if len(args) == 3:
        title, headers, rows = args
    else:
        headers, rows = args
    out = ["<table>"]
    if title:
        out.append("  <caption>%s</caption>" % title)
    out.append("  <tr>" + "".join("<th>%s</th>" % h for h in headers) + "</tr>")
    for r in rows:
        out.append("  <tr>" + "".join("<td>%s</td>" % c for c in r) + "</tr>")
    out.append("</table>")
    return "\n".join(out)


def snippet(code):
    return "<pre><code>%s</code></pre>" % html.escape(code.strip("\n"))


def chapter(date, points, body, work=None, problem=None, gain=None, keywords=None):
    """按课程模板拼一页：日期 / 要点 → 关键词 → 正文 → 作品 / 遇到的问题与解决 / 心得。"""
    out = [fields([("日期", date), ("要点", points)])]
    if keywords:
        out.append(fields([("关键词", "、".join(keywords))]))
    out.append(body.strip())
    tail = []
    if work:
        tail.append("<b>作品：</b>%s" % work)
    if problem:
        tail.append("<b>遇到的问题与解决：</b>%s" % problem)
    if gain:
        tail.append("<b>心得：</b>%s" % gain)
    if tail:
        out.append(ul(tail))
    return "\n".join(out)


PAGES = {}

# ---------------------------------------------------------------- 0 个人简介
PAGES[0] = chapter(
    "2026-09-10",
    "介绍自己与选这门课的原因，并约定这本日志怎么写。",
    p(
        "我是黄铭轩，集成电路专业。平时写 C 和 Python，也玩过一段时间的 Arduino：能让灯亮、让电机转，"
        "但一直停在“照着教程搭”的阶段。"
    )
    + p(
        "选“从代码到实物：造你所想”，是想把中间那一段补上：一个想法怎么变成能拿在手里的东西，"
        "电路、结构、固件、外壳分别要做什么，坏了从哪一层查起。"
    )
    + p(
        "课程要求每周留一份日志。我把每页的结构固定成四段：这周学了什么（要点）、怎么做的（过程）、"
        "做出什么（作品）、遇到什么问题（返修）。写给自己看，也写给下一个要复现的人看。"
    ),
    keywords=["集成电路", "嵌入式", "动手"],
    gain="先想清楚“要做出什么”，再决定学什么；不然很容易陷在工具里出不来。",
)

# -------------------------------------------------------------- 1 什么是创客
PAGES[1] = chapter(
    "2026-09-17",
    "创客是动手把想法变成现实的人，强调开放、分享、造物。",
    p(
        "课上给的定义是“用可获得的工具和材料，把想法做成实物的人”。我理解的差别在顺序："
        "工程师多数从需求与规格开始，创客多数从“先做出来一个”开始，然后再迭代。"
    )
    + p(
        "三个特征里最实用的是<b>开放</b>：用现成的开源硬件、开源图纸起步，不重复造轮子；"
        "<b>分享</b>是把过程写出来，让别人能复用；<b>迭代</b>是先做能跑的版本，再一处一处改。"
    )
    + p(
        "课上的小例子很有说服力：一个只会闪灯的装置，在三次迭代之后变成能用挥手控制的东西。"
        "每次改动都很小，但每次都能用。"
    ),
    keywords=["开源硬件", "DIY", "原型", "迭代"],
    gain="别等方案完美再动手；先做出能验证的最小版本，迭代比一次性做对更快。",
)

# ------------------------------------------------------------ 2 Git项目管理
PAGES[2] = chapter(
    "2026-09-24",
    "仓库、提交、分支、标签；用 Git 管代码，也管文档与图片。",
    p(
        "第一次课先把仓库建起来。命令不多，但要养成三个习惯：提交前先看 <code>git status</code>、"
        "提交信息写清“为什么改”、重要节点打 tag。"
    )
    + snippet(
        """
git init -b main
git add .
git commit -m "docs: 建立课程日志仓库"
git tag -a v0.2 -m "第 2 章完成"
git remote add origin https://gitee.com/<用户名>/<仓库>.git
git push -u origin master
"""
    )
    + p(
        "管的不只是代码：网页、日志、图纸、照片都在同一个仓库里。图片和文档体积大，"
        "所以约定只提交压缩后的版本，原图放本地。"
    ),
    work="课程日志仓库（本页面所在的仓库）",
    problem="一开始 push 连不上仓库，报 <code>Failed to connect to gitee.com port 443</code>。"
    "先查网络：浏览器能打开仓库页，说明不是断网；再查 <code>git remote -v</code>，"
    "发现 origin 还是模板里的占位地址，改成自己的 https 地址后才推上去。",
    gain="commit message 写“为什么改”比写“改了什么”有用——三个月后回看，只有原因还记得住。",
)

# ---------------------------------------------------------------- 3 3D设计
PAGES[3] = chapter(
    "2026-10-08",
    "草图—约束—拉伸—倒角—装配；参数化建模，改尺寸不用重画。",
    p(
        "这周画的模型就是后面要打的手机存放盒：一个装手机的盒体、一个带凸耳的盖子。"
        "先在草图里把关键尺寸定成变量（内腔长 162、宽 77、高 12、壁厚 2），改参数不用重画。"
    )
    + p(
        "课上强调“约束优先”：草图里把尺寸和几何关系约束满，等图形变黑（完全约束）再拉伸，"
        "后面改参数才不会乱。半约束的草图画得越快，改的时候越痛苦。"
    )
    + p(
        "出实体的顺序是：拉伸 → 抽壳 2 mm → 外侧圆角 R3 → 侧壁开两条 T 形槽；"
        "盖子单独建，两个 T 形凸耳按 0.2 mm 单边间隙配槽，盖中间开一道 10 mm 的槽方便抠起。"
    )
    + p(
        "最后在装配里用“配合”把盖子和盒体装到一起，跑一次干涉检查。这一步比看起来重要——"
        "不少返工在建模阶段就能发现，比打完再改省得多。"
    ),
    work="手机存放盒三维模型（盒体 + 盖子 + T 形凸耳），内腔 162 × 77 × 12 mm，壁厚 2 mm",
    problem="第一版凸耳和槽同宽，都按 6 mm 画，装配检查直接标红、插不进去；改成槽 6.4 mm、凸耳 6 mm，"
    "单边留 0.2 mm 才顺。",
    gain="建模时先想“它怎么装起来”，再想“它长什么样”，返工能少一半。",
)

# ---------------------------------------------------------------- 4 3D打印
PAGES[4] = chapter(
    "2026-10-15",
    "切片参数决定强度与精度：层高、壁厚、填充、支撑与热床附着。",
    p(
        "打的就是第 3 章画的手机存放盒：开会或者专注的时候把手机放进去、盖上盖子，"
        "桌上不再亮屏，也不用担心屏幕朝下被划。模型直接导 STL，盒体和盖子分两件打，"
        "盒体开口朝上摆，不打支撑；盖子平放，表面朝上。"
    )
    + figure("assets/print_phonebox.jpg", "图 4-1 打印完成的手机存放盒：盒体与盖子分两件打，盖子靠两个 T 形凸耳插进侧壁定位", 460)
    + p(
        "切片按“先试后打”：先用小样校准首层与流量。盒体底面 162 × 77 mm 是块大平面，"
        "翘过一次——四角被带起来；之后加 brim、热床 60 ℃、首层速度降到 20 mm/s 才稳住。"
    )
    + table(
        "表 4-1　常用打印参数",
        ["零件类型", "层高", "壁厚", "填充", "支撑", "说明"],
        [
            ["盒体", "0.20 mm", "1.2 mm（3 圈）", "15% 网格", "不需要", "内腔尺寸优先"],
            ["盖子", "0.20 mm", "0.8 mm（2 圈）", "15%", "不需要", "表面要平"],
            ["凸耳 / 槽", "0.12 mm", "1.6 mm（4 圈）", "40%", "不需要", "配合处要耐磨"],
            ["小试件", "0.12 mm", "0.8 mm", "10%", "不需要", "只验证尺寸"],
        ],
    )
    + p("支撑只放在悬垂面下，接触面留 0.2 mm 间隙，拆的时候不啃表面；打完先量三个关键尺寸，再决定要不要修模。"),
    work="手机存放盒一个（盒体 + 盖子，PLA，壁厚 2 mm，T 形凸耳定位）",
    problem="第一版内腔只比裸机大 0.5 mm，套着壳的手机塞不进去；把内腔放大到 162 × 77 mm 能放进去，"
    "但手机在里面晃，最后在内壁贴了两条 1 mm 泡棉才稳。",
    gain="留余量要按最大外廓（带壳）量，不能按裸机；配合尺寸先打小样试，别整件返工。",
)

# -------------------------------------------------------------- 5 电子焊接
PAGES[5] = chapter(
    "2026-10-22",
    "电烙铁安全使用、焊锡与助焊剂、直插与贴片焊接技巧。",
    p(
        "先在贴片练习板上练手。它是 16 路 LED 的练习板，丝印上 LED1–LED16、R1–R12、C1–C12、U1–U16 "
        "共四十多个贴片位，尺寸是 0603 / 0805，焊坏了不心疼。"
    )
    + figure("assets/weld_board.jpg", "图 5-1 贴片练习板（空白板）：44 处贴片位，先在这里练定位、认方向、查桥连", 440)
    + p("练习板上主要练三个动作：")
    + ol(
        [
            "<b>定位：</b>先给一个焊盘上锡，用镊子压住元件焊住这一侧，位置对齐了再焊另一侧——两头一起焊，元件一受热就偏。",
            "<b>认方向：</b>LED 有阴极标记，极性反了不亮；电容不分正负，但电解电容和模块必须核对丝印。",
            "<b>查桥连：</b>0603 的焊盘间距小，锡给多一点就连在一起；吸锡带带走多余锡，再用放大镜逐排看一遍。",
        ]
    )
    + p(
        "练习板的好处是能立刻给结果：焊完直接上电，整板 LED 亮起说明方向和焊点都对；"
        "如果有成段不亮，先怀疑那一段第一颗 LED 的极性，再看焊点有没有虚焊——不用万用表也能定位到具体位置。"
    )
    + figure("assets/weld_lit.jpg", "图 5-2 练习板通电点亮：红色 LED 成排亮起，贴片方向与焊点基本过关", 440)
    + p(
        "直插元件按“先低后高”焊：电阻、二极管 → 电容 → 排针与插座 → 最后插怕热的芯片。"
        "烙铁 320 ℃ 左右，一个焊点 1–2 秒，锡量以包住焊盘和引脚、呈小丘状为准。"
    ),
    work="贴片练习板一块（44 处贴片位，通电点亮）",
    problem="练习板上有一段三颗 LED 不亮，起初以为是虚焊，补焊两次仍不亮；最后发现是第一颗 LED 的极性装反，整段被它挡住。",
    gain="贴片焊的难点不在温度，在顺序：先固定一侧再焊另一侧；每焊完一组测一次通断，比整板返修快。",
)

# ------------------------------------------------------------ 6 嵌入式计算
PAGES[6] = chapter(
    "2026-11-05",
    "单片机最小系统、GPIO、串口与常见总线（I2C / SPI / PWM），先点灯再联调。",
    p(
        "先搭最小系统：开发板插在面包板上，USB 一线供电兼串口，再接一个按键到 GPIO40。"
        "这一步只验证三件事——能下载、能读引脚、能通过串口把结果打出来。"
    )
    + figure("assets/mcu_wiring.jpg", "图 6-1 最小系统：笔记本连开发板，面包板上只留按键和跳线，其余全拔掉", 560)
    + p(
        "读按键的程序只有几行：<code>pinMode(40, INPUT)</code> 打开输入，<code>Serial.begin(9600)</code> "
        "起串口，主循环里 <code>Serial.println(digitalRead(BUTTONPIN))</code> 把电平打出来。"
    )
    + snippet(
        """
#define BUTTONPIN 40
int in;

void setup() {
    pinMode(BUTTONPIN, INPUT);
    Serial.begin(9600);
}

void loop() {
    in = digitalRead(BUTTONPIN);
    Serial.println(in);
    delay(100);
}
"""
    )
    + figure("assets/mcu_button.jpg", "图 6-2 串口监视器里一串 0：松开时读到低电平，按住按键跳到 1", 420)
    + p(
        "串口监视器一开始全是 0，按住按键才跳到 1。这样就同时验证了引脚号、输入方向和串口三件事，"
        "不用万用表也能判断接线对不对。"
    )
    + table(
        "表 6-1　常用外设与总线",
        ["外设 / 接口", "总线", "要点"],
        [
            ["LED / 按键", "GPIO", "注意上下拉；按键要消抖"],
            ["传感器", "I2C", "SDA/SCL 上拉 4.7 kΩ，先读设备 ID"],
            ["屏幕 / 存储", "SPI", "速率可调，片选要独占"],
            ["舵机 / 电机", "PWM", "频率与占空比分开算，别用软件延时"],
            ["调试打印", "UART", "TX/RX 交叉连接、必须共地"],
        ],
    )
    + p(
        "接着接执行器：两相四线步进电机，四根线按 A+ / A− / B+ / B− 接到驱动板上，"
        "驱动板再插回面包板，电源与地单独走。先不装任何机械件，空转看转向和步距对不对，"
        "再往结构上装。"
    )
    + figure("assets/mcu_motor.jpg", "图 6-3 两相四线步进电机：绿接头里四根线，按相序配对，接反了只会原地抖不走", 420),
    work="最小系统一块（按键读入 + 串口输出 + 步进电机驱动）",
    problem="第一次下载就失败，弹窗是 <code>A serial exception error occurred: Cannot configure port … "
    "OSError(22)</code>，日志末尾 <code>Failed uploading: uploading error: exit status 1</code>。"
    "但同屏还打着 <code>Wrote 385589 bytes … Hash of data verified</code>——数据其实写进去了，"
    "卡在最后的硬复位。原因是串口监视器没关，占着同一个口；关掉监视器、重新上传就过了。",
    gain="先让最小系统跑通（能烧、能读、能打印）再接外设；报错先看最后一行是谁在报——"
    "这次的最后一行是复位失败，不是烧写失败。",
)

# ---------------------------------------------------------- 7 中期创客项目
PAGES[7] = chapter(
    "2026-12-12 至 2026-12-19",
    "中期作业：菜鱼狗（Caiyu Dog）桌面四足机器人复刻——能装起来、能跑起来、坏了自己能修。",
    p(
        "中期作业我选了「菜鱼狗」：一台开源桌面四足机器狗。它不是买回来就能跑的套件——"
        "外壳要自己打印，板子要自己焊，线要一根一根接，四条腿的中位要一条一条调。"
        "目标也不是“看起来像”，而是能冷启动、能配网、能对话、动作不扫齿。"
    )
    + figure(
        "assets/hero.jpg",
        "图 7-1 整机外观：白色外壳、像素表情屏、爪印轮与心形天线（作者公开图）",
        "85%",
    )
    + "<h3>需求与验收</h3>"
    + p("开工前先把“做成什么样算成”写死，否则做到一半会不断改目标：")
    + ul(
        [
            "<b>便宜：</b>整机成本控制在学生可承受范围，器件可单独替换；",
            "<b>可修：</b>舵机、屏幕、电池是易损件，必须能独立拆换，不靠整机返厂；",
            "<b>能对话：</b>语音是核心交互，断网时至少保留本地动作与表情；",
            "<b>可复刻：</b>接线、烧录、排错要留下文字，别人照做能跑通。",
        ]
    )
    + table(
        "表 7-1　验收项与判定",
        ["验收项", "方法", "判定"],
        [
            ["冷启动", "拔电重上", "3 秒内亮屏并出现表情"],
            ["配网", "浏览器打开设备 IP", "控制页可开，Wi-Fi 可保存"],
            ["语音", "说唤醒词后提问", "能唤醒、能听清、能作答"],
            ["动作", "逐个触发全部动作", "到位、无异响、不扫齿"],
            ["灯效", "切换 5 种模式", "颜色与节奏正常"],
            ["续航", "电池供电连续对话", "≥ 30 分钟"],
        ],
    )
    + "<h3>为什么是四足</h3>"
    + p(
        "同一门课里能做的题目不少，我比较了三个方向："
    )
    + table(
        "表 7-2　选题对比",
        ["方案", "优点", "问题", "结论"],
        [
            ["轮式小车", "结构最省事、调试快", "只有“移动”一种交互，展示性弱", "放弃"],
            ["机械臂", "动作精度要求高、有挑战", "关节标定与逆解门槛高，8 天做不完", "放弃"],
            ["四足机器狗", "动作类型多、交互闭环完整", "四条腿要分别校准，走线多", "选定"],
        ],
    )
    + p(
        "四足的好处是“机械精度要求不高，但反馈要求高”：桌面陪伴类机器人不需要亚毫米定位，"
        "却必须对语音、触摸、表情、灯效都有即时回应，正好能把课上学过的东西串起来。"
        "上游已开源外壳与固件，我的工作是把零件买对、板子焊对、参数调对。"
    )
    + "<h3>整机架构</h3>"
    + p(
        "整机分四块：<b>主控与电源板</b>（ESP32-C3 SuperMini + 锂电池 + TP4056）、"
        "<b>外设模块</b>（SH1106 屏 / 数字麦克风 / MAX98357A 功放 / TTP223 触摸 / WS2812B 灯带）、"
        "<b>动力支路</b>（四只 180° 舵机独立 5 V 供电）、<b>3D 打印外壳</b>。"
        "总线上：两路 I2S（收麦克风、送功放）、I2C 驱动屏幕、单总线驱动灯带、"
        "四路 LEDC PWM 控舵机；GPIO0 分时复用于触摸与灯带数据。"
    )
    + figure(
        "assets/fig_pcb.png",
        "图 7-2 电路板双面布局：主控面（左）与模块面（右），非实拍，孔位以实物为准",
    )
    + "<h3>物料</h3>"
    + table(
        "表 7-3　物料清单（关键项）",
        ["类别", "物料", "关键规格", "数量"],
        [
            ["主控", "ESP32-C3 SuperMini", "4 MB Flash，无 PSRAM，板载 USB-C", "1"],
            ["显示", "SH1106 OLED", "128×64，I2C 地址 0x3C", "1"],
            ["拾音", "数字麦克风", "INMP441 或 ICS43434（I2S）", "1"],
            ["音频", "功放 + 喇叭", "MAX98357A，8 Ω 2–3 W 腔体喇叭", "1 套"],
            ["输入", "触摸模块", "TTP223，点动模式，3.3 V", "1"],
            ["灯光", "WS2812B 灯带", "4 颗，5 V", "2 段"],
            ["动力", "舵机", "SG90 / MG90S，180°，9 g", "4"],
            ["电源", "锂电池 + 充电板", "3.7 V 单节带保护板 + TP4056", "1 套"],
            ["被动件", "电阻与电解电容", "2 kΩ 0805，220 μF", "1 / 2"],
            ["结构", "3D 打印件", "PLA / PETG，身体、肚、脸框、耳、腿、尾", "1 套"],
        ],
    )
    + "<h3>引脚分配</h3>"
    + p("接线前先定表，焊完照表测；这张表后来直接抄进了固件的 <code>config.h</code>：")
    + table(
        "表 7-4　引脚分配",
        ["模块", "信号", "ESP32-C3 引脚", "备注"],
        [
            ["SH1106 屏", "SDA / SCL", "GPIO8 / GPIO9", "I2C，地址 0x3C"],
            ["麦克风", "WS / SCK / SD", "GPIO7 / GPIO6 / GPIO5", "I2S 输入，16 kHz"],
            ["功放", "DIN / BCLK / LRC", "GPIO2 / GPIO3 / GPIO4", "I2S 输出，24 kHz"],
            ["触摸", "OUT", "GPIO0", "经 2 kΩ 串阻"],
            ["灯带", "DIN", "GPIO0", "直连，4 颗"],
            ["舵机 左前", "PWM", "GPIO1", "独立 5 V"],
            ["舵机 右前", "PWM", "GPIO10", "独立 5 V"],
            ["舵机 左后", "PWM", "GPIO20", "独立 5 V"],
            ["舵机 右后", "PWM", "GPIO21", "独立 5 V"],
        ],
    )
    + "<h3>几个先想清楚的取舍</h3>"
    + table(
        "表 7-5　关键决策",
        ["编号", "决策", "依据"],
        [
            ["D-01", "触摸固定 3.3 V 供电", "5 V 会经 IO 反灌，打穿 GPIO"],
            ["D-02", "2 kΩ 只串在触摸 OUT，灯带 DIN 直连", "串阻会破坏 800 kHz 灯带时序"],
            ["D-03", "舵机独立 5 V，与主控单点共地", "四舵机同时动作峰值 > 1.5 A，共电源必掉压"],
            ["D-04", "优先烧已核验的合并镜像到 0x0", "省去分区与 bootloader 组合出错的可能"],
            ["D-05", "装臂在“睡觉”姿态且整机断电", "90° 只是中位，不是上电姿态"],
            ["D-06", "外壳按自有打印机重新切片", "别人的参数换机器就不成立"],
        ],
    )
    + "<h3>进度</h3>"
    + table(
        "表 7-6　里程碑",
        ["编号", "工作", "计划时间", "状态"],
        [
            ["M1", "资料核对与方案确认", "12-12", "已完成"],
            ["M2", "物料采购与到货核对", "12-13 至 12-14", "进行中"],
            ["M3", "PCB 焊接与断电自检", "12-15 至 12-16", "待执行"],
            ["M4", "外设接线与上电点亮", "12-17 上午", "待执行"],
            ["M5", "烧录、配网与功能验证", "12-17 下午", "待执行"],
            ["M6", "打印件处理与结构装配", "12-18", "待执行"],
            ["M7", "舵机校准与整机验收", "12-19", "待执行"],
        ],
    )
    + "<h3>固件结构</h3>"
    + p("固件基于 ESP-IDF v6.0.2，板级代码集中在 <code>main/boards/caiyu-c3/</code>：")
    + snippet(
        "main/boards/caiyu-c3/\n"
        "├── config.h                  # 引脚、采样率、灯珠数、动作常量\n"
        "├── caiyu_c3_board.cc         # 板级初始化：I2C / I2S / 灯带 / 舵机\n"
        "├── caiyu_actionments.h       # 17 个动作 + 四腿封装 + 中位微调\n"
        "├── caiyu_emotion.h           # 21 种几何表情\n"
        "├── strip_controller.h        # 5 种灯效、触摸极性\n"
        "└── caiyu_web_server.cc       # 配网与控制页（WebSocket）"
    )
    + p(
        "动作层是最值得读的部分：每个动作都是“四条腿的关节角度序列 + 间隔”的组合，"
        "四条腿各有一组中位微调量，所以同一份固件在不同机器上要重新标定。"
        "上电进入待机而不是直接站立，就是为了避免未知姿态下强行输出角度把齿轮顶坏。"
    )
    + "<h3>风险与遗留</h3>"
    + ul(
        [
            "<b>掉压：</b>四舵机同时动作峰值可能超过 1.5 A，必须独立 5 V 支路并就近加 220 μF；",
            "<b>中位差异：</b>不同批次舵机 90° 位置有偏差，得逐台校准后再锁臂；",
            "<b>待回填：</b>实测工时、待机与峰值电流，按表 7-6 做完一步填一步；",
            "<b>资料缺口：</b>上游电路图是 EDA 工程文件，需登录网盘才能下载，封装与丝印只能照实物核。",
        ]
    )
    + p(
        "完整文档（物料、引脚、逐日台账与排查表）：",
        '<a href="assets/菜鱼狗项目日志_V1.2.docx">菜鱼狗项目日志 V1.2（docx，约 860 KB）</a>',
    )
    + ul(
        [
            '上游固件：<a href="https://github.com/Zohlz/xiaozhi-esp32-caiyudog">Zohlz/xiaozhi-esp32-caiyudog</a>',
            '上游教程：<a href="https://github.com/zth464204365/caiyu-dog-tutorial">zth464204365/caiyu-dog-tutorial</a>',
            "外壳模型：MakerWorld 编号 3020128",
        ]
    ),
    work="整机一台 + 主控板一块 + 可下载的完整项目日志",
    problem="上游电路图工程文件需登录网盘才能下载，拿不到封装与丝印，只能照实物逐个孔核对；"
    "四舵机同时动作时出现过掉压重启，第一版共用一路 5 V，改独立支路并加大电容后才稳定。",
    gain="先把验收标准写成表，再动烙铁；电源必须独立支路——动作再好看，掉压一次就白做。",
)

# ---------------------------------------------------------------- 8 PCB设计
PAGES[8] = chapter(
    "2026-11-19",
    "原理图 → 布局 → 布线 → 覆铜 → DRC；电源与信号分开，去耦电容靠近引脚。",
    p(
        "这周画的板子很小：CR2032 纽扣电池供电，两颗 0805 红光 LED 各串一只 100 Ω 电阻限流，"
        "SS12D00G2 拨动开关做通断。先在纸上把连接关系画清楚，再进 EDA。"
    )
    + figure("assets/pcb_sketch.jpg", "图 8-1 手绘草图：三只电阻的位置都留了，最后只用上两只", 520)
    + p(
        "画之前先算电流：红光 LED 正向压降约 2.0 V，CR2032 标称 3 V，串 100 Ω 后 "
        "(3 − 2) / 100 ≈ 10 mA；两颗就是 20 mA，这颗纽扣电池撑得住。"
        "限流电阻按“一颗 LED 一只”配，不让它们共用。"
    )
    + figure("assets/pcb_schem.jpg", "图 8-2 EDA 里的原理图：B1 CR2032 → U2 开关 → 两路 LED + 100 Ω → 地", 620)
    + table(
        "表 8-1　元件清单",
        ["位号", "规格", "数量"],
        [
            ["B1", "CR2032 电池座（BS-2-1）", "1"],
            ["U2", "SS12D00G2 拨动开关（1 公共 + 2 选择）", "1"],
            ["LED1 / LED2", "0805 红光", "2"],
            ["R1 / R2", "0805，100 Ω", "2"],
        ],
    )
    + p(
        "转 PCB 先摆固定件：电池座和开关的位置由外壳和手指决定，先定死；LED 摆在能被看见的一侧、"
        "两颗对称；电阻紧挨 LED，别让同一条回路绕半块板。摆完再布线，线宽 0.25 mm 就够，"
        "电源和地尽量短、尽量宽。"
    )
    + figure("assets/pcb_render.jpg", "图 8-3 3D 预览：电池座压在板子一侧，LED 与开关都放在正面，方便装壳", 520)
    + p("画完跑 DRC：线宽、间距、短路、未连接。报错逐条看，不能只点“忽略”。"),
    work="双 LED 开关小板：CR2032 供电 + 拨动开关 + 两颗 0805 红光 LED",
    problem="草图里两颗 LED 是共用一个电阻画的（R3 那个位置），转原理图时才发现并联共阻会分压、"
    "两颗亮度不一致；改成 R1、R2 各 100 Ω 之后才定稿。",
    gain="先算再画，别先画后算；有机械约束的器件（电池座、开关）先定位置，布线自然短。",
)

# -------------------------------------------------------------- 9 激光切割
PAGES[9] = chapter(
    "2026-11-26",
    "矢量图准备、功率 / 速度 / 遍数、材料与焦点；切缝要补偿。",
    p(
        "流程是：CAD 出 DXF → 排版（留间距、走最短路径）→ 设参数 → 试切小样 → 正式切。"
        "参数不是固定的，换一批板材就要重新试。"
    )
    + table(
        "表 9-1　3 mm 亚克力试切记录",
        ["功率", "速度", "遍数", "结果"],
        [
            ["60%", "12 mm/s", "1", "切不透，背面留白"],
            ["75%", "10 mm/s", "1", "能切透，边缘略糊"],
            ["70%", "8 mm/s", "1", "切透且边缘清"],
        ],
    )
    + p(
        "设计时要留切缝补偿：实际切缝约 0.15 mm，凸台与孔按 ±0.1 mm 修正，"
        "不然要么装不进、要么晃。"
    ),
    problem="第一批卡扣装不上，量出来孔比图纸小了 0.15 mm——这就是切缝；后来在图纸上把孔放大 0.15 mm 解决。",
    gain="先切 20 mm 的小样试参数，比切坏一整块板便宜得多。",
)

# -------------------------------------------------------------- 10 设计思维
def nav(i):
    items = ['<li><a href="index.html">返回首页</a></li>']
    if i > 0:
        items.append('<li><a href="%d.html">上一条：%s</a></li>' % (i - 1, TITLES[i - 1]))
    if i < len(TITLES) - 1:
        items.append('<li><a href="%d.html">下一条：%s</a></li>' % (i + 1, TITLES[i + 1]))
    return '<ul class="nav">\n  ' + "\n  ".join(items) + "\n</ul>"


def page(i):
    return """<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title}</title>
<link rel="stylesheet" href="style.css">
</head>
<body>
<h1>{course}</h1>
{nav}
<h2>{title}</h2>
{body}
<footer>{foot}</footer>
</body>
</html>
""".format(title=TITLES[i], course=COURSE, nav=nav(i), body=PAGES[i].strip(), foot=FOOT)


INDEX = """<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{course}（HTMLLog）</title>
<link rel="stylesheet" href="style.css">
</head>
<body>
<h1>{course}（HTMLLog）</h1>
<p>{who}</p>
<ul class="nav">
{items}
</ul>
<h2>相关链接</h2>
<ul>
  <li><a href="https://gitee.com/hmxkkk/codes2thingstext">Gitee：hmxkkk/codes2thingstext</a></li>
  <li>课程示例站点：<a href="https://swjtufablab.github.io/codes2things-people/">swjtufablab.github.io/codes2things-people</a></li>
</ul>
<footer>{foot}</footer>
</body>
</html>
"""

STYLE = """/* 仅定义文字、网页背景、链接等颜色；版式保持极简 */
body {
  background-color: #ffffff;
  color: #333333;
  max-width: 860px;
  margin: 0 auto;
  padding: 24px 20px 60px;
  line-height: 1.75;
  font-family: -apple-system, "Segoe UI", "Microsoft YaHei", sans-serif;
}
h1 {
  color: #003366;
  font-size: 1.4em;
  border-bottom: 2px solid #dfe6ee;
  padding-bottom: 8px;
}
h2 {
  color: #006699;
  font-size: 1.15em;
  margin-top: 1.6em;
}
h3 {
  color: #006699;
  font-size: 1.02em;
  margin-top: 1.4em;
}
a {
  color: #0066cc;
}
a:visited {
  color: #663399;
}
ul, ol {
  padding-left: 1.4em;
}
ul.nav {
  list-style: none;
  padding-left: 0;
  border-left: 3px solid #dfe6ee;
  padding: 4px 0 4px 12px;
}
li {
  margin: 4px 0;
}
figure {
  margin: 1.2em 0;
  text-align: center;
}
figure img {
  border: 1px solid #dde3ea;
  border-radius: 4px;
  max-width: 100%;
  height: auto;
}
figcaption {
  color: #666666;
  font-size: 0.88em;
  margin-top: 6px;
}
table {
  border-collapse: collapse;
  width: 100%;
  margin: 1em 0;
  font-size: 0.94em;
}
th, td {
  border: 1px solid #dde3ea;
  padding: 6px 8px;
  text-align: left;
  vertical-align: top;
}
th {
  background: #f4f7fa;
  color: #003366;
}
pre {
  background: #f6f8fa;
  border-left: 3px solid #6c8fb5;
  padding: 10px 12px;
  overflow-x: auto;
  font-size: 0.86em;
  line-height: 1.55;
}
code {
  font-family: Consolas, "Courier New", monospace;
}
caption {
  caption-side: top;
  text-align: left;
  color: #666666;
  font-size: 0.88em;
  padding-bottom: 4px;
}
.note {
  color: #666666;
  font-size: 0.9em;
}
footer {
  margin-top: 3em;
  border-top: 1px solid #dfe6ee;
  padding-top: 10px;
  color: #888888;
  font-size: 0.85em;
}
"""


def main():
    with open(os.path.join(ROOT, "style.css"), "w", encoding="utf-8", newline="\n") as f:
        f.write(STYLE)

    items = "\n".join('  <li><a href="%d.html">%s</a></li>' % (i, t) for i, t in enumerate(TITLES))
    with open(os.path.join(ROOT, "index.html"), "w", encoding="utf-8", newline="\n") as f:
        f.write(INDEX.format(course=COURSE, who=WHO, items=items, foot=FOOT))

    for i in range(len(TITLES)):
        with open(os.path.join(ROOT, "%d.html" % i), "w", encoding="utf-8", newline="\n") as f:
            f.write(page(i))

    print("wrote index.html + %d pages + style.css" % len(TITLES))


if __name__ == "__main__":
    main()
