/**
 * 从代码到实物 · HTMLLog 内容数据
 * ------------------------------------------------------------
 * 以后想改文字、加图片/视频，基本都只需要动这个文件。
 *
 * 课程日志：lessons
 *   每个对象就是一节课。可以改 summary / tags / notes /
 *   questions / materials / media，也会自动同步到目录和搜索。
 *
 * 板块目录：sections
 *   对应课程目录里的 0–11 个板块，slots 是这一板块的整理骨架。
 *
 * 图片：放到 assets/images/ 下，然后在 media 里写
 *   { type: "image", src: "assets/images/xxx.jpg", caption: "说明" }
 * 视频：放到 assets/videos/ 下，type 改成 "video"。
 * 文件：放到 assets/files/ 下，type 改成 "file"。
 */
window.COURSE_DATA = {
  course: {
    title: "从代码到实物",
    en: "FROM CODE TO MATTER",
    subtitle: "DIY 半导体设备 · 个人课程日志",
    term: "2026 秋",
    cohort: "2025级大功率半导体三班",
    studentName: "宋凯迪",
    studentId: "2025114164",
    schedule: "每周三下午 · 国庆停课一周",
    repo: "https://gitee.com/song_kai_di/my_project",
    intro:
      "十一节课，一条从想法到作品的路径：从创客文化、3D 设计与打印，到焊接、嵌入式、PCB 与激光切割。把过程、资料和踩过的坑，留成一份可以随时回看的档案。"
  },

  lessons: [
    {
      id: "lesson-01",
      no: 1,
      title: "创客与 Git 项目管理",
      en: "MAKER & GIT",
      summary:
        "第一节课从创客文化和课程路径讲起，并开始接触 Git / Gitee：一边理解从想法到实物的过程，一边把课程资料和自己的日志放进可管理的仓库里。",
      date: "2026.09.30",
      status: "done",
      milestone: false,
      tags: ["创客", "Git / Gitee", "课程导览"],
      notes: [
        "9 月 30 日，课程正式开始。第一讲把“什么是创客”和“Git 项目管理”放在一起，内容分为创客与课程导览、Git 项目管理两部分。",
        "创客部分围绕“从想法到实物”展开。一个作品通常从发现问题和明确需求开始，经过方案设计、原型制作和反复迭代，最后形成可以展示的成果。后续的 3D 设计、3D 打印、电子焊接、嵌入式计算和 PCB 设计，都是这条路径上的具体工具。",
        "Git 部分解决的是“怎样把过程留下来”。代码、网页和文档每修改一次都可以提交一次，之后可以回看、比较，必要时回到之前的版本。课程作业使用 Gitee，GitHub 可以作为拓展；仓库不必在第一次课就建好，可以随着课程推进逐步完善。",
        "课程资料、软件清单和课件等资源集中放在老师提供的飞书 wiki 中。第一次接触 Gitee 时，账号、昵称和访问令牌容易混淆；部分操作还会触发 2FA。把令牌保存好，后面提交仓库和更新日志都会用到。"
      ],
      questions: [
        "真正开始建仓库之前，软件安装和账号配置往往比建仓库本身更花时间。Git 的安装路径、用户名和邮箱、Gitee 的访问令牌，任何一项没对上都会报错。比较稳妥的顺序是先把 Git 装好，用命令行确认版本，再配置用户名和邮箱，最后回到 Gitee 建仓库；遇到权限或登录提示，先查官方文档或问助教，不要反复试错。",
        "第一次使用 Gitee，最容易卡住的是仓库和登录。仓库不需要在第一次课就建好，可以等思路清楚后再创建；登录网页时使用账号密码，通过 Git 提交时，密码处通常填写 Gitee 生成的访问令牌，而不是登录密码。",
        "如果账号启用了 2FA，创建仓库或进行敏感操作时还需要在认证器中完成验证。用户名是注册时填写的账号，不是显示用的昵称。把这些信息区分清楚，后面的提交会顺利很多。"
      ],
      materials: [
        "课程资料与软件清单（飞书 wiki）：https://my.feishu.cn/wiki/Eq4awbjQCiMt5JkWxgxclVHtnre?from=from_copylink",
        "Git 基础与软件安装教程（B 站）：https://www.bilibili.com/video/BV1hupCz1EJy?spm_id_from=333.788.videopod.sections&vd_source=f905cf60b837a435d09a3d6266fa068a",
        "课程项目仓库（Gitee）：https://gitee.com/song_kai_di/my_project"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/gitee-profile.jpg",
          caption: "Gitee 个人主页与 my_project 仓库",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/htmllog-preview.jpg",
          caption: "HTMLLog 首页效果",
          fit: "contain"
        }
      ]
    },
    {
      id: "lesson-02",
      no: 2,
      title: "3D 设计（建模）",
      en: "3D DESIGN",
      summary:
        "从二维草图到一个可打印的三维模型：用 Fusion 360 练习拉伸、旋转、扫掠、放样和布尔运算，并完成一枚刻字的个性戒指。",
      date: "2026.10.14",
      status: "done",
      milestone: false,
      tags: ["Fusion 360", "建模", "个性戒指"],
      notes: [
        "10 月 14 日的课从 3D 建模开始。课程使用 Fusion 360，它同时支持实体和曲面建模，适合从二维草图一步步做出可制造的结构。",
        "拉伸、旋转、扫掠、放样和合并，是把草图变成实体的几种基本操作。练习是一枚个性戒指：先画 2 mm × 6 mm 的截面，在距离截面 10 mm 处画旋转轴，绕轴旋转 360° 得到指环。",
        "文字要贴合圆弧：先测量指环周长，在平行于轴线的平面上投影边线，按周长画矩形，加入文字并分解，再用凸雕把文字做出来；倒角后检查实体，导出 STL。讲义里还提到可以导出 DXF，供后续激光切割使用。",
        "课后把练习戒指导出成 STL，放在这条课程记录和 3D 设计板块的素材位，可以旋转查看。"
      ],
      questions: [
        "Fusion 360 的安装、教育许可和首次启动会比普通软件多几步，界面里的命令也比较多。先把视图操作、草图工具和常用命令的位置走一遍，再跟着讲义做戒指，能少走很多弯路。",
        "戒指建模的关键是让文字贴合圆弧：旋转轴和截面的距离决定指环半径，尺寸改动后要重新测量周长；文字要在与轴线平行的平面上投影，再分解、做凸雕。草图平面或尺寸选错，文字就会偏离；导出前还要确认模型是封闭实体，避免打印时出现破面。"
      ],
      materials: [
        "3D 建模讲义：个性戒指（凸雕刻字）（PDF）：assets/files/personal-ring.pdf"
      ],
      media: [
        {
          type: "model",
          key: "ring",
          src: "assets/models/ring.stl",
          caption: "个性戒指 · 3D 设计练习（42 × 40.8 × 12 mm）"
        }
      ]
    },
    {
      id: "lesson-03",
      no: 3,
      title: "3D 打印",
      en: "3D PRINTING",
      summary:
        "把模型真正打印出来：两人一组使用拓竹打印机，在 9318 上机；同时启动“真实需求”项目，从沟通、建模到交付完成闭环。",
      date: "2026.10.21",
      status: "doing",
      milestone: false,
      tags: ["拓竹", "3D 打印", "真实需求"],
      notes: [
        "10 月 21 日的 3D 打印课在 9318 上机，使用拓竹打印机。两人一组共用一台机器，这个分组也会作为后续中期项目的固定小组。",
        "打印的模型来自 Fusion 导出的 STL。打印前要检查模型、确定摆放方向并完成切片；打印后处理支撑和毛刺，再检查尺寸和装配。",
        "这次打印和“真实需求”项目连在一起：学院老师已经提交了 30 多条需求，100 多位同学可以认领；也可以自己找任课老师、宿管、食堂、保安或图书馆、实验室的工作人员作为真实客户。必须是真人，不能编造“帮我做个手机壳”这种需求。",
        "同一个需求允许多人做不同方案，不评“谁最好”；最后要完成“选需求—沟通测量—建模打印—交付—拍照—写复盘”的闭环，并在第 12 周前收齐反馈。真实客户优先，沟通有困难可以找助教。",
        "我在需求认领表里选的是水杯架，底座和悬挂架两个零件由我自己建模；STL 同时放在这条课程记录和 3D 打印板块的素材位，可以直接旋转查看。",
        "打印过程、遇到的问题和最后组装好的成品都放在素材区，可以直接看照片和视频。"
      ],
      questions: [
        "第一次上机，模型本身没问题也可能打印失败：平台不粘、第一层太厚或太薄、支撑没加、翘边、拉丝，甚至打到一半脱落。比较稳妥的做法是先用小测试件确认第一层和平台状态，再打印正式模型；切片前检查模型是否封闭、摆放是否稳，打印后把失败样件留下来对比参数。遇到问题先找助教或有经验的同学，不要一个人反复试。",
        "真实需求项目最重要的是沟通和闭环：先确认客户真正要解决的问题，测量尺寸，再决定建模方案；交付前提前说明这是练手作品、可能不完美，反而更容易拿到真实反馈。",
        "如果选到已经被别人认领的需求，不需要换：同一需求允许多种解法，重点是做出自己的方案并完成交付。"
      ],
      materials: [
        "学院 3D 打印需求认领表（WPS 云文档）：https://www.kdocs.cn/l/ciMu3BUaxZCS"
      ],
      media: [
        {
          type: "model",
          key: "cup-base",
          src: "assets/models/cup-base.stl",
          caption: "水杯架 · 底座（250 × 20 × 100 mm）"
        },
        {
          type: "model",
          key: "cup-hanger",
          src: "assets/models/cup-hanger.stl",
          caption: "水杯架 · 悬挂架（243.6 × 184 × 93.6 mm）"
        },
        {
          type: "image",
          src: "assets/images/print-process.jpg",
          caption: "打印过程中的底座与支撑",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/print-issue.mp4",
          caption: "打印中遇到的问题",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/print-base.jpg",
          caption: "打印出来的底座",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/print-final.jpg",
          caption: "最后打印并组装好的成品",
          fit: "contain",
          orientation: "portrait"
        }
      ]
    },
    {
      id: "lesson-04",
      no: 4,
      title: "C 语言工作坊",
      en: "C WORKSHOP",
      summary:
        "这节课的主角不是语法，而是开发环境：在 Windows 上装 WSL、Debian、编译器和编辑器，把第一个 C 程序跑起来。",
      date: "2026.10.28",
      status: "done",
      milestone: false,
      tags: ["C 语言", "WSL", "开发环境"],
      notes: [
        "10 月 28 日的课是 C 语言工作坊。课堂没有从语法第一页讲起，主要时间都花在装开发环境：WSL、Debian、编译器和编辑器。",
        "环境准备比写代码琐碎得多。先启用 WSL，再从 Microsoft Store 或离线安装包装 Debian，设置用户名和密码，确认终端能打开；编辑器可以用 Visual Studio、VS Code（装 C/C++ 扩展）或 Dev-C++，没有规定必须用哪一种。",
        "我以前学过 C 语言，变量、循环、函数这些语法不算陌生。这节课对我更有价值的是把工具链走通：代码在哪里写、用什么编译、报错去哪里看，和以前在现成环境里写程序不一样。",
        "安装时最容易卡在网络和商店：Microsoft Store 下载失败、WSL 没启用、Debian 装好却启动不了、编辑器找不到编译器。可以换离线安装包，或者去 9318 用教育网测试；工作坊指南里也给了手动安装步骤。",
        "群里还发了 K&R 的《C 程序设计语言》PDF，后面写练习时可以当语法参考。"
      ],
      questions: [
        "软件安装是这节课最大的困难。开始以为跟着教程点几步就行，实际会遇到 WSL 未启用、商店下载失败、Debian 启动不了、编辑器找不到编译器等问题。比较有效的排查顺序是：先确认 WSL 能用，再确认 Debian 能启动，最后处理编辑器和编译命令；哪一步报错就停在哪一步，不要同时改几个地方。",
        "教程的方法不是唯一的。老师没有要求必须按教程走，用 Microsoft Store、离线包、Visual Studio、VS Code 或 Dev-C++ 都可以，只要最后能写、能编译、能运行。先选一条能走通的路，把第一个程序跑起来，再换更顺手的工具。",
        "以前学 C 语言时，环境是现成的，注意力都在语法上；这次从零装环境，反而暴露了工具链的细节。把环境问题解决一次，后面写代码会省很多时间。"
      ],
      materials: [
        "C 语言工作坊指南（Gitee）：https://gitee.com/fablabswjtu/fablab-activities/blob/master/maker/2026-10-c-language-workshop/docs/2026-10-c-language-workshop-steps.md"
      ],
      hideMedia: true,
      media: []
    },
    {
      id: "lesson-05",
      no: 5,
      title: "电子焊接",
      en: "SOLDERING",
      summary:
        "认识焊接工具和电路板，练习在练习板上焊电阻，最后独立焊一块多功能信号发生器板。",
      date: "2026.11.04",
      status: "done",
      milestone: false,
      tags: ["焊接工具", "电阻焊接", "信号发生器"],
      notes: [
        "11 月 4 日的课是电子焊接。课上先认识工具和耗材：焊锡丝、电烙铁、烙铁架、高温海绵、斜口钳、吸锡器、松香，以及电路板上的焊盘、通孔和走线。",
        "老师讲了电路板的基本知识：焊盘和通孔的作用、元件面与焊接面、极性元件的方向，以及虚焊、连锡、假焊这些常见问题。真正动手前，先练习焊接练习板上的电阻。",
        "练习从电阻开始：引脚穿过焊盘，先给烙铁头挂一点锡，再同时加热焊盘和引脚，送锡、撤锡、撤烙铁；焊点要小而亮，呈圆锥状，不能堆成一团。",
        "我大一学过焊接技术，所以这部分对我相对简单；但课上还是把工具认全了，也重新注意了烙铁温度、松香助焊、焊接时间和元件极性的细节。",
        "课后我焊了一块多功能信号发生器板，从电阻、电容、二极管到集成电路和按键，最后通电点亮蓝色 LED；这块板也放在素材区。",
        "后来集中训练又焊了一块 LED 电路板，也放在素材区。"
      ],
      questions: [
        "电烙铁温度不够或停留时间太短，焊锡化不开，容易形成虚焊；温度太高、停留太久又会伤焊盘和元件。练习时先让烙铁头吃锡，再同时加热焊盘和引脚，看到焊锡铺开就撤，焊点发亮、饱满即可。",
        "元件引脚或焊盘表面有氧化层、松香不足时，焊锡会缩成球，不粘焊盘。可以补一点松香助焊，重新加热让焊锡铺开；不要反复补锡，否则容易连锡。",
        "我大一学过焊接，手上动作不算陌生；这次主要把工具名称、用途和安全注意补齐，也重新练了焊点的形状。焊接时注意通风，烙铁放在架上，不要碰到电源线。"
      ],
      materials: [],
      media: [
        {
          type: "image",
          src: "assets/images/solder-tools.jpg",
          caption: "焊接工具与耗材：焊锡丝、烙铁架、斜口钳、吸锡器、松香",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/solder-board.jpg",
          caption: "课后焊好的多功能信号发生器电路板（通电点亮）",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/solder-training-board.jpg",
          caption: "焊接集中训练时完成的 LED 电路板",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/solder-training-lit.jpg",
          caption: "焊接集中训练完成的 LED 电路板（点亮）",
          fit: "contain"
        }
      ]
    },
    {
      id: "lesson-06",
      no: 6,
      title: "嵌入式计算（上）",
      en: "EMBEDDED I",
      summary:
        "用 ESP32 回到教室：先装开发环境、烧第一个程序，再从数字输出闪灯走到按键、呼吸灯和光敏电阻。",
      date: "2026.11.11",
      status: "done",
      milestone: false,
      tags: ["ESP32", "Arduino IDE", "GPIO"],
      notes: [
        "11 月 11 日的嵌入式计算课回到教室。课程用 ESP32 开发板；课前要把排针焊好，并在电脑上装好 ESP32 的开发环境。",
        "开发环境给了几个选项：Arduino IDE 加 ESP32 支持包、交大自研的 wildcode，或者有一定基础后尝试官方 IDF。无论选哪条，目标都是让电脑识别开发板，并能把程序下载进去。",
        "练习从 Hello world 和数字输出闪灯开始，接着是数字输入按键、模拟输出呼吸灯、模拟输入光敏电阻。它们分别对应 GPIO 输出/输入、PWM 和 ADC，是后面所有传感和执行的基础。",
        "ESP32 的引脚有编号和复用功能，接线前要对照引脚图；下载失败时先检查串口、驱动和板卡选择，再检查接线和程序。",
        "课程把 E0–E9 的练习整理成了二维码索引，后面 WiFi、舵机和串口排查也在这个系列里。"
      ],
      questions: [
        "第一个坎通常是串口：ESP32 插上电脑却找不到端口，或者下载到一半失败。先装驱动、在设备管理器确认端口，再检查 Arduino IDE 的板卡和端口选择；必要时按住 Boot 键再点下载。",
        "ESP32 的引脚不是随便挑的：有的引脚只能输入，有的在启动时有特殊电平，接 LED、按键或传感器之前要看引脚图，避免程序跑不起来。",
        "数字输入/输出、PWM 和 ADC 用的引脚和代码都不同：光敏电阻要接支持 ADC 的引脚，呼吸灯用 PWM，按键要处理上拉/下拉，不能把三种练习当成同一种接法。"
      ],
      materials: [
        "ESP32 开发环境：Arduino IDE + 支持包（B 站参考）：https://b23.tv/ZdEvWRF",
        "交大自研 wildcode：https://g7bb04.github.io/wildcode/",
        "ESP32 官方 IDF 开发环境（有基础再试）：https://b23.tv/2I7Y1zJ"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/embedded-qr.png",
          caption: "嵌入式练习二维码索引：E0–E9（环境、GPIO、PWM、ADC、WiFi、舵机与串口排查）",
          fit: "contain"
        }
      ]
    },
    {
      id: "lesson-07",
      no: 7,
      title: "嵌入式计算（下）",
      en: "EMBEDDED II",
      summary:
        "从点灯走向电机和联网：用 DRV8825 驱动步进电机，继续 WiFi、舵机和串口排查。",
      date: "2026.11.18",
      status: "done",
      milestone: false,
      tags: ["ESP32", "步进电机", "DRV8825"],
      notes: [
        "11 月 18 日的嵌入式计算（下）继续用 ESP32。课上从电机控制入手，重点是步进电机的原理和 DRV8825 驱动模块；群里给了 DRV8825 的资料和步进电机原理视频。",
        "步进电机靠脉冲一步步转动，驱动器把控制器的脉冲/方向信号变成电机绕组的电流。DRV8825 模块要接好电源、地、使能、方向和脉冲，电流和细分设置会直接影响发热和转动是否平稳。",
        "练习资料里还有 WiFi、控制舵机和 WiFi 控制舵机；这些例子把网络、PWM 舵机和前面的 GPIO/定时器串起来。",
        "串口问题仍然常见：找不到端口时先看驱动、USB 线和板卡选择；电机/舵机供电不足时，ESP32 可能重启，电源和地要一起检查。",
        "群里还发了步进电机原理的参考视频，课后可以对照着回看。"
      ],
      questions: [
        "步进电机不转、抖动或丢步时，先确认驱动器的供电、共地、使能/方向/脉冲接线，再检查电流和细分设置；程序里脉冲频率太高会丢步，太低又显得卡。",
        "电机和舵机是感性负载，启动/堵转时电流大；如果和 ESP32 共用电源，电压会被拉低导致重启。电源要留余量，控制器和电机的地要共在一起。",
        "WiFi/舵机实验里，代码能跑通但动作不对，往往是引脚、供电或库版本的问题；先回到最简单的点灯/串口输出确认板子在运行，再一步步加外设。"
      ],
      materials: [
        "DRV8825 步进电机模块资料：https://dihuolab.github.io/weblog/workshops/drv8825-stepmotor.html",
        "步进电机原理（B 站）：https://www.bilibili.com/video/BV1cN4y197TG",
        "步进电机参考视频（B 站）：https://www.bilibili.com/video/BV1kC8gzZEVC/"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/embedded-qr.png",
          caption: "嵌入式练习二维码索引：E0–E9（环境、GPIO、PWM、ADC、WiFi、舵机与串口排查）",
          fit: "contain"
        }
      ]
    },
    {
      id: "lesson-08",
      no: 8,
      title: "PCB 设计",
      en: "PCB DESIGN",
      summary:
        "用嘉立创 EDA 标准版做一枚 45 × 45 mm 的电子徽章：从原理图、元件封装到 PCB 排版、头像线稿和 3D 预览。",
      date: "2026.11.25",
      status: "done",
      milestone: false,
      tags: ["嘉立创EDA", "电子徽章", "PCB 布局"],
      notes: [
        "11 月 25 日的 PCB 设计课在二教，用嘉立创 EDA 标准版在网页端完成。课前先注册标准版账号，准备一张 45 mm × 45 mm 的头像 DXF（个人照片或卡通头像都可以），上课带电脑、电源线、鼠标和插线板，课上做一枚电子徽章。",
        "原理图里放了电池 B1、开关 SW1、两颗 LED 和两个 100 Ω 电阻：开关串在供电回路里，LED 各串一个限流电阻。元件封装按 BOM 选，开关用 SW-TH_SS12D00G2，电池座用 BAT-TH_BS-2-1，LED 用 D0805，电阻用 R_AXIAL-0.4。",
        "PCB 阶段把板框定成 45 × 45 mm，摆放电池座、LED、电阻和开关，再用头像线稿做板面图案。布线时把电源和地连起来，检查焊盘间距、过孔和元件朝向，避免丝印/图案压到焊盘。",
        "最后打开 3D 预览检查：电池座、开关和 LED 的高度与位置是否能装下，板面的头像是否完整。3D 预览图、原理图和布局图都放在素材区。",
        "工程文件是嘉立创 EDA 的 .epro2，放在资料与产出；后面如果要打样，还要再做 DRC 和导出 Gerber/BOM。"
      ],
      questions: [
        "头像 DXF 是最容易出问题的一步：老师要求 45×45 mm，不是 45×45 像素；导入后要先检查比例，把图案裁到板框内，线宽太细的地方要加粗或删掉，避免和焊盘、过孔重叠。",
        "元件封装和方向也要核对：电池座、开关、LED 的焊盘尺寸和朝向不同，摆错会导致装不进去或极性反；3D 预览能提前看出高度和遮挡，比只看 2D 布局直观。",
        "布线时如果只追求连通，容易留下很细的线、锐角或靠得太近的焊盘；先看 DRC 提示，再检查电源/地路径和板边距离，最后再确认丝印和图案。"
      ],
      materials: [
        "电子徽章 PCB 工程文件（嘉立创 EDA .epro2）：assets/files/pcb-design.epro2",
        "PCB 设计课程文档（飞书）：https://my.feishu.cn/docx/OaAZdQqa7odm1rxmH3XczLImnTc?from=from_copylink"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/pcb-schematic.jpg",
          caption: "嘉立创 EDA 原理图：电池 B1、开关 SW1、两颗 LED 和 100 Ω 电阻",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/pcb-layout.jpg",
          caption: "PCB 布局：板框、元件位置与头像线稿",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/pcb-3d-components.jpg",
          caption: "3D 预览：电池座、开关、LED 和电阻",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/pcb-3d-artwork.jpg",
          caption: "3D 预览：板面头像与焊盘布局",
          fit: "contain"
        }
      ]
    },
    {
      id: "lesson-09",
      no: 9,
      title: "中期项目 · 自主制作（一）",
      en: "MIDTERM I",
      summary:
        "中期项目做一架两栖无人机：从前期准备、SolidWorks 零件建模到装配检查，重点是解决一根轴带动两个平行面不同转速的传动问题。",
      date: "2026.12.02",
      status: "doing",
      milestone: true,
      tags: ["两栖无人机", "SolidWorks", "建模"],
      notes: [
        "中期项目我们组做的是两栖无人机：既能在空中飞，也能在地面滚。方案自己定、零件自己建，没有直接套用开源整机。",
        "前期用 SolidWorks 拆中心体、折叠臂、电机座和四个螺旋桨保护罩，装配图先检查中心结构和折叠关系；电机座目前是单独零件，暂未放回装配图。",
        "建模最花时间的是传动、履带方案取舍和 3D 打印公差；具体卡点、方案和迭代见上方开发历程图。物料清单已经确定，后续装配、布线和测试放到第二、第三部分。"
      ],
      questions: [
        "传动卡点：一根轴要同时服务上下两个平行面，但两个面转速不同；最后定下空中 3D 打印轴承、地面传动轮，四个保护罩兼作轮子。",
        "早期履带方案复杂难装，后来改成四个圆环滚轮；3D 打印热胀冷缩导致配合反复调整。控制用双主控，ESP32S2 控制四个 SG90 折叠舵机，程序完全自己写。"
      ],
      devmap: {
        kicker: "MIDTERM / 两栖无人机",
        title: "两栖无人机",
        summary: "空中飞 · 地面滚 · 自己定方案 / 自己建模",
        chips: ["SolidWorks", "双主控", "零件自建", "BOM 14 项"],
        branches: [
          {
            no: "01",
            title: "项目定位",
            points: ["两栖：空中飞 + 地面滚", "方案自己定，不套开源整机", "中心体、机臂、电机座全部自建"]
          },
          {
            no: "02",
            title: "前期准备",
            points: ["SolidWorks 起模", "拆成动力 / 传动 / 机身 / 供电", "先定中心体轴线和四个保护罩位置"]
          },
          {
            no: "03",
            title: "卡点：一根轴两个转速",
            points: ["上下两个平行面，转速要求不同", "同轴直接带 → 两面同速", "加复杂齿轮组 → 更重、更难装"]
          },
          {
            no: "04",
            title: "传动方案",
            points: ["空中：3D 打印轴承做旋转支撑", "地面：传动轮分动力", "四个保护罩兼作轮子，可在地面滚"]
          },
          {
            no: "05",
            title: "结构迭代与公差",
            points: ["履带式 → 四个圆环滚轮", "3D 打印热胀冷缩、尺寸误差大", "反复调间隙：能限制、不卡死、可转动"]
          },
          {
            no: "06",
            title: "零件与装配",
            points: ["central_body2 / motor_mount1 / motor_mount2 / foldable_arm", "四个 Propeller Guard + 折叠机臂 + 中心体", "电机座上下夹住电机，再和保护罩用螺丝/螺母固定", "装配图暂未放电机座；四个 STL 可下载"]
          },
          {
            no: "07",
            title: "控制与物料",
            points: ["双主控：飞行 + 舵机分工", "ESP32S2 → 四个 SG90 折叠舵机", "程序自己写；BOM 14 项"]
          },
          {
            no: "08",
            title: "下一步",
            points: ["装配 / 布线 / 控制调试", "测试放到第二、第三部分"]
          }
        ]
      },
      materials: [
        "电机座 1（STL）：assets/models/motor-mount-1.stl",
        "电机座 2（STL）：assets/models/motor-mount-2.stl",
        "可折叠机臂（STL）：assets/models/foldable-arm.stl",
        "中心体 central_body2（STL）：assets/models/central-body-2.stl"
      ],
      bom: [
        { name: "主控板", model: "STM32F103C8T6", qty: "1" },
        { name: "主控板", model: "ESP32S2 mini", qty: "1" },
        { name: "无刷电机", model: "2204 KV2300", qty: "4" },
        { name: "电调", model: "新西达30A", qty: "4" },
        { name: "姿态传感器", model: "GY-6500", qty: "1" },
        { name: "蓝牙模块", model: "HC-05", qty: "1" },
        { name: "航模锂电池", model: "格氏3S 800mAh", qty: "2" },
        { name: "聚合物锂电池", model: "3.7V聚合物锂电", qty: "1" },
        { name: "桨叶", model: "5045正反桨", qty: "2对" },
        { name: "舵机", model: "SG90", qty: "4" },
        { name: "3D打印耗材", model: "PLA", qty: "按需" },
        { name: "3D打印耗材", model: "PETG", qty: "按需" },
        { name: "导线", model: "信号线、电源线", qty: "若干" },
        { name: "扎带", model: "—", qty: "若干" }
      ],
      media: [
        {
          type: "image",
          src: "assets/images/midterm-assembly.jpg",
          caption: "两栖无人机中期装配图（SolidWorks，四个螺旋桨保护罩、中心板和折叠机臂）",
          fit: "contain"
        },
        {
          type: "model",
          key: "motor-mount-1",
          src: "assets/models/motor-mount-1.stl",
          caption: "电机座 1（48.5 × 4 × 48.5 mm）"
        },
        {
          type: "model",
          key: "motor-mount-2",
          src: "assets/models/motor-mount-2.stl",
          caption: "电机座 2（40 × 14 × 40 mm）"
        },
        {
          type: "model",
          key: "foldable-arm",
          src: "assets/models/foldable-arm.stl",
          caption: "可折叠机臂（170 × 34 × 64.5 mm）"
        },
        {
          type: "model",
          key: "central-body-2",
          src: "assets/models/central-body-2.stl",
          caption: "中心体 central_body2（160 × 12 × 70 mm）"
        }
      ]
    },
    {
      id: "lesson-10",
      no: 10,
      title: "中期项目 · 自主制作（二）",
      en: "MIDTERM II",
      summary:
        "把结构变成能动的整机：代码初调、无刷电机油门校准、舵机安装、布线和重心调整，代码原文件全部收在页面里。",
      date: "2026.12.09",
      status: "doing",
      milestone: true,
      tags: ["代码初调", "无刷电机", "舵机", "布线"],
      notes: [
        "第二部分主要做代码初调和硬件安装。先把单个电机、双电机、蓝牙、所有模块合并版和 S2Mini 舵机程序分别跑通，再合并到整机。",
        "无刷电机油门校准是最大的问题：四个电调的油门行程和起转点不一致，推油门时有的先转、有的不转；先逐个做行程校准，再在代码里对齐最小/最大值和小油门起转点。",
        "舵机安装非常困难：四个 SG90 要装进折叠机构，空间很小，舵机臂角度、连杆长度和限位都要反复调，否则会顶死或行程不够。",
        "布线也乱：电源、地、信号、电调、蓝牙、传感器线混在一起，面包板容易松或短路；按功能分束、贴标签、用扎带固定，先保证供电和共地。",
        "重心也要调：电池、电调、舵机的位置会改变整机重心，先静态找平衡，再移动电池和配重，线束也要固定好；线路成品照片、舵机功能视频和电机调试视频都放在素材区。"
      ],
      questions: [
        "无刷电机油门校准：四条电调的行程和起转点不一致，推油门会出现个别电机先转或不转。逐个做油门行程校准，再统一代码里的最小/最大值，并用小油门确认四个电机的起转点。",
        "舵机安装和布线：四个 SG90 装在折叠机构里，空间小，连杆角度、限位和中位容易调不好；线多且乱，面包板连接容易松或短路。先分束、贴标签、固定线束，再调舵机中位和限位。",
        "重心调整：电池、电调和舵机的位置会改变整机重心。先静态找平衡，再移动电池或加配重；线束也要固定，避免飞行中滑动。"
      ],
      code: ["single-motor", "two-motor", "bluetooth-it", "all-modules", "s2mini-servo"],
      materials: [
        "单个电机旋转（Word 原文档）：assets/files/single-motor.docx",
        "蓝牙模块（Word 原文档）：assets/files/bluetooth.docx",
        "S2Mini 舵机程序（.ino 原文件）：assets/files/s2mini-servo.ino"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/midterm-wiring-bench.jpg",
          caption: "布线过程：面包板、电调、电池与线束",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/midterm-wiring-harness.jpg",
          caption: "线路成品：机架内部线束与供电",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/midterm-servo-mount.jpg",
          caption: "四个 SG90 舵机安装与出线",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/midterm-servo-test.mp4",
          caption: "舵机功能测试",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/midterm-motor-test.mp4",
          caption: "无刷电机调试",
          orientation: "portrait"
        }
      ]
    },
    {
      id: "lesson-11",
      no: 11,
      title: "中期项目 · 自主制作（三）",
      en: "MIDTERM III",
      summary:
        "用第二版最终代码收尾：飞控调试、M2 电机起转点校准、舵机/线束复查和整机测试。",
      date: "2026.12.16",
      status: "done",
      milestone: true,
      tags: ["最终代码", "飞控调试", "整机测试"],
      notes: [
        "第三部分用第二版最终代码收尾。最终代码在所有模块合并版基础上改，主要做飞控调试：X 形四轴、角度模式，M1 前左、M2 前右、M3 后左、M4 后右，蓝牙油门和单电机测试都保留。",
        "联调时发现 M2 明显落后：给同样信号，M2 的起转点比其他电机高，一开始还误判成电调损坏；后来通过 5、6、7 组实验定位到初始油门差异，重新校准后四个电机同步。",
        "测试顺序：先台架电机（可调电源）和舵机/线束，再整机测试。4351、4352 是舵机与线束调试，4353 是电机台架，4349、4354 是整机测试；最终照片和视频放在素材区。",
        "最终版仍由两块主控分工，ESP32S2 控制四个 SG90 折叠舵机；测试时重点看供电、共地、线束固定、重心和电机同步。",
        "这个阶段以飞控调试和整机测试收尾，最终代码和 Word 原文档放在资料与产出。"
      ],
      questions: [
        "M2 起转点问题：同样信号下 M2 明显落后，起初误判为电调损坏；通过 5、6、7 组实验找初始油门差异，重新校准四个电机后同步。",
        "飞控调试：X 形四轴、角度模式、电机方向和四个电机的油门同步；最终代码里保留了 M2 单电机测试和单独微调。",
        "最终测试：台架电机、舵机/线束、整机测试分开做；上电前检查供电、共地、线束固定和重心，避免电机或舵机动作时拉扯。"
      ],
      code: ["final-v2"],
      materials: [
        "最终代码（第二版 Word 原文档）：assets/files/final-code-v2.docx"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/final-assembly-1.jpg",
          caption: "最终装配：整机与线路检查",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/final-assembly-2.jpg",
          caption: "最终装配：线路整理与整机检查",
          fit: "contain"
        },
        {
          type: "video",
          src: "assets/videos/final-servo-wiring-1.mp4",
          caption: "舵机与线束调试",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/final-servo-wiring-2.mp4",
          caption: "线路整理与舵机检查",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/final-motor-bench.mp4",
          caption: "电机台架测试",
          orientation: "landscape"
        },
        {
          type: "video",
          src: "assets/videos/final-test-1.mp4",
          caption: "整机测试 1",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/final-test-2.mp4",
          caption: "整机测试 2",
          orientation: "portrait"
        }
      ]
    }
  ],

  sections: [
    {
      id: "s00",
      no: 0,
      title: "个人简介",
      en: "PROFILE",
      icon: "user",
      lead: "我是谁，为什么来上这门课，以及这学期想做成什么。",
      desc:
        "用一个板块介绍自己：专业背景、兴趣方向、为什么选这门课，以及这学期想带走什么。它会是整份日志的起点。",
      slots: ["自我介绍", "选课动机", "技能与兴趣", "本学期目标"],
      notes: [
        "我是宋凯迪，学号 2025114164，目前是大二学生。今年刚转到现在的专业，所以这门课对我来说是大一的补修课程。",
        "我的动手经验不算多，焊接会一些基础操作；平时比较喜欢动手做一些有意思的小东西，对能真正运行、能拿在手里的作品更感兴趣。",
        "这学期的目标是掌握嵌入式相关的基础技术，同时把课程里的 3D 设计、3D 打印、PCB 等其他内容走一遍，最后能做出一些实物。"
      ],
      hideMedia: true,
      media: []
    },
    {
      id: "s01",
      no: 1,
      title: "什么是创客",
      en: "MAKER",
      icon: "compass",
      lead: "创客文化、课程地图，以及一件作品从想法到实物的路径。",
      desc:
        "记录创客文化的由来、课程的整体地图，以及我对「从代码到实物」的第一印象。先知道要去哪，再开始走。",
      slots: ["创客是什么", "课程地图", "第一次动手", "我的理解"],
      notes: [
        "创客不是一种固定的职业，更像一种处理问题的方式：从生活里的真实需求出发，自己动手把想法做成可以验证的原型。",
        "这门课把“从想法到实物”拆成一条路径：发现问题、明确需求、方案设计、原型制作、测试和迭代。3D 设计、3D 打印、电子焊接、嵌入式计算和 PCB 设计，都是这条路径上的工具。",
        "第一次课先建立课程地图：知道每节课大致在做什么，也明白最后要留下的不只是一个作品，还有完整的过程记录。"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/htmllog-preview.jpg",
          caption: "HTMLLog 首页效果",
          fit: "contain"
        }
      ]
    },
    {
      id: "s02",
      no: 2,
      title: "Git 项目管理",
      en: "GIT",
      icon: "git",
      lead: "仓库、提交、分支与回滚，以及这份日志的版本管理。",
      desc:
        "把每一次修改留下来：仓库怎么建、提交怎么写、出了问题怎么退回。顺便记录这个网站是如何被我一点点改出来的。",
      slots: ["仓库与目录", "常用命令", "提交记录", "踩坑记录"],
      notes: [
        "Git 的核心是版本：每完成一个小阶段就提交一次，把当时的代码、网页和文档状态保存下来。这样既能回看过程，也能在改坏之后退回之前的版本。",
        "第一次配置 Git/Gitee 时，软件安装和账号设置往往比建仓库更花时间：Git 装好后要确认命令可用，用户名、邮箱和访问令牌要一一对应。先把这些基础配置跑通，再开始提交，后面会省很多排查成本。",
        "课程作业使用 Gitee，GitHub 可以作为拓展。仓库不需要第一天就建好，可以随着课程推进逐步完善。第一次配置时，重点分清账号、昵称和访问令牌，并保存好令牌；启用 2FA 的账号在创建仓库或敏感操作时还需要额外验证。",
        "后续这份 HTMLLog 也会放进仓库管理，每次更新都可以留下提交记录。"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/gitee-profile.jpg",
          caption: "Gitee 个人主页与 my_project 仓库",
          fit: "contain"
        }
      ]
    },
    {
      id: "s03",
      no: 3,
      title: "3D 设计",
      en: "3D DESIGN",
      icon: "cube",
      lead: "建模思路、尺寸约束与装配关系。",
      desc:
        "从草图到三维模型：怎么拆结构、怎么定尺寸、怎么保证零件装得进去。这里会放模型截图、尺寸草图和导出文件。",
      slots: ["建模思路", "尺寸与结构", "文件导出", "渲染图"],
      notes: [
        "3D 设计使用 Fusion 360。它的安装、教育许可和界面命令比普通软件多几步；先把视图操作、草图工具和常用命令熟悉一遍，再开始建模。Fusion 360 同时支持实体和曲面建模，适合从二维草图一步步做出可制造的结构。",
        "拉伸、旋转、扫掠、放样和合并，是把草图变成实体的基础操作。练习以一枚个性戒指为例：先画 2 mm × 6 mm 的截面，在距离截面 10 mm 处画旋转轴，绕轴旋转 360° 得到指环。",
        "文字部分先测量指环周长，在平行于轴线的平面上投影边线，按周长画矩形；加入文字并分解后，用凸雕把文字做到指环表面，倒角后导出 STL，讲义中的草图也可以导出 DXF 供激光切割使用。",
        "练习戒指的 STL 放在下面素材位，可以旋转查看；建模讲义 PDF 也在同一区域。"
      ],
      media: [
        {
          type: "model",
          key: "ring",
          src: "assets/models/ring.stl",
          caption: "个性戒指 · 3D 设计练习（42 × 40.8 × 12 mm）"
        },
        {
          type: "file",
          src: "assets/files/personal-ring.pdf",
          caption: "3D 建模讲义：个性戒指（凸雕刻字）"
        }
      ]
    },
    {
      id: "s04",
      no: 4,
      title: "3D 打印",
      en: "3D PRINTING",
      icon: "printer",
      lead: "切片、材料、支撑与后处理。",
      desc:
        "同一份模型，不同的摆放方向、层高和支撑会得到完全不同的结果。记录参数、失败样件和最后的成品。",
      slots: ["切片参数", "打印过程", "失败与修正", "成品照片"],
      notes: [
        "3D 打印使用拓竹打印机，在 9318 上机。两人一组共用一台机器，这个分组也会作为后续中期项目的固定小组。",
        "打印的模型来自 Fusion 导出的 STL。打印前要检查模型、确定摆放方向并完成切片；打印后处理支撑和毛刺，再检查尺寸和装配。",
        "第一次打印时，失败往往来自细节：平台不干净、第一层高度不对、模型摆放不稳、支撑不足，或者切片参数和材料不匹配。先用小件试打、检查首层，再打印正式模型；失败样件不要急着扔，留着对比参数，通常比只看教程更快找到原因。",
        "打印课同时启动“真实需求”项目：可以从学院老师提交的需求里认领，也可以自己找任课老师、宿管、食堂、保安或图书馆、实验室的工作人员作为真实客户；必须是真人，不能编造需求。同一需求允许多人做不同方案，最后要完成沟通、建模、打印、交付、拍照和复盘的闭环，并在第 12 周前收齐反馈。",
        "我在需求认领表里选的是水杯架；底座和悬挂架两个零件都是自己建模的，STL 放在下面的素材位，可以旋转查看。",
        "打印过程、问题视频、打印出来的底座和最后组装好的成品都放在下面素材位。"
      ],
      media: [
        {
          type: "model",
          key: "cup-base",
          src: "assets/models/cup-base.stl",
          caption: "水杯架 · 底座（250 × 20 × 100 mm）"
        },
        {
          type: "model",
          key: "cup-hanger",
          src: "assets/models/cup-hanger.stl",
          caption: "水杯架 · 悬挂架（243.6 × 184 × 93.6 mm）"
        },
        {
          type: "image",
          src: "assets/images/print-process.jpg",
          caption: "打印过程中的底座与支撑",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/print-issue.mp4",
          caption: "打印中遇到的问题",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/print-base.jpg",
          caption: "打印出来的底座",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/print-final.jpg",
          caption: "最后打印并组装好的成品",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "file",
          src: "https://www.kdocs.cn/l/ciMu3BUaxZCS",
          caption: "学院 3D 打印需求认领表（WPS）"
        }
      ]
    },
    {
      id: "s05",
      no: 5,
      title: "电子焊接",
      en: "SOLDERING",
      icon: "tool",
      lead: "工具、焊点、贴片与排查。",
      desc:
        "从工具和通孔电阻开始，练习焊点、贴片元件和虚焊排查；这里记录课堂练习、集中训练和焊好的电路板。",
      slots: ["工具与材料", "焊接练习", "焊点检查", "安全注意"],
      notes: [
        "电子焊接课从工具开始：焊锡丝、电烙铁、烙铁架、高温海绵、斜口钳、吸锡器、松香，以及电路板上的焊盘、通孔和走线。",
        "老师讲了电路板的基本知识：焊盘和通孔的作用、元件面与焊接面、极性元件的方向，以及虚焊、连锡、假焊这些常见问题。真正动手前，先练习焊接练习板上的电阻。",
        "练习从电阻开始：引脚穿过焊盘，先给烙铁头挂一点锡，再同时加热焊盘和引脚，送锡、撤锡、撤烙铁；焊点要小而亮，呈圆锥状，不能堆成一团。",
        "我大一学过焊接技术，所以这部分相对简单；但课上还是把工具认全了，也重新注意了烙铁温度、松香助焊、焊接时间和元件极性的细节。",
        "课后还开展了一次焊接集中训练，重点是贴片焊接。贴片元件没有长引脚，先用镊子摆正，在一个焊盘上固定，再焊另一端；引脚密的芯片要补一点助焊剂，连锡时用吸锡带或吸锡器清理。",
        "训练时焊了一块 LED 电路板，加上之前课后的多功能信号发生器板，都放在素材区。"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/solder-tools.jpg",
          caption: "焊接工具与耗材：焊锡丝、烙铁架、斜口钳、吸锡器、松香",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/solder-board.jpg",
          caption: "课后焊好的多功能信号发生器电路板（通电点亮）",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/solder-training-board.jpg",
          caption: "焊接集中训练时完成的 LED 电路板",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/solder-training-lit.jpg",
          caption: "焊接集中训练完成的 LED 电路板（点亮）",
          fit: "contain"
        }
      ]
    },
    {
      id: "s06",
      no: 6,
      title: "嵌入式计算",
      en: "EMBEDDED",
      icon: "cpu",
      lead: "ESP32 开发、GPIO、传感器与电机。",
      desc:
        "从点亮 LED 到按键、呼吸灯、光敏电阻，再到 WiFi、舵机和步进电机；记录环境、接线和调试问题。",
      slots: ["开发环境", "GPIO 与传感器", "联网与舵机", "电机与调试"],
      notes: [
        "嵌入式计算以 ESP32 为核心。课前要把排针焊好、装开发环境；Arduino IDE + ESP32 支持包、交大自研 wildcode、官方 IDF 都是可选路线。",
        "练习从 Hello world、数字输出闪灯开始，接着是数字输入按键、模拟输出呼吸灯、模拟输入光敏电阻；对应 GPIO、PWM、ADC。",
        "后续扩展到 WiFi、舵机和 WiFi 控制舵机；步进电机用 DRV8825 模块驱动，理解脉冲/方向控制和供电。",
        "串口识别、驱动、板卡选择和下载时序是常见问题，资料里专门有「找不到串口？」的入口。",
        "E0–E9 的练习二维码索引放在素材位，详细记录在 lesson-06 和 lesson-07。"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/embedded-qr.png",
          caption: "嵌入式练习二维码索引：E0–E9（环境、GPIO、PWM、ADC、WiFi、舵机与串口排查）",
          fit: "contain"
        }
      ]
    },
    {
      id: "s07",
      no: 7,
      title: "中期创客项目",
      en: "MIDTERM",
      icon: "flag",
      lead: "两栖无人机：建模、代码与整机测试的完整交付。",
      desc:
        "把第 9–11 课三次制作合成一个项目：从结构建模、代码初调到布线、调试和最终测试，记录完整过程和取舍。",
      milestone: true,
      slots: ["建模与结构", "代码与布线", "整机测试", "问题复盘"],
      notes: [
        "中期项目做的是两栖无人机：空中飞、地面滚，方案自己定、零件自己建，没有直接套用开源整机。",
        "建模阶段用 SolidWorks 做中心体、两种电机座、折叠臂和四个保护罩；最卡住的是一根轴要带上下两个平行面但转速不同，最后定下空中 3D 打印轴承、地面传动轮，四个圆环兼作轮子。3D 打印热胀冷缩导致配合反复调；电机座上下夹住电机，再和保护罩用螺丝/螺母固定。",
        "代码与硬件阶段把单个电机、双电机、蓝牙、所有模块合并版和 S2Mini 舵机程序逐个跑通；无刷电机油门校准、四个 SG90 折叠舵机安装、线束整理和重心调整是主要工作。",
        "最终用第二版代码收尾：X 形四轴、角度模式，M1 前左、M2 前右、M3 后左、M4 后右；联调发现 M2 起转点高，通过 5、6、7 组实验定位并重新校准，之后做台架、舵机和整机测试。",
        "三部分的代码、STL 模型、BOM 表格和完整视频分别在第 9、10、11 课；这个板块上方整合了开发历程图和三阶段代码，下方是全部过程素材，页面底部可以直接跳到三次课程记录。"
      ],
      relatedLessonIds: ["lesson-09", "lesson-10", "lesson-11"],
      code: ["single-motor", "two-motor", "bluetooth-it", "all-modules", "s2mini-servo", "final-v2"],
      devmap: {
        "kicker": "MIDTERM / 两栖无人机",
        "title": "两栖无人机",
        "summary": "空中飞 · 地面滚 · 自己定方案 / 自己建模",
        "chips": [
          "SolidWorks",
          "双主控",
          "零件自建",
          "BOM 14 项"
        ],
        "branches": [
          {
            "no": "01",
            "title": "项目定位",
            "points": [
              "两栖：空中飞 + 地面滚",
              "方案自己定，不套开源整机",
              "中心体、机臂、电机座全部自建"
            ]
          },
          {
            "no": "02",
            "title": "前期准备",
            "points": [
              "SolidWorks 起模",
              "拆成动力 / 传动 / 机身 / 供电",
              "先定中心体轴线和四个保护罩位置"
            ]
          },
          {
            "no": "03",
            "title": "卡点：一根轴两个转速",
            "points": [
              "上下两个平行面，转速要求不同",
              "同轴直接带 → 两面同速",
              "加复杂齿轮组 → 更重、更难装"
            ]
          },
          {
            "no": "04",
            "title": "传动方案",
            "points": [
              "空中：3D 打印轴承做旋转支撑",
              "地面：传动轮分动力",
              "四个保护罩兼作轮子，可在地面滚"
            ]
          },
          {
            "no": "05",
            "title": "结构迭代与公差",
            "points": [
              "履带式 → 四个圆环滚轮",
              "3D 打印热胀冷缩、尺寸误差大",
              "反复调间隙：能限制、不卡死、可转动"
            ]
          },
          {
            "no": "06",
            "title": "零件与装配",
            "points": [
              "central_body2 / motor_mount1 / motor_mount2 / foldable_arm",
              "四个 Propeller Guard + 折叠机臂 + 中心体",
              "电机座上下夹住电机，再和保护罩用螺丝/螺母固定",
              "装配图暂未放电机座；四个 STL 可下载"
            ]
          },
          {
            "no": "07",
            "title": "控制与物料",
            "points": [
              "双主控：飞行 + 舵机分工",
              "ESP32S2 → 四个 SG90 折叠舵机",
              "程序自己写；BOM 14 项"
            ]
          },
          {
            "no": "08",
            "title": "下一步",
            "points": [
              "装配 / 布线 / 控制调试",
              "测试放到第二、第三部分"
            ]
          }
        ]
      },
      media: [
        {
          type: "image",
          src: "assets/images/midterm-assembly.jpg",
          caption: "中期装配图：中心体、折叠臂与四个保护罩",
          fit: "contain"
        },
        {
          type: "model",
          key: "motor-mount-1",
          src: "assets/models/motor-mount-1.stl",
          caption: "电机座 1（48.5 × 4 × 48.5 mm）"
        },
        {
          type: "model",
          key: "motor-mount-2",
          src: "assets/models/motor-mount-2.stl",
          caption: "电机座 2（40 × 14 × 40 mm）"
        },
        {
          type: "model",
          key: "foldable-arm",
          src: "assets/models/foldable-arm.stl",
          caption: "可折叠机臂（170 × 34 × 64.5 mm）"
        },
        {
          type: "model",
          key: "central-body-2",
          src: "assets/models/central-body-2.stl",
          caption: "中心体 central_body2（160 × 12 × 70 mm）"
        },
        {
          type: "image",
          src: "assets/images/midterm-wiring-bench.jpg",
          caption: "布线过程：面包板、电调、电池与线束",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/midterm-wiring-harness.jpg",
          caption: "布线：机架内部线束与供电",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/midterm-servo-mount.jpg",
          caption: "四个 SG90 舵机安装",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/midterm-servo-test.mp4",
          caption: "舵机功能测试",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/midterm-motor-test.mp4",
          caption: "无刷电机调试",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/final-assembly-1.jpg",
          caption: "最终装配：整机与线路检查",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/final-assembly-2.jpg",
          caption: "最终装配：线路整理与整机检查",
          fit: "contain"
        },
        {
          type: "video",
          src: "assets/videos/final-servo-wiring-1.mp4",
          caption: "舵机与线束调试",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/final-servo-wiring-2.mp4",
          caption: "线路整理与舵机检查",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/final-motor-bench.mp4",
          caption: "电机台架测试",
          orientation: "landscape"
        },
        {
          type: "video",
          src: "assets/videos/final-test-1.mp4",
          caption: "整机测试 1",
          orientation: "portrait"
        },
        {
          type: "video",
          src: "assets/videos/final-test-2.mp4",
          caption: "整机测试 2",
          orientation: "portrait"
        }
      ]
    },
    {
      id: "s08",
      no: 8,
      title: "PCB 设计",
      en: "PCB",
      icon: "circuit",
      lead: "原理图、布局、布线与 3D 预览。",
      desc:
        "用嘉立创 EDA 做一枚 45 × 45 mm 电子徽章：从原理图到板面头像和 3D 检查，记录元件、布局和工程文件。",
      slots: ["原理图", "元件与布局", "布线", "3D 预览"],
      notes: [
        "PCB 设计课在二教，用嘉立创 EDA 标准版在网页端完成。课前注册标准版账号，准备 45 mm × 45 mm 的头像 DXF，课上做一枚电子徽章。",
        "原理图里放了电池 B1、开关 SW1、两颗 LED 和两个 100 Ω 电阻：开关串在供电回路里，LED 各串一个限流电阻。元件封装按 BOM 选，开关用 SW-TH_SS12D00G2，电池座用 BAT-TH_BS-2-1，LED 用 D0805，电阻用 R_AXIAL-0.4。",
        "PCB 阶段把板框定成 45 × 45 mm，摆放电池座、LED、电阻和开关，再用头像线稿做板面图案。布线时把电源和地连起来，检查焊盘间距、过孔和元件朝向，避免丝印/图案压到焊盘。",
        "最后打开 3D 预览检查电池座、开关和 LED 的高度与位置，以及板面头像是否完整；3D 预览图、原理图和布局图都放在素材位。",
        "工程文件是嘉立创 EDA 的 .epro2，放在素材位；后面如果要打样，还要再做 DRC 和导出 Gerber/BOM。"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/pcb-schematic.jpg",
          caption: "嘉立创 EDA 原理图：电池 B1、开关 SW1、两颗 LED 和 100 Ω 电阻",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/pcb-layout.jpg",
          caption: "PCB 布局：板框、元件位置与头像线稿",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/pcb-3d-components.jpg",
          caption: "3D 预览：电池座、开关、LED 和电阻",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/pcb-3d-artwork.jpg",
          caption: "3D 预览：板面头像与焊盘布局",
          fit: "contain"
        },
        {
          type: "file",
          src: "assets/files/pcb-design.epro2",
          caption: "电子徽章 PCB 工程文件（嘉立创 EDA .epro2）"
        }
      ]
    },
    {
      id: "s09",
      no: 9,
      title: "激光切割",
      en: "LASER",
      icon: "scissors",
      lead: "矢量图、切割参数与表面雕刻。",
      desc:
        "从图纸到成品：线条闭合、切割与雕刻分层、功率和速度都会影响边缘与细节。记录图纸、参数和最后的成品。",
      slots: ["矢量图", "切割参数", "切割与雕刻", "成品"],
      notes: [
        "激光切割是用聚焦后的激光束沿矢量路径把板材切透；把功率调低、速度调快，也可以只在表面雕刻，不切透。木板、亚克力和纸板都能加工，但不同材料的功率、速度和气味差别很大。",
        "做图纸时要把外轮廓、挂孔和雕刻内容分开：外轮廓必须闭合，文字要转成曲线，线稿不能细到烧断；孔位和边距要留够，否则成品容易缺角或挂绳穿不过去。",
        "上机前先区分切割线和雕刻线，设置功率、速度、焦点和材料厚度；先切一个小样，看能不能切透、边缘是否发黑，再加工正式件。激光工作时不能离人，注意排烟和防火。",
        "这次做的是一个木质姓名牌：外框和右上角挂孔切透，人物线稿、姓名和学号用雕刻的方式烧在木板上；成品在素材区。"
      ],
      media: [
        {
          type: "image",
          src: "assets/images/laser-tag.jpg",
          caption: "木质姓名牌成品：外框和挂孔切透，人物线稿、姓名与学号雕刻在表面",
          fit: "contain",
          orientation: "portrait"
        }
      ]
    },
    {
      id: "s10",
      no: 10,
      title: "设计思维",
      en: "DESIGN THINKING",
      icon: "bulb",
      lead: "发现问题、迭代方案与把想法讲清楚。",
      desc:
        "把设计思维当成做东西时的判断方式：先理解真实问题，再发散、做原型、验证和复盘，而不是一开始就盯着答案。",
      slots: ["问题发现", "创意发散", "原型验证", "表达与复盘"],
      notes: [
        "设计思维不是先想一个漂亮的方案，而是先把问题弄清楚。做 3D 打印的“真实需求”项目时，客户说的“想要一个杯子架”，背后可能是桌面空间不够、杯子容易碰倒；如果只听字面，很容易做出来一个自己觉得好看、但对方用不上的东西。",
        "理解需求时，要区分“他说的”和“他真正要解决的”。多问一句使用场景，观察他原来的做法，量一下尺寸和限制，比急着画图纸更有用；很多约束不是拍脑袋能想出来的。",
        "想方案时先把数量放开，不急着评价。同一个需求可以有很多种路径：分格、抽拉、可堆叠，换材料、换固定方式；先把可能性摊开，再按可制造性、成本、时间和使用体验收敛。",
        "原型是拿来被推翻的，不是拿来证明自己对的。用纸板、3D 打印小样或简单电路先验证最不确定的地方，比把整个东西做完再发现问题省时间；失败样件要留下来，它们告诉你哪个假设不成立。",
        "最后要把方案讲清楚：问题是什么、为什么这样取舍、验证到了哪一步、还有什么没解决。复盘不是写感想，而是把下次能复用的经验留下来。",
        "这门课里，设计思维和具体工具是交织的：建模、打印、焊接、PCB 都是把想法落地的工具，但工具不能代替判断。先想清楚为谁做、为什么做，再决定用什么工具。"
      ],
      hideMedia: true,
      media: []
    },
    {
      id: "s11",
      no: 11,
      title: "期末创新项目",
      en: "FINAL",
      icon: "rocket",
      lead: "机械臂「芯智臂」：两天开发日志，结构返工、电源排查与最终成品。",
      desc:
        "从首件打印、夹爪装配到第二天的齿轮返工、12V 供电线排查和整机收尾；记录两天的开发历程、问题定位与成品留档。",
      milestone: true,
      slots: ["结构打印", "结构返工", "电控联调", "最终成品"],
      notes: [
        "期末项目做的是机械臂「芯智臂」。第一天完成了夹爪、齿轮和连杆的 3D 模型与首件打印，夹爪已装配；电控上 3 路舵机动作正常，步进电机经排查后更换同型号电机也能转动。第二天继续做结构返工和整机收尾。",
        "12 月 19 日一整天从 09:50 做到 21:30。最开始卡在 3D 打印：模型切片后无法开始，换了两间教室、两种打印机都不行；先后把 3MF 转 STL、核对打印机型和耗材、排除设备占用、故障以及小件翘边，最后发现是源文件没有修改权限，修复后第一件结构件打印成功。",
        "打印完成后清理、检查并装配夹爪，确认 3 路舵机能动；步进电机完全不转。按供电—驱动—接线—代码—本体逐项排查：5V 供电时电机端只有 0.xV，而电机规格是 12V；改 12V、换驱动、请老师查线并修改代码后，电机只短时动一下又停，驱动板芯片发烫、电机不烫。",
        "最后换同型号步进电机（NEMA17HS4023S，12V，1.0A，3.6Ω/相，0.13N·m）后立即正常转动，说明原电机本体异常。过程中也发现 5V 供电不足、接线和代码问题；驱动板是否受损、长时间运行是否稳定还要复测，原因没查清前不应长时间通电。",
        "复盘下来，比较有用的顺序是：多设备复现缩小范围，但最终要回到源文件；电控先量供电再换器件；替换法可以定位执行器本体；芯片发烫必须停下来检查；目前代码是最薄弱的一环，老师修改的版本还没有整理成自己能讲清楚的代码。",
        "第一天收尾时列出的下一步是整理并注释驱动代码、备份可运行版本；检查连杆、齿轮啮合、紧固件和翘边；再做 3 路舵机 + 步进电机的联合动作、零位/限位、负载和连续运行测试；12V 下复测电流和温升；最后把日志、照片和参数继续补进这个页面。",
        "第二天（12 月 20 日）进入结构返工和整机收尾。3D 打印时齿轮先后约两版出现变形，装配中又发现中臂和夹爪有问题；机构从“初具雏形”继续调整，逐步推进到整机成型。",
        "装配过程中还有一个小插曲：一颗十字螺丝被拧成了圆形，拆卸前后用了约半小时。打印缺陷和装配问题都没有改变最终方案，但明显拖慢了收尾进度，后续需要补做齿轮尺寸、打印参数和切片记录。",
        "电控测试时，原本能转的步进电机突然停转，电压读数一直为 0，现场一度怀疑电机损坏；检查供电线路后发现是 12V 供电线被扯断，排除电机本体故障，之后继续整机调试。",
        "当天完成步进电机和舵机调试，形成最终成品；照片拍摄于 14:18，画面中能看到白色底座、中臂、夹爪、3 路蓝色舵机和手机端界面，舵机线束沿臂体引出。第二天复盘的重点是：0V 不是电机损坏的直接证据，要先查供电、线缆和接头；重复打印缺陷要记录参数；小零件也要准备备件；结构问题要边装边查、先在小总成试装；线缆固定与应力释放属于整机可靠性，确认线缆安全前不长时间通电。下一步固定 12V 线和舵机线束、更换滑丝螺丝、复查中臂/夹爪/齿轮啮合、补齐打印参数，并做一次完整动作演示和连续通电检查。"
      ],
      devmap: {
        kicker: "FINAL / 芯智臂",
        title: "芯智臂",
        summary: "机械臂 · 两天开发：结构返工、电源排查、最终成品",
        chips: ["12-19", "12-20", "结构返工", "最终成品"],
        branches: [
          {
            no: "01",
            title: "项目定位",
            points: ["机械臂「芯智臂」", "3D 打印夹爪 / 齿轮 / 连杆", "3 路舵机 + 步进电机"]
          },
          {
            no: "02",
            title: "建模与首件打印",
            points: ["09:50 核对夹爪、齿轮、连杆模型", "切片后送打", "首件打印验证"]
          },
          {
            no: "03",
            title: "卡点 1：3D 打印无法开始",
            points: ["两间教室、两种打印机都不行", "3MF→STL、机型、耗材逐个排除", "设备被占用/故障、小件翘边", "根因：源文件没有修改权限；修复后打印成功"]
          },
          {
            no: "04",
            title: "夹爪与舵机",
            points: ["清理、检查打印件", "夹爪装配", "3 路舵机动作正常", "步进电机完全不转"]
          },
          {
            no: "05",
            title: "卡点 2：步进电机不转",
            points: ["5V 时电机端仅 0.xV；规格 12V", "改 12V、换驱动、查线、老师改代码仍不转", "芯片发烫、电机不烫", "换同型号电机后正常转动"]
          },
          {
            no: "06",
            title: "复盘",
            points: ["多设备复现 ≠ 源头检查", "先量供电，再换器件", "替换法定位执行器本体", "发热必须停机；代码是薄弱环节"]
          },
          {
            no: "07",
            title: "第一天：下一步",
            points: ["整理并注释驱动代码", "检查连杆、齿轮、紧固件", "联合动作 / 零位 / 限位", "12V 电流、温升与散热"]
          },
          {
            no: "08",
            title: "第一天：产出",
            points: ["夹爪/齿轮/连杆首件打印完成", "夹爪装配完成", "舵机正常；步进单机构验证通过", "整机验证待开展"]
          },
          {
            no: "09",
            title: "第二天：结构返工",
            points: ["3D 打印齿轮约两版变形", "中臂与夹爪问题", "十字螺丝滑丝，拆卸约半小时", "机构继续返工到整机成型"]
          },
          {
            no: "10",
            title: "卡点 3：电机突然停转",
            points: ["原本能转，测试中突然停转", "电压读数持续 0V", "检查线路：12V 供电线被扯断", "排除电机本体故障"]
          },
          {
            no: "11",
            title: "最终成品",
            points: ["完成步进电机与舵机调试", "14:18 最终成品留档", "白色底座 / 中臂 / 夹爪 / 3 路蓝色舵机 / 手机端界面"]
          },
          {
            no: "12",
            title: "第二天：复盘与收尾",
            points: ["0V 先查供电、线缆和接头", "重复打印缺陷要记录参数与尺寸", "工具规格、小螺丝备件", "线缆固定与应力释放；完整演示录像与归档"]
          }
        ]
      },
      media: [
        {
          type: "image",
          src: "assets/images/project-gripper-worklog.jpg",
          caption: "夹爪 3D 模型（左）与打印装配实物（右）",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/project-printed-parts.jpg",
          caption: "3D 打印平台上的蓝色结构件",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/project-cad-gripper.jpg",
          caption: "夹爪、齿轮与连杆模型",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/project-gripper-assembled.jpg",
          caption: "打印并装配好的夹爪",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/project-workbench.jpg",
          caption: "工作台与打印结构件",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/project-motor-spec.jpg",
          caption: "NEMA17HS4023S 步进电机参数",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/project-team-1.jpg",
          caption: "电控联调现场",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/project-team-2.jpg",
          caption: "检查接线与调试",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/project-wiring-desk.jpg",
          caption: "工作台接线与调试",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/project-team-3.jpg",
          caption: "现场联调",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/project-team-4.jpg",
          caption: "检查接线",
          fit: "contain",
          orientation: "portrait"
        },
        {
          type: "image",
          src: "assets/images/project-laptop.jpg",
          caption: "电脑端调试",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/project-print-day2.jpg",
          caption: "第二天的 3D 打印现场",
          fit: "contain"
        },
        {
          type: "image",
          src: "assets/images/project-final-arm.jpg",
          caption: "芯智臂最终成品（2026-12-20 14:18）",
          fit: "contain"
        }
      ]
    }
  ]
};
