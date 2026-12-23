/**
 * 从代码到实物 · HTMLLog 内容数据（呙宣羽 · 2026 秋）
 * 含 15 节课与 12 个板块。
 */
window.COURSE_DATA = {
  "course": {
    "title": "从代码到实物",
    "en": "FROM CODE TO MATTER",
    "subtitle": "DIY 半导体设备 · 个人课程日志",
    "term": "2026 秋",
    "cohort": "2025级大功率半导体",
    "studentName": "呙宣羽",
    "studentId": "2025114650",
    "schedule": "每周三下午",
    "repo": "https://gitee.com/xixiooc/2025114650guoxuanyu",
    "intro": "从创客文化、3D 设计与打印，到电子焊接、嵌入式计算、激光切割和中期项目。把过程、资料和踩过的坑，留成一份可以随时回看的档案。"
  },
  "lessons": [
    {
      "id": "lesson-01",
      "no": 1,
      "title": "创客与 Git 项目管理",
      "en": "MAKER & GIT",
      "summary": "第一节课从创客文化和课程路径讲起，并开始接触 Git / Gitee：一边理解从想法到实物的过程，一边把课程资料和自己的日志放进可管理的仓库里。",
      "date": "2026.09.30",
      "status": "done",
      "milestone": false,
      "tags": [
        "创客",
        "Git / Gitee",
        "课程导览"
      ],
      "notes": [
        "9 月 30 日，课程正式开始。第一讲把“什么是创客”和“Git 项目管理”放在一起，内容分为创客与课程导览、Git 项目管理两部分。",
        "创客部分围绕“从想法到实物”展开。一个作品通常从发现问题和明确需求开始，经过方案设计、原型制作和反复迭代，最后形成可以展示的成果。后续的 3D 设计、3D 打印、电子焊接、嵌入式计算和激光切割，都是这条路径上的具体工具。",
        "Git 部分解决的是“怎样把过程留下来”。代码、网页和文档每修改一次都可以提交一次，之后可以回看、比较，必要时回到之前的版本。",
        "我在 Gitee 上建立了自己的日志仓库 2025114650guoxuanyu，第一次提交的说明是“第一讲：建立个人日志仓库”。仓库里先放了个人介绍，后面每上完一节课，就继续把笔记、图片和代码提交进去。",
        "第一次接触 Gitee 时，账号、昵称和访问令牌容易混淆；部分操作还会触发 2FA。把令牌保存好，后面提交仓库和更新日志都会用到。"
      ],
      "questions": [
        "真正开始建仓库之前，软件安装和账号配置往往比建仓库本身更花时间。Git 的安装路径、用户名和邮箱、Gitee 的访问令牌，任何一项没对上都会报错。比较稳妥的顺序是先把 Git 装好，用命令行确认版本，再配置用户名和邮箱，最后回到 Gitee 建仓库。",
        "第一次使用 Gitee，最容易卡住的是仓库和登录。仓库不需要在第一次课就建好，可以等思路清楚后再创建；登录网页时使用账号密码，通过 Git 提交时，密码处通常填写 Gitee 生成的访问令牌，而不是登录密码。",
        "如果账号启用了 2FA，创建仓库或进行敏感操作时还需要在认证器中完成验证。用户名是注册时填写的账号，不是显示用的昵称。把这些信息区分清楚，后面的提交会顺利很多。"
      ],
      "materials": [
        "课程资料与软件清单（飞书 wiki）：https://my.feishu.cn/wiki/Eq4awbjQCiMt5JkWxgxcIVHtnre?from=from_copylink",
        "Git 基础与软件安装教程（B 站）：https://www.bilibili.com/video/BV1hupCz1EJy",
        "我的日志仓库（Gitee）：https://gitee.com/xixiooc/2025114650guoxuanyu"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/gitee-profile.png",
          "caption": "Gitee 个人主页与 2025114650guoxuanyu 仓库",
          "fit": "contain"
        }
      ]
    },
    {
      "id": "lesson-02",
      "no": 2,
      "title": "3D 设计（建模）",
      "en": "3D DESIGN",
      "summary": "从二维草图到一个可打印的三维模型：用 Fusion 360 练习拉伸、旋转、扫掠、放样和布尔运算，完成一枚个性戒指和一只桌面笔筒。",
      "date": "2026.10.14",
      "status": "done",
      "milestone": false,
      "tags": [
        "Fusion 360",
        "建模",
        "个性戒指",
        "笔筒"
      ],
      "notes": [
        "10 月 14 日的课从 3D 建模开始。课程使用 Fusion 360，它同时支持实体和曲面建模，适合从二维草图一步步做出可制造的结构。",
        "拉伸、旋转、扫掠、放样和合并，是把草图变成实体的几种基本操作。练习是一枚个性戒指：先画 2 mm × 6 mm 的截面，在距离截面 10 mm 处画旋转轴，绕轴旋转 360° 得到指环。",
        "文字要贴合圆弧：先测量指环周长，在平行于轴线的平面上投影边线，按周长画矩形，加入文字并分解，再用凸雕把文字做出来；倒角后检查实体，导出 STL。",
        "除了戒指，我还用 Fusion 360 做了一只桌面笔筒。笔筒同样从草图开始，通过拉伸做出筒身和底部，再检查壁厚、开口和底部是否封闭，最后导出 STL。",
        "两件模型都放在这条课程记录和 3D 设计板块的素材位，可以直接在网页里旋转查看，也可以下载 STL。"
      ],
      "questions": [
        "Fusion 360 的安装、教育许可和首次启动会比普通软件多几步，界面里的命令也比较多。先把视图操作、草图工具和常用命令的位置走一遍，再跟着讲义做戒指，能少走很多弯路。",
        "戒指建模的关键是让文字贴合圆弧：旋转轴和截面的距离决定指环半径，尺寸改动后要重新测量周长；文字要在与轴线平行的平面上投影，再分解、做凸雕。草图平面或尺寸选错，文字就会偏离；导出前还要确认模型是封闭实体，避免打印时出现破面。",
        "做笔筒时，最容易忽略的是壁厚和底部。壁太薄打印出来容易变形，底部没有封闭就会漏空；导出前要用剖面或实体检查确认模型是封闭的。"
      ],
      "materials": [
        "3D 建模讲义：个性戒指（凸雕刻字）（PDF）：assets/files/personal-ring.pdf"
      ],
      "media": [
        {
          "type": "model",
          "key": "ring",
          "src": "assets/models/ring.stl",
          "caption": "个性戒指 · 3D 设计练习（约 13.6 × 13.6 × 6 mm）"
        },
        {
          "type": "model",
          "key": "pen-holder",
          "src": "assets/models/pen-holder.stl",
          "caption": "桌面笔筒 · 3D 设计练习（可旋转查看、下载 STL）"
        }
      ]
    },
    {
      "id": "lesson-03",
      "no": 3,
      "title": "3D 打印",
      "en": "3D PRINTING",
      "summary": "把模型真正打印出来：使用拓竹打印机，在 9318 上机；把 STL 切片、打印、取件和后处理走一遍，也记录了打印过程中的问题。",
      "date": "2026.10.21",
      "status": "done",
      "milestone": false,
      "tags": [
        "拓竹",
        "3D 打印",
        "切片",
        "后处理"
      ],
      "notes": [
        "10 月 21 日的 3D 打印课在 9318 上机，使用拓竹打印机。打印的模型来自 Fusion 导出的 STL。",
        "打印前要检查模型、确定摆放方向并完成切片；打印后处理支撑和毛刺，再检查尺寸和装配。",
        "我打印的是白色的桌面收纳盒、打印过程中的结构件，以及两个白色的支架件。收纳盒带抽屉和小格，打印时需要给抽屉留出间隙；支架件有圆孔和卡槽，取件后还要把支撑清理干净。",
        "上机时最直观的感受是：模型本身没问题，也可能因为平台不粘、第一层太厚或太薄、支撑不足、翘边、拉丝而失败。先用小测试件确认第一层和平台状态，再打印正式模型，会稳一些。",
        "课上还介绍了“真实需求”项目：从真人需求出发，经过沟通、测量、建模、打印、交付、拍照和复盘，完成一个闭环。重点是真实客户和真实反馈，而不是编一个需求。"
      ],
      "questions": [
        "第一次上机，模型本身没问题也可能打印失败：平台不粘、第一层太厚或太薄、支撑没加、翘边、拉丝，甚至打到一半脱落。比较稳妥的做法是先用小测试件确认第一层和平台状态，再打印正式模型；切片前检查模型是否封闭、摆放是否稳，打印后把失败样件留下来对比参数。遇到问题先找助教或有经验的同学，不要一个人反复试。",
        "取件和后处理也有讲究：热床没冷就硬撬会伤平台和模型，支撑要在合适的角度剪，毛刺和拉丝可以用镊子、剪钳或打磨处理。装配前先干装一遍，确认卡槽和孔位能对上。",
        "真实需求项目最重要的是沟通和闭环：先确认客户真正要解决的问题，测量尺寸，再决定建模方案；交付前提前说明这是练手作品、可能不完美，反而更容易拿到真实反馈。"
      ],
      "materials": [
        "学院 3D 打印需求认领表（WPS 云文档）：https://www.kdocs.cn/l/ciMu3BUaxZCS"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/print-process.jpg",
          "caption": "打印机正在打印白色零件：首层、支撑与填充",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "video",
          "src": "assets/videos/print.mp4",
          "caption": "3D 打印过程记录",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/print-drawer.jpg",
          "caption": "3D 打印完成的白色桌面收纳盒（带抽屉）",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/print-parts.jpg",
          "caption": "打印完成的两个白色支架件",
          "fit": "contain",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "lesson-04",
      "no": 4,
      "title": "C 语言工作坊",
      "en": "C WORKSHOP",
      "summary": "这节课的主角不是语法，而是开发环境：在 Windows 上装 WSL、Debian、编译器和编辑器，把第一个 C 程序跑起来。",
      "date": "2026.10.28",
      "status": "done",
      "milestone": false,
      "tags": [
        "C 语言",
        "WSL",
        "开发环境"
      ],
      "notes": [
        "10 月 28 日的课是 C 语言工作坊。课堂没有从语法第一页讲起，主要时间都花在装开发环境：WSL、Debian、编译器和编辑器。",
        "环境准备比写代码琐碎得多。先启用 WSL，再从 Microsoft Store 或离线安装包装 Debian，设置用户名和密码，确认终端能打开；编辑器可以用 Visual Studio、VS Code（装 C/C++ 扩展）或 Dev-C++，没有规定必须用哪一种。",
        "这节课的重点不是语法，而是把工具链走通：代码在哪里写、用什么编译、报错去哪里看。我在 VS Code 里写了 hello.c，在 WSL 终端里用 gcc 编译并运行，终端输出 Hello, C!",
        "安装时最容易卡在网络和商店：Microsoft Store 下载失败、WSL 没启用、Debian 装好却启动不了、编辑器找不到编译器。可以换离线安装包，或者去 9318 用教育网测试；工作坊指南里也给了手动安装步骤。",
        "群里还发了 K&R 的《C 程序设计语言》PDF，后面写练习时可以当语法参考。"
      ],
      "questions": [
        "软件安装是这节课最大的困难。开始以为跟着教程点几步就行，实际会遇到 WSL 未启用、商店下载失败、Debian 启动不了、编辑器找不到编译器等问题。比较有效的排查顺序是：先确认 WSL 能用，再确认 Debian 能启动，最后处理编辑器和编译命令；哪一步报错就停在哪一步，不要同时改几个地方。",
        "教程的方法不是唯一的。老师没有要求必须按教程走，用 Microsoft Store、离线包、Visual Studio、VS Code 或 Dev-C++ 都可以，只要最后能写、能编译、能运行。先选一条能走通的路，把第一个程序跑起来，再换更顺手的工具。",
        "以前在现成环境里写程序时，注意力都在语法上；这次从零装环境，反而暴露了工具链的细节。把环境问题解决一次，后面写代码会省很多时间。"
      ],
      "materials": [
        "C 语言工作坊指南（Gitee）：https://gitee.com/fablabswjtu/fablab-activities/blob/master/maker/2026-10-c-language-workshop/docs/2026-10-c-language-workshop-steps.md"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/c-hello.png",
          "caption": "在 VS Code 中编写 hello.c，并在 WSL 终端里用 gcc 编译、运行",
          "fit": "contain"
        }
      ]
    },
    {
      "id": "lesson-05",
      "no": 5,
      "title": "电子焊接",
      "en": "SOLDERING",
      "summary": "认识焊接工具和电路板，练习在练习板上焊电阻，焊多功能信号发生器板和 LED 训练板；记录了电容反接爆裂、焊盘损坏和贴片虚焊的排查。",
      "date": "2026.11.04",
      "status": "done",
      "milestone": false,
      "tags": [
        "焊接工具",
        "电阻焊接",
        "信号发生器",
        "LED 训练板"
      ],
      "notes": [
        "11 月 4 日的课是电子焊接。课上先认识工具和耗材：焊锡丝、电烙铁、烙铁架、高温海绵、斜口钳、吸锡器、松香，以及电路板上的焊盘、通孔和走线。",
        "老师讲了电路板的基本知识：焊盘和通孔的作用、元件面与焊接面、极性元件的方向，以及虚焊、连锡、假焊这些常见问题。真正动手前，先练习焊接练习板上的电阻。",
        "练习从电阻开始：引脚穿过焊盘，先给烙铁头挂一点锡，再同时加热焊盘和引脚，送锡、撤锡、撤烙铁；焊点要小而亮，呈圆锥状，不能堆成一团。",
        "我焊了一块多功能低频信号发生器板。上电测试时，因为电源正负极接反，板上的电解电容爆裂了。电容内部电解液受热膨胀，外壳开裂，旁边的元件和板面也被熏黄。",
        "后来又焊了 LED 训练板和绿色电路板。有一块板子的焊盘在反复加热后损坏脱落，还有一个贴片元件没有焊好，通电后对应位置不亮或接触不良。",
        "集中训练时也继续练了贴片焊接：贴片元件没有长引脚，先用镊子摆正，在一个焊盘上固定，再焊另一端；引脚密的芯片要补一点助焊剂，连锡时用吸锡带或吸锡器清理。"
      ],
      "questions": [
        "电容爆裂的直接原因是电源反接。电解电容有正负极，接反后等效电阻很小，电流很大，内部电解液受热膨胀，最终把外壳顶开。上电前一定要核对电源正负极、电容方向和板子丝印，先用限流电源或低压试一下，确认没有短路再通电；有条件的话可以加防反接二极管或保险。",
        "焊盘损坏通常和温度过高、停留时间太长、反复加热或用力撬元件有关。焊盘掉了可以先刮开附近的走线，用飞线把元件引脚接到该连的焊盘或过孔上；贴片元件没焊好，往往是定位偏了、某一端没吃到锡，或者焊锡只堆在引脚上没有形成焊点。补焊前先加助焊剂，重新加热让焊锡流动，再用放大镜或万用表检查。",
        "电烙铁温度不够或停留时间太短，焊锡化不开，容易形成虚焊；温度太高、停留太久又会伤焊盘和元件。练习时先让烙铁头吃锡，再同时加热焊盘和引脚，看到焊锡铺开就撤，焊点发亮、饱满即可。焊接时注意通风，烙铁放在架上，不要碰到电源线。"
      ],
      "materials": [],
      "media": [
        {
          "type": "image",
          "src": "assets/images/solder-tools.png",
          "caption": "焊接工具与耗材：焊锡丝、烙铁架、斜口钳、吸锡器、松香",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/solder-signal-board.jpg",
          "caption": "多功能低频信号发生器电路板：电源反接后电解电容爆裂",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/solder-led-1.jpg",
          "caption": "LED 训练板（点亮）",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/solder-led-2.jpg",
          "caption": "LED 训练板（另一角度）：焊盘损坏与贴片虚焊的排查",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/solder-power-board.jpg",
          "caption": "绿色电路板与电池盒连线",
          "fit": "contain",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "lesson-06",
      "no": 6,
      "title": "嵌入式计算（上）",
      "en": "EMBEDDED I",
      "summary": "认识 Arduino UNO 和 LCD1602 液晶屏，从接线、上传程序到显示字符，理解微控制器的输入与输出。",
      "date": "2026.11.11",
      "status": "done",
      "milestone": false,
      "tags": [
        "Arduino UNO",
        "LCD1602",
        "I2C",
        "烧录"
      ],
      "notes": [
        "11 月 11 日开始嵌入式计算。课上用的是 Arduino UNO，通过 USB 线和电脑连接，在 Arduino IDE 里写程序、编译、上传。",
        "除了开发板，还接触了 LCD1602 液晶屏（QAPASS），通过 I2C 转接板和 UNO 连接。I2C 只需要 SDA、SCL 两根信号线，再加上 VCC 和 GND，比直接接 16 根引脚省很多线。",
        "接线时要看清转接板上的 SDA、SCL、VCC、GND，电源电压和正负极不能接反；屏幕不亮或只亮背光时，先检查电源、对比度电位器和 I2C 地址，再看程序里用的引脚是否正确。",
        "程序部分从最基础的初始化、显示字符开始，理解 setup() 和 loop() 的区别：setup() 只执行一次，loop() 会反复执行。"
      ],
      "questions": [
        "Arduino 第一次使用时，最容易卡在端口和驱动：板子插上电脑后，工具里的端口没有出现，通常是数据线只能供电不能传数据、驱动没装好或端口被占用。先确认数据线、换一个 USB 口，再回到 IDE 选择正确的板和端口。",
        "LCD1602 不显示字符时，先看背光是否亮，再调对比度电位器；I2C 版本还要确认地址，常见地址有 0x27 和 0x3F。接线松动、SDA/SCL 接反、VCC 和 GND 接反都会导致不显示，排查时按“电源—接线—地址—程序”的顺序逐项确认。"
      ],
      "materials": [],
      "media": [
        {
          "type": "image",
          "src": "assets/images/embedded-arduino.jpg",
          "caption": "Arduino UNO 开发板与 USB 连线",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/embedded-lcd.jpg",
          "caption": "Arduino UNO 连接 LCD1602（QAPASS）与 I2C 转接板",
          "fit": "contain",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "lesson-07",
      "no": 7,
      "title": "嵌入式计算（下）",
      "en": "EMBEDDED II",
      "summary": "继续嵌入式：用 Arduino 控制舵机机械臂，配合摇杆输入，完成一台可以动手操作的机械臂成品。",
      "date": "2026.11.18",
      "status": "done",
      "milestone": false,
      "tags": [
        "舵机",
        "机械臂",
        "摇杆",
        "调试"
      ],
      "notes": [
        "11 月 18 日继续嵌入式。这次的控制对象是机械臂：木质结构件由激光切割完成，关节处用舵机驱动，控制板是 Arduino。",
        "机械臂的每个关节对应一个舵机，舵机有三根线：电源、地、信号。多舵机同时工作时，电流会明显增大，所以供电要单独考虑，控制板和舵机之间要共地。",
        "输入用摇杆模块，摇杆的 X、Y 轴是模拟量，接到 Arduino 的模拟输入引脚；程序读取摇杆的数值，再映射成对应舵机的角度。",
        "机械臂成品放在素材区，旁边是摇杆控制板。装配时要注意舵机的中位、连杆的方向和螺丝的松紧，先调好机械中位再写程序，能少很多“角度对不上”的问题。"
      ],
      "questions": [
        "舵机抖动、发热或一通电动一下就乱转，常见原因是供电不足和共地没做好。舵机启动瞬间电流很大，直接用 Arduino 的 5V 引脚带多个舵机容易掉压；用外部电源给舵机供电，再把外部电源的地和 Arduino 的地连在一起。",
        "机械臂的动作不对，先别急着改程序：检查舵机的中位、摇杆的映射范围、连杆的安装方向，以及每个舵机对应的引脚。机械上先能顺畅地手动转动，再上电测试，会更容易定位问题。"
      ],
      "materials": [],
      "media": [
        {
          "type": "image",
          "src": "assets/images/embedded-robot-arm.jpg",
          "caption": "嵌入式成品：舵机机械臂与摇杆控制板",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "video",
          "src": "assets/videos/embedded.mp4",
          "caption": "机械臂与嵌入式控制记录",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "lesson-08",
      "no": 8,
      "title": "PCB 设计",
      "en": "PCB DESIGN",
      "summary": "从原理图到 PCB 布局：用两个 LED、两个 100 Ω 限流电阻、电池盒和 USB 接口做一块小电路板，并把人物线稿放进板面。",
      "date": "2026.11.25",
      "status": "done",
      "milestone": false,
      "tags": [
        "原理图",
        "布局",
        "布线",
        "3D 预览"
      ],
      "notes": [
        "PCB 设计课从原理图开始。电路很简单：两个 LED（LED3、LED4）各自串联一个 100 Ω 限流电阻（R1、R2），由电池盒 B1 或 USB 接口 U 供电。",
        "在原理图里把电源、地、LED 和电阻的连接关系画清楚，检查每个网络是否连通；LED 有正负极，电阻没有方向，电池盒和 USB 接口的引脚也要看清。",
        "PCB 布局时，先定板框和安装孔，再摆放电池盒、USB 接口、LED 和电阻。电池盒占面积最大，要先放；LED 和电阻靠近对应的走线，尽量让连线短、少交叉。",
        "布线用了两层：红色和蓝色代表不同层的走线，过孔连接上下层。走线要避开焊盘和板边，电源和地尽可能短而粗，最后用 3D 预览检查器件是否干涉、接口方向和丝印是否被挡住。",
        "我给板面加了一幅人物线稿。线稿用细线放在板子上，和走线、丝印叠在一起；3D 预览里能看到线稿、电池座、USB 接口和 LED 的相对位置。",
        "最后检查：DRC 有没有报错、焊盘和过孔是否完整、板框是否闭合、器件封装和实际元件是否对得上。"
      ],
      "questions": [
        "原理图里网络没连全、LED 极性接反、电池座引脚顺序看错，都会让板子做出来不工作。画完原理图后要用网络高亮逐个检查，尤其是电源和地；LED 的长脚/短脚和封装 marking 要对应。",
        "布局布线时，电池座和 USB 接口这类大器件先放，再放小元件；走线不要直角、不要穿过焊盘，电源线比信号线粗一些。DRC 报错要逐条看，不能直接忽略。",
        "丝印和板面图案不能压到焊盘；3D 预览能帮助检查电池座、USB 接口和外壳的干涉。打样前最好再核对一次板框、安装孔和接口位置。"
      ],
      "materials": [],
      "media": [
        {
          "type": "image",
          "src": "assets/images/pcb-schematic.jpg",
          "caption": "PCB 原理图：两个 LED 串联 100 Ω 电阻，由电池盒 B1 / USB 接口 U 供电",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/pcb-layout.jpg",
          "caption": "PCB 布局与布线：板框、红蓝两层走线、电池座、USB 接口和人物线稿",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/pcb-3d.jpg",
          "caption": "PCB 3D 预览：电池座、USB 接口、LED 与电阻的装配位置",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/pcb-art.jpg",
          "caption": "PCB 板面人物线稿（蓝底白线）",
          "fit": "contain"
        }
      ]
    },
    {
      "id": "lesson-09",
      "no": 9,
      "title": "激光切割",
      "en": "LASER",
      "summary": "用激光切割机切木质机械臂零件，并雕刻姓名牌和书签；记录排版、切割参数、装配和成品。",
      "date": "2026.11.25",
      "status": "done",
      "milestone": false,
      "tags": [
        "激光切割",
        "激光雕刻",
        "机械臂木件",
        "姓名牌",
        "书签"
      ],
      "notes": [
        "激光切割课上，我们用激光切割机切木质零件。先在矢量软件里排版，设置切割和雕刻的功率、速度、次数，再把板材固定好、对好焦距。",
        "机械臂的木质结构件就是激光切割出来的：连杆、齿轮、底板和连接片排在同一张板上，切完后再和舵机、螺丝一起装配。切割时要注意木板的纹理和厚度，卡槽的公差太紧装不进去、太松又会晃。",
        "我还用激光雕刻做了两块小作品：一块木质姓名牌，上面有西南交通大学校徽、姓名“呙宣羽”和学号“2025114650”；另一块是木质书签，刻着“自强不息 竢实扬华”和人物图案。",
        "激光切割和雕刻的差别在于功率和速度：切穿要能量足，雕刻只需要在表面留下痕迹。排版时尽量把零件排紧，但也要留出足够间距，避免切完后零件互相粘连或者掉进废料里。",
        "切割时要注意安全：不要直视激光，机器运行时不要打开盖子，板材要固定牢，切完等机器停止再取件。"
      ],
      "questions": [
        "激光切割前先在矢量软件里排版，确认板厚、焦距和切割顺序；切穿需要足够的功率，雕刻只留表面痕迹。",
        "木质零件的卡槽公差要试装：太紧可以轻微打磨，太松就要改图纸或用胶固定。",
        "切割时不要直视激光，机器运行时不要开盖，板材要固定牢，切完等机器停止再取件。"
      ],
      "materials": [],
      "media": [
        {
          "type": "image",
          "src": "assets/images/laser-parts.jpg",
          "caption": "激光切割机上的机械臂木质零件：齿轮、连杆与底板",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/laser-nameplate.jpg",
          "caption": "激光雕刻的木质姓名牌：校徽、姓名与学号",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/laser-bookmark.jpg",
          "caption": "激光雕刻的木质书签：自强不息 竢实扬华",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/laser-sheet.jpg",
          "caption": "刚从激光切割机取下的木板：机械臂零件",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "video",
          "src": "assets/videos/laser.mp4",
          "caption": "激光切割过程记录",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "lesson-10",
      "no": 10,
      "title": "中期项目 · 自主制作（一）",
      "en": "MIDTERM I",
      "summary": "中期项目第一阶段：做一个陆空两栖机器人。ESP32（S2 Mini）负责四个舵机的 WiFi 网页控制，STM32 负责四个电调/无刷电机、能源模块和 MPU-9250 姿态传感器；当前 ESP32 舵机代码为两路调试版，后续扩展到四路。",
      "date": "2026.12.02",
      "status": "done",
      "milestone": true,
      "tags": [
        "中期项目",
        "ESP32",
        "陆空两栖",
        "舵机",
        "四路电调",
        "MPU-9250"
      ],
      "notes": [
        "项目一句话：做一个陆空两栖机器人。ESP32（S2 Mini）控制四个舵机，负责陆地和空中模式的切换；STM32 控制四个电调/无刷电机、能源模块和 MPU-9250 姿态传感器。",
        "我具体做了：ESP32 的舵机控制程序和手机网页；STM32 的四路电调 PWM、MPU-9250 姿态读取和能源/供电接线；SolidWorks 的机身中体、折叠臂和电机座建模与装配。",
        "ESP32 部分：S2 Mini 开 WiFi 热点 S2Mini-Servo，密码 12345678；手机连上后打开 http://192.168.4.1，点击页面按钮让舵机 1 和舵机 2 同步反向转动（0°→90° / 90°→0°），再点一次返回。",
        "舵机用 50 Hz PWM、500–2500 μs 脉宽、14 位分辨率，每 10 ms 走 1°，0°→90° 约 0.9 秒，动作比较平滑。",
        "当前这份 S2Mini_Servo_Two 代码是两路舵机调试版（IO4/IO5）；项目目标是四个舵机，后面把另外两路接到空闲 GPIO 并复制控制逻辑。",
        "STM32 部分的详细电机/电调调试记录放在下面的代码区作为前期参考；页面的重点是 ESP32 舵机控制和陆空两栖的整体方案。",
        "结构部分用 SolidWorks 建模：机身中体 1、机身中体 2、可折叠臂、电机座 1、电机座 2 五个零件，并完成装配；装配图和五个模型在素材区。"
      ],
      "questions": [
        "ESP32 的舵机 PWM 用 50 Hz、500–2500 μs，和普通舵机一致；如果舵机抖动，先检查供电和共地，再检查角度范围和步进速度。",
        "S2 Mini 开 WiFi 热点后，手机连接 S2Mini-Servo / 12345678，浏览器打开 http://192.168.4.1；如果网页打不开，先确认手机连的是热点，再看串口输出的 IP。",
        "当前代码只有两路舵机（IO4/IO5），项目目标是四路；扩展到四路时要确认剩余 GPIO 不被 WiFi/串口占用，并给舵机单独供电、共地。"
      ],
      "materials": [
        "ESP32 舵机控制代码（S2 Mini，两路调试版）：assets/files/S2Mini_Servo_Two.ino"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/midterm1-bom.png",
          "caption": "中期项目物料清单（BOM）：STM32F103C8T6 + ESP32S2 mini 双主控，2204 无刷电机 ×4、新西达 30A 电调 ×4、GY-6500、HC-05、SG90 舵机 ×4 等",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/midterm-stage1-a.jpg",
          "caption": "中期项目第一阶段：电机控制板、ST-Link、电池与电调接线",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/midterm-stage1-b.jpg",
          "caption": "中期项目第一阶段：两个涵道电机、电调与电池",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/midterm2-assembly.png",
          "caption": "SOLIDWORKS 装配图：四个涵道电机、防护圈与机身支架的装配关系",
          "fit": "contain"
        },
        {
          "type": "model",
          "key": "midterm2-central-body1",
          "src": "assets/models/midterm2-central-body1.stl",
          "caption": "机身中体 1（160 × 4 × 49 mm）"
        },
        {
          "type": "model",
          "key": "midterm2-central-body2",
          "src": "assets/models/midterm2-central-body2.stl",
          "caption": "机身中体 2（160 × 12 × 70 mm）"
        },
        {
          "type": "model",
          "key": "midterm2-foldable-arm",
          "src": "assets/models/midterm2-foldable-arm.stl",
          "caption": "可折叠臂（170 × 34 × 64.5 mm）"
        },
        {
          "type": "model",
          "key": "midterm2-motor-mount1",
          "src": "assets/models/midterm2-motor-mount1.stl",
          "caption": "电机座 1（48.5 × 4 × 48.5 mm）"
        },
        {
          "type": "model",
          "key": "midterm2-motor-mount2",
          "src": "assets/models/midterm2-motor-mount2.stl",
          "caption": "电机座 2（40 × 14 × 40 mm）"
        }
      ]
    },
    {
      "id": "lesson-11",
      "no": 11,
      "title": "中期项目 · 自主制作（二）",
      "en": "MIDTERM II",
      "summary": "继续中期项目（ESP32 陆空两栖）：ESP32 负责四个舵机的网页控制；STM32 负责四路电调/无刷电机、MPU-9250 姿态传感器和蓝牙调试，完成四涵道电机与舵机装配。",
      "date": "2026.12.09",
      "status": "done",
      "milestone": true,
      "tags": [
        "中期项目",
        "ESP32",
        "蓝牙",
        "MPU-9250",
        "四路电调",
        "舵机"
      ],
      "notes": [
        "ESP32 负责四个舵机，STM32 负责四路电调、MPU-9250 姿态传感器和蓝牙；下面记录的是电机/姿态/蓝牙的调试过程。",
        "中期项目第二阶段把第一阶段的方案扩展了：动力部分从两个涵道电机增加到四个涵道无刷电机，结构上还装了四个舵机；控制部分加入 MPU-9250/MPU-6500 姿态传感器和蓝牙模块。",
        "硬件：STM32F103C8T6 最小系统板、四个 XXD 30A 电调、四个涵道无刷电机、四个 TowerPro MG90S 舵机、MPU-9250/MPU-6500、蓝牙模块（USART3）、动力电池、ST-Link。",
        "接线：PA0–PA3 输出 TIM2_CH1–CH4 四路 50 Hz PWM 给四个电调；PB6/PB7 用软件 I2C 接 MPU 的 SCL/SDA；PB10/PB11 接蓝牙模块的 RXD/TXD（9600 baud，共地）。",
        "代码里 MPU-9250 用软件 I2C 读取加速度和角速度，做了互补滤波，得到 roll 和 pitch；蓝牙通过单字符命令控制油门：u/+ 加速、d/- 减速、0 停止、1–9 固定速度、i 查询姿态。",
        "四路电调共用 TIM2：这次 HSI 8 MHz 经 PLL 到 64 MHz，APB1 = 32 MHz，TIM2CLK = 64 MHz，PSC = 63 得到 1 MHz，ARR = 19999 得到 50 Hz。主循环里用 5 μs / 20 ms 的斜坡限速，避免油门突变。",
        "结构上四个涵道电机和四个舵机装在同一块白色框架上，舵机负责带动连杆/摆臂动作。最终版的舵机调试视频记录了这个阶段；调试前先调机械中位，再上电，舵机电源和 STM32 要共地。",
        "从第一阶段到第二阶段，最大的变化是通道数、供电和结构复杂度都上来了。四路电调同时启动电流很大，调试时先不装桨叶，用限流电源确认接线和转向，再逐步加油门。"
      ],
      "questions": [
        "四路 PWM 同时输出时，先把 PSC/ARR 重新算一遍：STM32F103 用 HSI 8 MHz 经 PLL 可以到 64 MHz，APB1 分频后 32 MHz，但 TIM2CLK 是 64 MHz；PSC=63 得到 1 MHz，ARR=19999 得到 20 ms。算错时基，电调会只响不转或者频率不对。",
        "蓝牙模块和 MPU 都不一定一次就通：蓝牙要交叉接 TX/RX、共地，波特率 9600；MPU 软件 I2C 要在 PB6/PB7 开漏并加上拉，地址可能是 0x68 或 0x69，WHO_AM_I 可能是 0x70 或 0x71。先分别确认模块能通信，再把它们放进主循环。",
        "四个电调同时启动，电源压降和电流冲击比两个电机大得多；舵机也是大电流负载。调试时先不装桨叶、固定好结构，用限流电源或足够余量的电池，确认共地和正负极；遇到异常立即断电。"
      ],
      "materials": [],
      "media": [
        {
          "type": "image",
          "src": "assets/images/midterm2-model.jpg",
          "caption": "中期项目第二阶段：四个涵道电机 + 四个舵机的最终模型",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "video",
          "src": "assets/videos/midterm2-servo.mp4",
          "caption": "最终版舵机调试",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "lesson-12",
      "no": 12,
      "title": "中期项目 · 自主制作（三）",
      "en": "MIDTERM III",
      "summary": "中期项目第三阶段（ESP32 陆空两栖）：ESP32 负责四个舵机；STM32 负责四路电调和飞控，第二版代码加入姿态 PID 和蓝牙飞行模式；重新校准四个电机，并记录了试飞失败（机身不平衡、重心不稳）的过程。",
      "date": "2026.12.16",
      "status": "done",
      "milestone": true,
      "tags": [
        "中期项目",
        "ESP32",
        "飞控",
        "PID",
        "电机校准",
        "试飞"
      ],
      "notes": [
        "ESP32 负责四个舵机，STM32 负责四路电调和飞控；下面记录第二版飞控代码和试飞过程。",
        "第三阶段主要做飞控调试。第二版代码在原来的蓝牙控制、MPU-9250 和四路电调基础上，加入了飞行模式（f/g）、姿态 PID（roll/pitch/yaw）和 X 型四旋翼混控。",
        "调试中发现，之前单个电机的转速和其他电机不同，给它信号时四不转，一度误判为电调损坏；后来通过 5、6、7 等实验发现 M2 电机明显落后其他电机，初始油门比其他电机更高。重新校准后，四个电机实现了同步运转。",
        "机身电机俯视图：M1 前左、M2 前右、M3 后左、M4 后右。第二版代码里的 Flight_Mix 按这个 X 型布局，把油门、roll、pitch、yaw 分配到四个电调；M2 对应前右、M4 对应后右，写代码时要和实际接线一一对应。",
        "第二版飞控代码增加了 Flight_Mix：根据 roll/pitch/yaw 的目标误差和角速度做 PID，再叠加到四个电机的油门输出；蓝牙命令 f 进入飞行模式、g 退出，l/r 控制横滚目标，w/y 控制俯仰目标，n/o 控制偏航目标，h 回中。",
        "试飞时出现失败：机身不平衡、重心不稳。四个涵道电机、四个舵机、电池和控制板的重量分布不一致，机体一离地就向一侧偏；飞行模式下 PID 也会因为姿态基准和机械重心不对而难以稳定。",
        "这次失败说明飞控不是只把 PID 写进去就行：机械结构、重心、电机转向、螺旋桨方向和传感器安装方向都要先确认。后续需要重新配重、检查四个电机的推力和转向，再逐步加油门测试。",
        "制作过程包括：工作台上的器件和接线、面包板与控制板连线、四个涵道电机与舵机的装配、整机全貌，以及电机校准和试飞失败的视频。"
      ],
      "questions": [
        "四个电机不同步时，先做单电机测试：用蓝牙 a/b/c/e 分别让 M1–M4 以 1300 μs 转动，观察哪个电机起转慢、初始油门高。M2 落后其他电机，就是通过对比实验发现的；重新做油门行程校准后同步。",
        "试飞失败、机身不平衡、重心不稳，优先查机械：电池和电调的位置、四个涵道电机的安装角、舵机连杆是否卡、机架是否变形；再查飞行模式下的传感器方向、混控符号和电机编号。",
        "飞控调试要循序渐进：先不装桨叶，确认电机编号和转向；再装桨叶、低油门离地测试；每次改动只改一个变量，记录现象。试飞失败后要保留视频和现场状态，便于复盘。"
      ],
      "materials": [],
      "media": [
        {
          "type": "image",
          "src": "assets/images/midterm3-process-1.jpg",
          "caption": "制作过程：工作台上的涵道电机、电调、电池和测试设备",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/midterm3-process-2.jpg",
          "caption": "制作过程：面包板、杜邦线和机架接线",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/midterm3-process-3.jpg",
          "caption": "制作过程：四个涵道电机、舵机和控制板的装配",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/midterm3-full.jpg",
          "caption": "整机全貌：四个涵道电机 + 四个舵机 + 控制板",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "video",
          "src": "assets/videos/midterm3-build.mp4",
          "caption": "制作过程记录"
        },
        {
          "type": "video",
          "src": "assets/videos/midterm3-calibrate.mp4",
          "caption": "电机校准：重新校准四个电机的油门行程"
        },
        {
          "type": "video",
          "src": "assets/videos/midterm3-flight-test.mp4",
          "caption": "试飞失败：机身不平衡、重心不稳"
        }
      ]
    },
    {
      "id": "lesson-13",
      "no": 13,
      "title": "期末项目 · 自主制作（一）",
      "en": "FINAL I",
      "summary": "期末项目第一部分：打印五自由度机械臂和抓夹的 PLA 零件。文件一开始反复出问题，后来发现是参数已经设定好、一改动模型就消失；在排查机器和软件后终于成功开始打印。",
      "date": "2026.12.18",
      "status": "done",
      "milestone": true,
      "tags": [
        "期末项目",
        "3D 打印",
        "机械臂",
        "抓夹",
        "Bambu A1",
        "PLA"
      ],
      "notes": [
        "期末项目做一个五自由度机械臂和抓夹。第一步是把机械臂和抓夹的零件用 3D 打印机打印出来。",
        "打印文件是 Bambu Studio 的 .3mf：5自由度机械臂(2).gcode (1).3mf 和 抓夹.gcode (1).3mf。两个项目都用 0.20 mm Standard @BBL A1 预设、Bambu PLA Basic、0.4 mm 喷嘴、0.2 mm 层高、15% 网格填充、2 层墙，热床是 Textured PEI Plate。",
        "机械臂这一盘打 3 个白色零件（连杆/臂件），开启了 normal(auto) 支撑和 auto brim；抓夹这一盘是齿轮臂和底座，支撑关闭。",
        "最开始文件一直有问题：打印参数已经预先设定好，只要一改动参数，模型就会从盘面上消失；我一度怀疑打印机、软件或切片设置，反复排查。",
        "后来确认是项目参数/模型状态的问题：不要随意改动已经预设好的参数，先确认模型和盘面状态，再切片和发送打印。最后终于成功开始打印。",
        "这次也提醒我：3D 打印出错不一定是机器坏了，先检查模型是否在盘内、参数是否被改乱、切片结果是否正常，再怀疑硬件。",
        "打印过程中的照片在素材区，两个 .3mf 项目文件也可以下载。"
      ],
      "questions": [
        ".3mf 是一个完整项目文件，里面包含模型、盘面、切片参数和 G-code；打开后如果参数已经设定好，不要随便改，否则可能导致模型消失或切片失败。",
        "模型消失时先检查：模型是否在盘内、是否被隐藏/移出、盘面是否被清空、参数改动后是否需要重新摆放。",
        "打印前先看切片预览：支撑、Brim、层高、填充和热床类型；确认第一层和盘面粘附，再发送打印。"
      ],
      "materials": [],
      "media": [
        {
          "type": "image",
          "src": "assets/images/final-project-print.jpg",
          "caption": "期末项目：在 Bambu A1 上打印五自由度机械臂的白色 PLA 零件",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/final-arm-plate.png",
          "caption": "五自由度机械臂 3D 打印盘面：3 个白色连杆/臂件",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/final-gripper-plate.png",
          "caption": "抓夹 3D 打印盘面：齿轮臂和底座",
          "fit": "contain"
        },
        {
          "type": "file",
          "src": "assets/files/final-arm-5dof.3mf",
          "caption": "五自由度机械臂 3D 打印项目（.3mf）"
        },
        {
          "type": "file",
          "src": "assets/files/final-gripper.3mf",
          "caption": "抓夹 3D 打印项目（.3mf）"
        }
      ]
    },
    {
      "id": "lesson-14",
      "no": 14,
      "title": "期末项目 · 自主制作（二）",
      "en": "FINAL II",
      "summary": "期末项目第一天：打印并装配夹爪、齿轮和连杆，3 路舵机正常；步进电机不转，按供电—驱动—接线—代码—本体逐项排查，最终更换同型号步进电机恢复转动。",
      "date": "2026.12.19",
      "status": "done",
      "milestone": true,
      "tags": [
        "期末项目",
        "3D 打印",
        "夹爪",
        "步进电机",
        "调试"
      ],
      "notes": [
        "12 月 19 日是期末项目的第一天，09:50—21:30，主要做夹爪、齿轮和连杆的 3D 打印、夹爪装配，以及步进电机和 3 路舵机的联调。",
        "3D 打印阶段，模型切片后一直无法正常打印；我们先后在两间教室的两台打印机上交叉测试，试过 3MF 转 STL、核对打印机型和耗材，最后发现是源文件缺少修改权限。恢复文件修改权限后，第一件结构件打印成功。",
        "打印完成后清理并检查了夹爪、齿轮和连杆，完成夹爪装配；上电确认 3 路舵机都能正常动作。",
        "步进电机调试时发现：3 路舵机正常，步进电机完全不转。于是按“供电—驱动—接线—代码—本体”的顺序逐项排查。",
        "供电：5V 供电时电机端实测只有 0.xV，而步进电机型号是 NEMA17HS4023S（42BYGH23-A-21DH），要求 12V DC、1.0A、3.6Ω/相、静力矩 0.13N·m；改用 12V 后电机仍不转。",
        "驱动：更换驱动板后仍不转；接线：请老师协助查线并更换两根线，电机短时动作后停止，驱动芯片发烫、电机不烫；代码：请老师协助修改后仍未恢复；本体：更换同型号步进电机后立即正常转动，最终确认原步进电机本体异常。",
        "这次排查让我体会到：多设备复现能缩小范围，但不能替代源文件检查；电控排查要先量供电、核对规格，再换器件；驱动芯片发烫是必须停下来检查的信号；代码是当前薄弱环节，老师修改过的控制代码还需要整理成自己能说明、能复现的版本。",
        "夹爪 3D 模型和打印装配后的实物、调试现场的照片都放在素材区。",
        "控制代码是 ESP32-S2 Mini + A4988 兼容驱动：config.h 定义了 4 路舵机（大臂 GPIO4、中臂 GPIO5、小臂 GPIO6、爪子 GPIO17）、DHT22（GPIO7）、两路 OLED（8/9、10/11）、A4988 的 STEP/DIR/ENABLE（12/13/14）。",
        "firmware.cpp 负责 WiFi 热点 RobotArm-S2Mini、网页服务器、4 路舵机 PWM、A4988 步进脉冲、DHT22 温湿度和双 OLED 状态显示；RobotArm_S2Mini_A4988.ino 只是 Arduino IDE 的入口文件。"
      ],
      "questions": [
        "打印一直失败时，先回到源文件本身检查：文件是否可写、参数是否能保存；换打印机、转格式、换耗材只能缩小范围，不能替代这一步。",
        "电控排查按“供电—驱动—接线—代码—本体”的顺序逐项验证，先量电压、核对电机规格，再换器件；更换驱动、接线和代码后仍不转，最后换同型号电机恢复，才能确认是电机本体问题。",
        "驱动芯片发烫是必须停下来检查的信号；代码需要补注释和版本记录，否则下次遇到同类问题仍会卡住。"
      ],
      "materials": [],
      "media": [
        {
          "type": "image",
          "src": "assets/images/final-project-gripper.png",
          "caption": "夹爪 3D 模型（左）与打印装配后的实物（右）",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/final-project-hardware.jpg",
          "caption": "调试现场：ESP32、驱动板、步进电机、面包板和 3D 打印结构件",
          "fit": "contain",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "lesson-15",
      "no": 15,
      "title": "期末项目 · 自主制作（三）",
      "en": "FINAL III",
      "summary": "期末项目最后一天：齿轮返工、重新打印底座、中臂/夹爪调整；电机突然停转，确认是 12V 供电线被扯断；完成步进电机和舵机调试，形成最终成品。",
      "date": "2026.12.20",
      "status": "done",
      "milestone": true,
      "tags": [
        "期末项目",
        "结构返工",
        "供电排查",
        "最终成品"
      ],
      "notes": [
        "12 月 20 日是期末项目的最后一天，主要做结构返工、装配和电控收尾，并留下最终成品。",
        "3D 打印阶段，齿轮先后约两版出现变形；原来的底座尺寸和步进电机不匹配，所以重新打印了一个新的底座；装配过程中又发现中臂和夹爪有问题，继续返工调整。",
        "电控测试时，原本能转的步进电机突然停转，电压测得为 0V，现场一度怀疑电机损坏；检查线路后确认是 12V 供电线被扯断，并不是电机烧坏。",
        "装配时还有一颗十字螺丝被拧成圆形，失去着力点，拆卸用了约半小时。",
        "完成步进电机和舵机调试后，整机形成最终成品；14:18 拍摄了最终成品照片，画面中可见白色底座、中臂、夹爪、3 路蓝色舵机和手机端界面。",
        "这次也让我反思：0V 不是电机损坏的直接证据，先查供电、线缆和接头；重复出现的打印缺陷要从尺寸、参数、切片和材料上找原因；小螺丝也会拖慢总装；线缆管理是整机可靠性的一部分；结构问题要边装边查，尽量在小总成阶段先试装。",
        "重新打印的底座、3D 打印现场、组装过程中的两段现场视频和最终成品照片都放在素材区。",
        "最终固件版本 1.2.0-a4988-4servo：ESP32-S2 Mini 开热点 RobotArm-S2Mini，密码 ArmS2-2026，网页 192.168.4.1；网页上有大臂、中臂、小臂、爪子 4 个舵机滑块，以及底座 A4988 步进控制、温湿度显示和显示类型设置。",
        "新版接线：4 路舵机信号 GPIO4/5/6/17；舵机外部 5V 供电并共地；A4988 的 VDD 接 3.3V、VMOT 接 12V，STEP/DIR/ENABLE 接 GPIO12/13/14；DHT22 接 GPIO7；OLED1 SDA/SCL = 8/9，OLED2 = 10/11。",
        "调试记录里先确认了 3 路舵机正常；当前最终固件已经扩展到 4 路（大臂、中臂、小臂、爪子），网页上对应 4 个滑块。",
        "编译记录：程序空间 987314 bytes（75%），动态内存 77008 bytes（23%）；最终固件 merged.bin 可以整片烧录。"
      ],
      "questions": [
        "0V 不是电机损坏的直接证据；先查供电电压、线缆和接头，再决定是否更换电机。",
        "齿轮连续两版变形，只靠重打很难收敛；要记录尺寸、打印参数、切片和材料，找出变形原因；小螺丝也要用合适的批头、控制预紧力并准备备件。",
        "线缆要固定和做应力释放，尤其是需要反复搬动、插拔的样机；结构问题尽量在小总成阶段先试装，再进入整机装配。"
      ],
      "materials": [
        "新版接线与使用说明（Markdown）：assets/files/final-firmware/final-firmware-wiring.md",
        "编译记录：assets/files/final-firmware/final-firmware-build.txt"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/final-project-base.jpg",
          "caption": "第二天：重新打印底座；原来的底座尺寸与步进电机不匹配",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/final-project-print-scene.jpg",
          "caption": "3D 打印现场：齿轮/结构件返工",
          "fit": "contain"
        },
        {
          "type": "video",
          "src": "assets/videos/final-project-assembly-1.mp4",
          "caption": "机械臂组装过程中遇到的问题（现场记录 1）"
        },
        {
          "type": "video",
          "src": "assets/videos/final-project-assembly-2.mp4",
          "caption": "机械臂组装过程中遇到的问题（现场记录 2）"
        },
        {
          "type": "image",
          "src": "assets/images/final-project-final.jpg",
          "caption": "芯智臂最终成品（2026-12-20 14:18）",
          "fit": "contain"
        },
        {
          "type": "file",
          "src": "assets/files/final-firmware/RobotArm_S2Mini_A4988.ino.merged.bin",
          "caption": "最终固件（merged.bin，可整片烧录）"
        }
      ]
    }
  ],
  "sections": [
    {
      "id": "s00",
      "no": 0,
      "title": "个人简介",
      "en": "PROFILE",
      "icon": "user",
      "lead": "我是谁，为什么来上这门课，以及这学期想做成什么。",
      "desc": "用一个板块介绍自己：专业背景、兴趣方向、为什么选这门课，以及这学期想带走什么。它会是整份日志的起点。",
      "slots": [
        "自我介绍",
        "选课动机",
        "技能与兴趣",
        "本学期目标"
      ],
      "notes": [
        "我是呙宣羽，学号 2025114650，大功率半导体专业。",
        "选择这门课是因为对嵌入式感兴趣，所以没有申请用 C++ 课程替代。",
        "这学期我想造出一个桌面小机器人，同时也想把 3D 设计、3D 打印、电子焊接、嵌入式和激光切割这些环节都走一遍。",
        "目前很多内容还在从零学，但我希望把每次动手的过程、遇到的问题和最后的成品都记下来，最后能做出一个真正能动起来的实物。"
      ],
      "hideMedia": true,
      "media": []
    },
    {
      "id": "s01",
      "no": 1,
      "title": "什么是创客",
      "en": "MAKER",
      "icon": "compass",
      "lead": "创客文化、课程地图，以及一件作品从想法到实物的路径。",
      "desc": "记录创客文化的由来、课程的整体地图，以及我对「从代码到实物」的第一印象。先知道要去哪，再开始走。",
      "slots": [
        "创客是什么",
        "课程地图",
        "第一次动手",
        "我的理解"
      ],
      "notes": [
        "创客不是一种固定的职业，更像一种处理问题的方式：从生活里的真实需求出发，自己动手把想法做成可以验证的原型。",
        "这门课把“从想法到实物”拆成一条路径：发现问题、明确需求、方案设计、原型制作、测试和迭代。3D 设计、3D 打印、电子焊接、嵌入式计算、PCB 设计和激光切割，都是这条路径上的工具。",
        "第一次课先建立课程地图：知道每节课大致在做什么，也明白最后要留下的不只是一个作品，还有完整的过程记录。",
        "对我来说，创客精神还包括愿意动手试错：先做出一个能运行的最小版本，再根据结果一点点改。"
      ],
      "hideMedia": true,
      "media": []
    },
    {
      "id": "s02",
      "no": 2,
      "title": "Git 项目管理",
      "en": "GIT",
      "icon": "git",
      "lead": "仓库、提交、分支与回滚，以及这份日志的版本管理。",
      "desc": "把每一次修改留下来：仓库怎么建、提交怎么写、出了问题怎么退回。顺便记录这个网站是如何被我一点点改出来的。",
      "slots": [
        "仓库与目录",
        "常用命令",
        "提交记录",
        "踩坑记录"
      ],
      "notes": [
        "Git 的核心是版本：每完成一个小阶段就提交一次，把当时的代码、网页和文档状态保存下来。这样既能回看过程，也能在改坏之后退回之前的版本。",
        "第一次配置 Git/Gitee 时，软件安装和账号设置往往比建仓库更花时间：Git 装好后要确认命令可用，用户名、邮箱和访问令牌要一一对应。先把这些基础配置跑通，再开始提交，后面会省很多排查成本。",
        "我在 Gitee 上的仓库是 xixiooc/2025114650guoxuanyu。第一次提交的说明是“第一讲：建立个人日志仓库”，后面每补一节课的内容，就继续提交一次，让提交记录和课程进度对应起来。",
        "这个 HTMLLog 也放在同一个仓库里管理。页面用纯静态 HTML/CSS/JS，没有构建步骤，改动后直接提交就能留下记录。"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/gitee-profile.png",
          "caption": "Gitee 个人主页与 2025114650guoxuanyu 仓库",
          "fit": "contain"
        }
      ]
    },
    {
      "id": "s03",
      "no": 3,
      "title": "3D 设计",
      "en": "3D DESIGN",
      "icon": "cube",
      "lead": "建模思路、尺寸约束与装配关系。",
      "desc": "从草图到三维模型：怎么拆结构、怎么定尺寸、怎么保证零件装得进去。这里会放模型截图、尺寸草图和导出文件。",
      "slots": [
        "建模思路",
        "尺寸与结构",
        "文件导出",
        "渲染图"
      ],
      "notes": [
        "3D 设计使用 Fusion 360。它同时支持实体和曲面建模，适合从二维草图一步步做出可制造的结构。",
        "拉伸、旋转、扫掠、放样和合并，是把草图变成实体的基础操作。练习以一枚个性戒指为例：先画 2 mm × 6 mm 的截面，在距离截面 10 mm 处画旋转轴，绕轴旋转 360° 得到指环。",
        "文字部分先测量指环周长，在平行于轴线的平面上投影边线，按周长画矩形；加入文字并分解后，用凸雕把文字做到指环表面，倒角后导出 STL。",
        "除了戒指，我还做了一只桌面笔筒：同样从草图开始，通过拉伸做出筒身和底部，再检查壁厚、开口和底部是否封闭，最后导出 STL。",
        "两件模型都放在下面的素材位，可以旋转查看；建模讲义 PDF 也在同一区域。"
      ],
      "media": [
        {
          "type": "model",
          "key": "ring",
          "src": "assets/models/ring.stl",
          "caption": "个性戒指 · 3D 设计练习（约 13.6 × 13.6 × 6 mm）"
        },
        {
          "type": "model",
          "key": "pen-holder",
          "src": "assets/models/pen-holder.stl",
          "caption": "桌面笔筒 · 3D 设计练习（可旋转查看、下载 STL）"
        },
        {
          "type": "file",
          "src": "assets/files/personal-ring.pdf",
          "caption": "3D 建模讲义：个性戒指（凸雕刻字）"
        }
      ]
    },
    {
      "id": "s04",
      "no": 4,
      "title": "3D 打印",
      "en": "3D PRINTING",
      "icon": "printer",
      "lead": "切片、材料、支撑与后处理。",
      "desc": "同一份模型，不同的摆放方向、层高和支撑会得到完全不同的结果。记录参数、失败样件和最后的成品。",
      "slots": [
        "切片参数",
        "打印过程",
        "失败与修正",
        "成品照片"
      ],
      "notes": [
        "3D 打印使用拓竹打印机，在 9318 上机。打印的模型来自 Fusion 导出的 STL。",
        "打印前要检查模型、确定摆放方向并完成切片；打印后处理支撑和毛刺，再检查尺寸和装配。",
        "我打印了白色的桌面收纳盒、打印过程中的结构件，以及两个白色支架件。收纳盒带抽屉和小格，打印时需要给抽屉留出间隙；支架件有圆孔和卡槽，取件后还要把支撑清理干净。",
        "打印中最常见的问题是平台不粘、第一层高度不对、模型摆放不稳、支撑不足，或者切片参数和材料不匹配。先用小件试打、检查首层，再打印正式模型；失败样件不要急着扔，留着对比参数，通常比只看教程更快找到原因。",
        "打印过程、打印过程中的视频和打印出来的成品都放在下面素材位。"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/print-process.jpg",
          "caption": "打印机正在打印白色零件：首层、支撑与填充",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "video",
          "src": "assets/videos/print.mp4",
          "caption": "3D 打印过程记录",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/print-drawer.jpg",
          "caption": "3D 打印完成的白色桌面收纳盒（带抽屉）",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/print-parts.jpg",
          "caption": "打印完成的两个白色支架件",
          "fit": "contain",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "s05",
      "no": 5,
      "title": "电子焊接",
      "en": "SOLDERING",
      "icon": "tool",
      "lead": "工具、焊点、贴片与排查。",
      "desc": "从工具和通孔电阻开始，练习焊点、贴片元件和虚焊排查；这里记录课堂练习、集中训练和焊好的电路板。",
      "slots": [
        "工具与材料",
        "焊接练习",
        "焊点检查",
        "安全注意"
      ],
      "notes": [
        "电子焊接课从工具开始：焊锡丝、电烙铁、烙铁架、高温海绵、斜口钳、吸锡器、松香，以及电路板上的焊盘、通孔和走线。",
        "老师讲了电路板的基本知识：焊盘和通孔的作用、元件面与焊接面、极性元件的方向，以及虚焊、连锡、假焊这些常见问题。真正动手前，先练习焊接练习板上的电阻。",
        "练习从电阻开始：引脚穿过焊盘，先给烙铁头挂一点锡，再同时加热焊盘和引脚，送锡、撤锡、撤烙铁；焊点要小而亮，呈圆锥状，不能堆成一团。",
        "我焊了一块多功能低频信号发生器板。上电测试时，因为电源正负极接反，板上的电解电容爆裂了。电解电容有正负极，接反后电流很大，内部电解液受热膨胀，把外壳顶开；这也提醒我上电前一定要核对电源极性和电容方向。",
        "后来焊的 LED 训练板和绿色电路板也出了问题：有一块板子的焊盘在反复加热后损坏脱落，还有一个贴片元件没有焊好，通电后对应位置不亮或接触不良。焊盘损坏后可以刮开附近的走线，用飞线把引脚接到该连的焊盘或过孔上；贴片虚焊则要先加助焊剂，重新加热让焊锡流动，再用放大镜或万用表检查。",
        "预防这些问题，关键是控制温度和停留时间，不要反复加热同一个焊盘；贴片元件先固定一端，再焊另一端；上电前先检查有没有短路和极性错误。",
        "训练时焊的多功能信号发生器板、LED 训练板和绿色电路板都放在素材区。"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/solder-tools.png",
          "caption": "焊接工具与耗材：焊锡丝、烙铁架、斜口钳、吸锡器、松香",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/solder-signal-board.jpg",
          "caption": "多功能低频信号发生器电路板：电源反接后电解电容爆裂",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/solder-led-1.jpg",
          "caption": "LED 训练板（点亮）",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/solder-led-2.jpg",
          "caption": "LED 训练板（另一角度）：焊盘损坏与贴片虚焊的排查",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/solder-power-board.jpg",
          "caption": "绿色电路板与电池盒连线",
          "fit": "contain",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "s06",
      "no": 6,
      "title": "嵌入式计算",
      "en": "EMBEDDED",
      "icon": "cpu",
      "lead": "微控制器、传感器与程序烧录。",
      "desc": "从点亮第一颗 LED，到读传感器、驱动执行器。记录接线图、代码片段和那些「明明接对了却不工作」的时刻。",
      "slots": [
        "开发板与元件",
        "电路连接",
        "程序与烧录",
        "调试记录"
      ],
      "notes": [
        "嵌入式计算从 Arduino UNO 开始。通过 USB 线和电脑连接，在 Arduino IDE 里写程序、编译、上传，理解 setup() 和 loop() 的区别。",
        "课上还接触了 LCD1602 液晶屏（QAPASS），通过 I2C 转接板和 UNO 连接。I2C 只需要 SDA、SCL 两根信号线，再加上 VCC 和 GND，比直接接 16 根引脚省很多线。",
        "后面用 Arduino 控制舵机机械臂：机械臂的木质结构件由激光切割完成，关节处用舵机驱动，输入用摇杆模块。摇杆的 X、Y 轴是模拟量，接到 Arduino 的模拟输入引脚，程序读取摇杆数值后映射成对应舵机的角度。",
        "机械臂是嵌入式部分的成品，放在素材区；旁边的摇杆控制板也是这套系统的一部分。",
        "接线时注意电源和共地：多舵机同时工作时电流会明显增大，用外部电源给舵机供电，再把外部电源的地和 Arduino 的地连在一起；LCD 不亮时先检查电源、对比度电位器和 I2C 地址。"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/embedded-arduino.jpg",
          "caption": "Arduino UNO 开发板与 USB 连线",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/embedded-lcd.jpg",
          "caption": "Arduino UNO 连接 LCD1602（QAPASS）与 I2C 转接板",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/embedded-robot-arm.jpg",
          "caption": "嵌入式成品：舵机机械臂与摇杆控制板",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "video",
          "src": "assets/videos/embedded.mp4",
          "caption": "机械臂与嵌入式控制记录",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "s07",
      "no": 7,
      "title": "中期创客项目",
      "en": "MIDTERM",
      "icon": "flag",
      "lead": "ESP32 陆空两栖中期项目：ESP32 控制四个舵机，STM32 控制四路电调、能源模块和姿态传感器。",
      "desc": "第一个完整的项目：怎么找到真问题、怎么砍需求、怎么在有限时间里做出能演示的原型。这里放过程，也放不完美。",
      "milestone": true,
      "slots": [
        "选题与需求",
        "方案草图",
        "原型迭代",
        "中期答辩"
      ],
      "notes": [
        "课程要求：中期项目必须使用 ESP32。项目一句话：做一个陆空两栖机器人；ESP32 控制四个舵机，负责陆地和空中模式的切换，STM32 控制四个电调/无刷电机、能源模块和 MPU-9250 姿态传感器。下面保留的是前期调试代码和过程记录，作为参考。",
        "中期项目的第一阶段是双无刷电机同步驱动。目标是用一块 STM32F103 输出两路 50 Hz PWM，驱动两个 XXD 30A 无刷电调，让两个涵道无刷电机同步启停、同步调速。",
        "硬件包括 STM32F103C8T6 最小系统板、两个 XXD 30A 电调、两个涵道无刷电机、动力锂电池、ST-Link 下载器和杜邦线。",
        "接线：PA0（TIM2_CH1）接 ESC1 的信号线，PA1（TIM2_CH2）接 ESC2 的信号线；两个电调和 STM32 共地。动力电源给电调，控制板单独供电，注意正负极不要接反。",
        "时基：HSI 8 MHz，PSC = 7 得到 1 MHz（1 tick = 1 μs），ARR = 19999 得到 20 ms（50 Hz）；CCR 直接写脉宽微秒数，范围 1000–2000。",
        "启动顺序：先把 CCR 设到 1000 μs，再启动 PWM；保持 3 s 让电调自检解锁；然后用 5 μs / 20 ms 的斜坡升到 1400 μs。上电时油门在高位会进入校准模式，只响不转。",
        "代码先写单电机，再扩展到双电机。两个通道共用 TIM2 的同一个计数器，所以频率和相位天然对齐；第二路用 ESC2_TRIM_US 微调起转点。两段代码都放在下面的“代码”区域，可以展开查看和下载。",
        "第一阶段先完成硬件接线和单/双电机旋转，后面再继续做同步调速、电源和结构的部分。",
        "第二阶段把动力部分扩展到四个涵道无刷电机和四个舵机，并加入 MPU-9250/MPU-6500 姿态传感器和蓝牙模块（USART3）。",
        "代码里 MPU-9250 用软件 I2C（PB6/PB7）读取姿态，蓝牙用 9600 baud 接收单字符速度命令；四路电调都接在 TIM2 的 CH1–CH4 上，共用同一个 50 Hz 时基。",
        "结构上四个涵道电机和四个舵机固定在白色框架上，舵机带动连杆/摆臂动作；最终版舵机调试的视频和模型照片都放在素材区。",
        "第二阶段最大的变化是通道数、供电和结构复杂度都提高了。四路电调同时启动电流很大，调试时先不装桨叶，用限流电源确认接线和转向，再逐步加油门。",
        "结构部分用 SolidWorks 建模：机身中体 1、机身中体 2、可折叠臂、电机座 1、电机座 2 五个零件，并完成装配。",
        "SOLIDWORKS 装配图里可以看到四个涵道电机、四个防护圈、机身中板和折叠臂/电机座的关系；五个零件模型都放在素材区，可旋转查看。",
        "第三阶段做飞控调试：第二版代码加入姿态 PID、X 型混控和蓝牙飞行模式，并在蓝牙命令里增加单电机测试（a/b/c/e）和飞行控制（f/g、l/r、w/y、n/o、h）。",
        "调试中发现 M2 电机明显落后其他电机，初始油门比其他电机更高；之前一度误判为电调损坏，重新校准后四个电机同步运转。",
        "试飞失败：机身不平衡、重心不稳，离地后向一侧偏。制作过程、整机全貌、电机校准和试飞失败的视频都放在素材区。"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/midterm1-bom.png",
          "caption": "中期项目物料清单（BOM）：STM32F103C8T6 + ESP32S2 mini 双主控，2204 无刷电机 ×4、新西达 30A 电调 ×4、GY-6500、HC-05、SG90 舵机 ×4 等",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/midterm-stage1-a.jpg",
          "caption": "中期项目第一阶段：电机控制板、ST-Link、电池与电调接线",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/midterm-stage1-b.jpg",
          "caption": "中期项目第一阶段：两个涵道电机、电调与电池",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/midterm2-model.jpg",
          "caption": "中期项目第二阶段：四个涵道电机 + 四个舵机的最终模型",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/midterm2-assembly.png",
          "caption": "SOLIDWORKS 装配图：四个涵道电机、防护圈与机身支架的装配关系",
          "fit": "contain"
        },
        {
          "type": "model",
          "key": "midterm2-central-body1",
          "src": "assets/models/midterm2-central-body1.stl",
          "caption": "机身中体 1（160 × 4 × 49 mm）"
        },
        {
          "type": "model",
          "key": "midterm2-central-body2",
          "src": "assets/models/midterm2-central-body2.stl",
          "caption": "机身中体 2（160 × 12 × 70 mm）"
        },
        {
          "type": "model",
          "key": "midterm2-foldable-arm",
          "src": "assets/models/midterm2-foldable-arm.stl",
          "caption": "可折叠臂（170 × 34 × 64.5 mm）"
        },
        {
          "type": "model",
          "key": "midterm2-motor-mount1",
          "src": "assets/models/midterm2-motor-mount1.stl",
          "caption": "电机座 1（48.5 × 4 × 48.5 mm）"
        },
        {
          "type": "model",
          "key": "midterm2-motor-mount2",
          "src": "assets/models/midterm2-motor-mount2.stl",
          "caption": "电机座 2（40 × 14 × 40 mm）"
        },
        {
          "type": "video",
          "src": "assets/videos/midterm2-servo.mp4",
          "caption": "最终版舵机调试",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/midterm3-process-1.jpg",
          "caption": "制作过程：工作台上的涵道电机、电调、电池和测试设备",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/midterm3-process-2.jpg",
          "caption": "制作过程：面包板、杜邦线和机架接线",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/midterm3-process-3.jpg",
          "caption": "制作过程：四个涵道电机、舵机和控制板的装配",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/midterm3-full.jpg",
          "caption": "整机全貌：四个涵道电机 + 四个舵机 + 控制板",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "video",
          "src": "assets/videos/midterm3-build.mp4",
          "caption": "制作过程记录"
        },
        {
          "type": "video",
          "src": "assets/videos/midterm3-calibrate.mp4",
          "caption": "电机校准：重新校准四个电机的油门行程"
        },
        {
          "type": "video",
          "src": "assets/videos/midterm3-flight-test.mp4",
          "caption": "试飞失败：机身不平衡、重心不稳"
        }
      ]
    },
    {
      "id": "s08",
      "no": 8,
      "title": "PCB 设计",
      "en": "PCB",
      "icon": "circuit",
      "lead": "原理图、布局布线与打样。",
      "desc": "把原理图变成一块可以打样的板：布局、走线、过孔和丝印，每一步都有取舍。这里记录设计规则和调试结果。",
      "slots": [
        "原理图",
        "PCB 布局",
        "打样与焊接",
        "调试记录"
      ],
      "notes": [
        "PCB 设计课从原理图开始。电路很简单：两个 LED（LED3、LED4）各自串联一个 100 Ω 限流电阻（R1、R2），由电池盒 B1 或 USB 接口 U 供电。",
        "在原理图里把电源、地、LED 和电阻的连接关系画清楚，检查每个网络是否连通；LED 有正负极，电阻没有方向，电池盒和 USB 接口的引脚也要看清。",
        "PCB 布局时，先定板框和安装孔，再摆放电池盒、USB 接口、LED 和电阻。电池盒占面积最大，要先放；LED 和电阻靠近对应的走线，尽量让连线短、少交叉。",
        "布线用了两层：红色和蓝色代表不同层的走线，过孔连接上下层。走线要避开焊盘和板边，电源和地尽可能短而粗，最后用 3D 预览检查器件是否干涉、接口方向和丝印是否被挡住。",
        "我给板面加了一幅人物线稿。线稿用细线放在板子上，和走线、丝印叠在一起；3D 预览里能看到线稿、电池座、USB 接口和 LED 的相对位置。",
        "最后检查：DRC 有没有报错、焊盘和过孔是否完整、板框是否闭合、器件封装和实际元件是否对得上。"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/pcb-schematic.jpg",
          "caption": "PCB 原理图：两个 LED 串联 100 Ω 电阻，由电池盒 B1 / USB 接口 U 供电",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/pcb-layout.jpg",
          "caption": "PCB 布局与布线：板框、红蓝两层走线、电池座、USB 接口和人物线稿",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/pcb-3d.jpg",
          "caption": "PCB 3D 预览：电池座、USB 接口、LED 与电阻的装配位置",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/pcb-art.jpg",
          "caption": "PCB 板面人物线稿（蓝底白线）",
          "fit": "contain"
        }
      ]
    },
    {
      "id": "s09",
      "no": 9,
      "title": "激光切割",
      "en": "LASER",
      "icon": "scissors",
      "lead": "矢量图、切割参数与装配公差。",
      "desc": "激光切割不只是「切下来」：排版、补偿、连接方式都会影响最后能不能装。记录图纸、参数和装配效果。",
      "slots": [
        "矢量图",
        "切割参数",
        "装配与公差",
        "成品"
      ],
      "notes": [
        "激光切割课上，我们用激光切割机切木质零件。先在矢量软件里排版，设置切割和雕刻的功率、速度、次数，再把板材固定好、对好焦距。",
        "机械臂的木质结构件就是激光切割出来的：连杆、齿轮、底板和连接片排在同一张板上，切完后再和舵机、螺丝一起装配。切割时要注意木板的纹理和厚度，卡槽的公差太紧装不进去、太松又会晃。",
        "我还用激光雕刻做了两块小作品：一块木质姓名牌，上面有西南交通大学校徽、姓名“呙宣羽”和学号“2025114650”；另一块是木质书签，刻着“自强不息 竢实扬华”和人物图案。",
        "激光切割和雕刻的差别在于功率和速度：切穿要能量足，雕刻只需要在表面留下痕迹。排版时尽量把零件排紧，但也要留出足够间距，避免切完后零件互相粘连或者掉进废料里。",
        "切割时要注意安全：不要直视激光，机器运行时不要打开盖子，板材要固定牢，切完等机器停止再取件。"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/laser-parts.jpg",
          "caption": "激光切割机上的机械臂木质零件：齿轮、连杆与底板",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/laser-nameplate.jpg",
          "caption": "激光雕刻的木质姓名牌：校徽、姓名与学号",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/laser-bookmark.jpg",
          "caption": "激光雕刻的木质书签：自强不息 竢实扬华",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/laser-sheet.jpg",
          "caption": "刚从激光切割机取下的木板：机械臂零件",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "video",
          "src": "assets/videos/laser.mp4",
          "caption": "激光切割过程记录",
          "orientation": "portrait"
        }
      ]
    },
    {
      "id": "s10",
      "no": 10,
      "title": "设计思维",
      "en": "DESIGN THINKING",
      "icon": "bulb",
      "lead": "发现问题、迭代方案与表达。",
      "desc": "先观察，再定义，再发散，最后收敛。记录一次完整的设计思考过程：访谈、草图、验证，以及被推翻的方案。",
      "slots": [
        "问题发现",
        "创意发散",
        "原型验证",
        "表达与复盘"
      ],
      "media": []
    },
    {
      "id": "s11",
      "no": 11,
      "title": "期末创新项目",
      "en": "FINAL",
      "icon": "rocket",
      "lead": "综合运用，完成一件自己的作品。",
      "desc": "把一学期学到的东西用到一件真正想做的作品上：选题、方案、制作、调试、展示。这是整份日志的最后一章，也是新的开始。",
      "milestone": true,
      "slots": [
        "项目选题",
        "系统方案",
        "制作过程",
        "最终展示"
      ],
      "media": [
        {
          "type": "image",
          "src": "assets/images/final-project-print.jpg",
          "caption": "期末项目：在 Bambu A1 上打印五自由度机械臂的白色 PLA 零件",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/final-arm-plate.png",
          "caption": "五自由度机械臂 3D 打印盘面：3 个白色连杆/臂件",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/final-gripper-plate.png",
          "caption": "抓夹 3D 打印盘面：齿轮臂和底座",
          "fit": "contain"
        },
        {
          "type": "file",
          "src": "assets/files/final-arm-5dof.3mf",
          "caption": "五自由度机械臂 3D 打印项目（.3mf）"
        },
        {
          "type": "file",
          "src": "assets/files/final-gripper.3mf",
          "caption": "抓夹 3D 打印项目（.3mf）"
        },
        {
          "type": "image",
          "src": "assets/images/final-project-gripper.png",
          "caption": "夹爪 3D 模型（左）与打印装配后的实物（右）",
          "fit": "contain"
        },
        {
          "type": "image",
          "src": "assets/images/final-project-hardware.jpg",
          "caption": "调试现场：ESP32、驱动板、步进电机、面包板和 3D 打印结构件",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/final-project-base.jpg",
          "caption": "第二天：重新打印底座；原来的底座尺寸与步进电机不匹配",
          "fit": "contain",
          "orientation": "portrait"
        },
        {
          "type": "image",
          "src": "assets/images/final-project-print-scene.jpg",
          "caption": "3D 打印现场：齿轮/结构件返工",
          "fit": "contain"
        },
        {
          "type": "video",
          "src": "assets/videos/final-project-assembly-1.mp4",
          "caption": "机械臂组装过程中遇到的问题（现场记录 1）"
        },
        {
          "type": "video",
          "src": "assets/videos/final-project-assembly-2.mp4",
          "caption": "机械臂组装过程中遇到的问题（现场记录 2）"
        },
        {
          "type": "image",
          "src": "assets/images/final-project-final.jpg",
          "caption": "芯智臂最终成品（2026-12-20 14:18）",
          "fit": "contain"
        },
        {
          "type": "file",
          "src": "assets/files/final-firmware/RobotArm_S2Mini_A4988.ino.merged.bin",
          "caption": "最终固件（merged.bin，可整片烧录）"
        }
      ],
      "notes": [
        "期末项目做一个五自由度机械臂和抓夹。第一步是把机械臂和抓夹的零件用 3D 打印机打印出来。",
        "打印文件是 Bambu Studio 的 .3mf：5自由度机械臂(2).gcode (1).3mf 和 抓夹.gcode (1).3mf。两个项目都用 0.20 mm Standard @BBL A1 预设、Bambu PLA Basic、0.4 mm 喷嘴、0.2 mm 层高、15% 网格填充、2 层墙，热床是 Textured PEI Plate。",
        "机械臂这一盘打 3 个白色零件（连杆/臂件），开启了 normal(auto) 支撑和 auto brim；抓夹这一盘是齿轮臂和底座，支撑关闭。",
        "最开始文件一直有问题：打印参数已经预先设定好，只要一改动参数，模型就会从盘面上消失；我一度怀疑打印机、软件或切片设置，反复排查。",
        "后来确认是项目参数/模型状态的问题：不要随意改动已经预设好的参数，先确认模型和盘面状态，再切片和发送打印。最后终于成功开始打印。",
        "这次也提醒我：3D 打印出错不一定是机器坏了，先检查模型是否在盘内、参数是否被改乱、切片结果是否正常，再怀疑硬件。",
        "打印过程中的照片在素材区，两个 .3mf 项目文件也可以下载。",
        "12 月 19 日是期末项目的第一天，09:50—21:30，主要做夹爪、齿轮和连杆的 3D 打印、夹爪装配，以及步进电机和 3 路舵机的联调。",
        "3D 打印阶段，模型切片后一直无法正常打印；我们先后在两间教室的两台打印机上交叉测试，试过 3MF 转 STL、核对打印机型和耗材，最后发现是源文件缺少修改权限。恢复文件修改权限后，第一件结构件打印成功。",
        "打印完成后清理并检查了夹爪、齿轮和连杆，完成夹爪装配；上电确认 3 路舵机都能正常动作。",
        "步进电机调试时发现：3 路舵机正常，步进电机完全不转。于是按“供电—驱动—接线—代码—本体”的顺序逐项排查。",
        "供电：5V 供电时电机端实测只有 0.xV，而步进电机型号是 NEMA17HS4023S（42BYGH23-A-21DH），要求 12V DC、1.0A、3.6Ω/相、静力矩 0.13N·m；改用 12V 后电机仍不转。",
        "驱动：更换驱动板后仍不转；接线：请老师协助查线并更换两根线，电机短时动作后停止，驱动芯片发烫、电机不烫；代码：请老师协助修改后仍未恢复；本体：更换同型号步进电机后立即正常转动，最终确认原步进电机本体异常。",
        "这次排查让我体会到：多设备复现能缩小范围，但不能替代源文件检查；电控排查要先量供电、核对规格，再换器件；驱动芯片发烫是必须停下来检查的信号；代码是当前薄弱环节，老师修改过的控制代码还需要整理成自己能说明、能复现的版本。",
        "夹爪 3D 模型和打印装配后的实物、调试现场的照片都放在素材区。",
        "控制代码是 ESP32-S2 Mini + A4988 兼容驱动：config.h 定义了 4 路舵机（大臂 GPIO4、中臂 GPIO5、小臂 GPIO6、爪子 GPIO17）、DHT22（GPIO7）、两路 OLED（8/9、10/11）、A4988 的 STEP/DIR/ENABLE（12/13/14）。",
        "firmware.cpp 负责 WiFi 热点 RobotArm-S2Mini、网页服务器、4 路舵机 PWM、A4988 步进脉冲、DHT22 温湿度和双 OLED 状态显示；RobotArm_S2Mini_A4988.ino 只是 Arduino IDE 的入口文件。",
        "12 月 20 日是期末项目的最后一天，主要做结构返工、装配和电控收尾，并留下最终成品。",
        "3D 打印阶段，齿轮先后约两版出现变形；原来的底座尺寸和步进电机不匹配，所以重新打印了一个新的底座；装配过程中又发现中臂和夹爪有问题，继续返工调整。",
        "电控测试时，原本能转的步进电机突然停转，电压测得为 0V，现场一度怀疑电机损坏；检查线路后确认是 12V 供电线被扯断，并不是电机烧坏。",
        "装配时还有一颗十字螺丝被拧成圆形，失去着力点，拆卸用了约半小时。",
        "完成步进电机和舵机调试后，整机形成最终成品；14:18 拍摄了最终成品照片，画面中可见白色底座、中臂、夹爪、3 路蓝色舵机和手机端界面。",
        "这次也让我反思：0V 不是电机损坏的直接证据，先查供电、线缆和接头；重复出现的打印缺陷要从尺寸、参数、切片和材料上找原因；小螺丝也会拖慢总装；线缆管理是整机可靠性的一部分；结构问题要边装边查，尽量在小总成阶段先试装。",
        "重新打印的底座、3D 打印现场、组装过程中的两段现场视频和最终成品照片都放在素材区。",
        "最终固件版本 1.2.0-a4988-4servo：ESP32-S2 Mini 开热点 RobotArm-S2Mini，密码 ArmS2-2026，网页 192.168.4.1；网页上有大臂、中臂、小臂、爪子 4 个舵机滑块，以及底座 A4988 步进控制、温湿度显示和显示类型设置。",
        "新版接线：4 路舵机信号 GPIO4/5/6/17；舵机外部 5V 供电并共地；A4988 的 VDD 接 3.3V、VMOT 接 12V，STEP/DIR/ENABLE 接 GPIO12/13/14；DHT22 接 GPIO7；OLED1 SDA/SCL = 8/9，OLED2 = 10/11。",
        "调试记录里先确认了 3 路舵机正常；当前最终固件已经扩展到 4 路（大臂、中臂、小臂、爪子），网页上对应 4 个滑块。",
        "编译记录：程序空间 987314 bytes（75%），动态内存 77008 bytes（23%）；最终固件 merged.bin 可以整片烧录。"
      ]
    }
  ]
};
