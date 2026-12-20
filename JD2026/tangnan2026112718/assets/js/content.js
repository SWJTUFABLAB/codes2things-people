/* =========================================================
   内容数据 —— 以后加照片、加视频，只改这个文件
   ---------------------------------------------------------
   新增一张照片：往 assets/img/ 里放图，再往 photos 数组里
   加一条 { thumb, src, caption, cat } 即可。
   新增一个视频：把 bilibili / 其他平台的嵌入地址填到 videos
   里对应条目的 embed 字段，页面会自动把它换成播放器。
   ========================================================= */

window.SITE_CONTENT = {

  /* 图集分类顺序（第一个是最左边的「全部」按钮） */
  categories: ["中期项目", "3D 打印", "PCB 设计", "焊接"],

  photos: [
    {
      id: "midterm-cad",
      cat: "中期项目",
      caption: "Fusion 360 里的底座与摆臂：四角 M3 孔、中心凸盘穿孔、侧面夹紧耳",
      thumb: "./assets/img/thumbs/midterm-cad.jpg",
      src: "./assets/img/midterm-cad.jpg"
    },
    {
      id: "midterm-1",
      cat: "中期项目",
      caption: "底座与 NEMA17 电机装配，中心孔与电机凸盘对齐",
      thumb: "./assets/img/thumbs/midterm-1.jpg",
      src: "./assets/img/midterm-1.jpg"
    },
    {
      id: "midterm-2",
      cat: "中期项目",
      caption: "电机、12V 电源与杜邦线接线，装配前的零件状态",
      thumb: "./assets/img/thumbs/midterm-2.jpg",
      src: "./assets/img/midterm-2.jpg"
    },
    {
      id: "midterm-wiring",
      cat: "中期项目",
      caption: "中期项目展位上的散件与连线：3D 打印件、步进电机、驱动板与杜邦线",
      thumb: "./assets/img/thumbs/midterm-wiring.jpg",
      src: "./assets/img/midterm-wiring.jpg"
    },
    {
      id: "midterm-3",
      cat: "中期项目",
      caption: "ESP32 步进电机程序在 Arduino IDE 中编译上传",
      thumb: "./assets/img/thumbs/midterm-3.jpg",
      src: "./assets/img/midterm-3.jpg"
    },
    {
      id: "midterm-print",
      cat: "中期项目",
      caption: "Bambu Lab A1 mini 正在打印橙色底座，旁边是 Bambu Studio 切片界面",
      thumb: "./assets/img/thumbs/midterm-print.jpg",
      src: "./assets/img/midterm-print.jpg"
    },
    {
      id: "midterm-arm",
      cat: "中期项目",
      caption: "摆臂在打印平台上成型，镂空三角让摆臂又轻又硬",
      thumb: "./assets/img/thumbs/midterm-arm.jpg",
      src: "./assets/img/midterm-arm.jpg"
    },
    {
      id: "midterm-card",
      cat: "中期项目",
      caption: "中期项目卡片（B-10）：选题「基于 ESP-32 的灯光开关」，成员唐楠、李昊阳",
      thumb: "./assets/img/thumbs/midterm-card.jpg",
      src: "./assets/img/midterm-card.jpg"
    },
    {
      id: "ring-3d",
      cat: "3D 打印",
      caption: "Fusion 360 里建的戒指，表面凸起「唐楠」两个字",
      thumb: "./assets/img/thumbs/ring-3d.jpg",
      src: "./assets/img/ring-3d.jpg"
    },
    {
      id: "ring-printed",
      cat: "3D 打印",
      caption: "用黄色 PLA 打出来的成品，戴在手上的样子",
      thumb: "./assets/img/thumbs/ring-printed.jpg",
      src: "./assets/img/ring-printed.jpg"
    },
    {
      id: "ring-real",
      cat: "3D 打印",
      caption: "戒指侧面细节：字是直接建模出来的，没有后期加工",
      thumb: "./assets/img/thumbs/ring-real.jpg",
      src: "./assets/img/ring-real.jpg"
    },
    {
      id: "pcb-schematic",
      cat: "PCB 设计",
      caption: "原理图：电池经开关分成两路，各串一颗 100Ω 电阻限流后点亮 LED",
      thumb: "./assets/img/thumbs/pcb-schematic.jpg",
      src: "./assets/img/pcb-schematic.jpg"
    },
    {
      id: "pcb-1",
      cat: "PCB 设计",
      caption: "立创 EDA 中的圆形板布局：电池座、两颗 LED、开关与限流电阻",
      thumb: "./assets/img/thumbs/pcb-1.jpg",
      src: "./assets/img/pcb-1.jpg"
    },
    {
      id: "pcb-2",
      cat: "PCB 设计",
      caption: "在丝印层上画出图案，让板子不只是块电路板",
      thumb: "./assets/img/thumbs/pcb-2.jpg",
      src: "./assets/img/pcb-2.jpg"
    },
    {
      id: "pcb-3",
      cat: "PCB 设计",
      caption: "逐层检查元件与走线，确认没有漏连",
      thumb: "./assets/img/thumbs/pcb-3.jpg",
      src: "./assets/img/pcb-3.jpg"
    },
    {
      id: "pcb-preview",
      cat: "PCB 设计",
      caption: "打样前的效果预览：蓝色阻焊、红色 LED 亮起",
      thumb: "./assets/img/thumbs/pcb-preview.jpg",
      src: "./assets/img/pcb-preview.jpg"
    },
    {
      id: "soldering",
      cat: "焊接",
      caption: "手工焊完的分立元件练习板，15 颗 LED 全部点亮",
      thumb: "./assets/img/thumbs/soldering.jpg",
      src: "./assets/img/soldering.jpg"
    }
  ],

  videos: [
    {
      title: "中期项目演示：远程按下开关",
      note: "待补充",
      embed: ""
    },
    {
      title: "焊接过程记录",
      note: "待补充",
      embed: ""
    }
  ]
};