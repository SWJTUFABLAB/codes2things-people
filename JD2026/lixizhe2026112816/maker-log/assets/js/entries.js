/* ============================================================
   造物日志 · 内容文件
   ------------------------------------------------------------
   ★ 你只需要改这一个文件，改完保存、刷新浏览器就行。
   ★ 只改冒号后面「引号里」的文字，前面的英文单词别动。
   ★ 正文用反引号包着（键盘左上角 Esc 下面、数字 1 左边那个键），
     正文里面千万不要再出现反引号和 ${ ，否则整页会变空白。
   ★ 想加图片：把图片放进 images 文件夹，再写进 images: [] 里。
   ============================================================ */

window.SITE = {
  name: "李熙喆",
  title: "造物日志",
  kicker: "MAKER LOG · 2026 秋",
  subtitle: "BUILD · FAIL · LEARN · REPEAT",
  intro: "这学期我第一次拿起烙铁、第一次把代码烧进芯片、第一次把一块板子从设计图变成实物。虽然过程曲折，但是我也体会到了成功的感觉。",
  school: "西南交通大学",
  term: "2026 秋季学期",
  gitee: "https://gitee.com/lxz2008/maker-log"
};

window.ENTRIES = [
  {
    id: "about",
    no: "01",
    title: "个人简介",
    date: "第 1 课",
    tags: ["关于我", "起点"],
    body: `

## 我是谁
我是李熙喆，来自2026级集成电路科学与工程专业1班
- **学号**：2026112816
- **关键词**：健身，篮球，徒步，好奇心
`,
    images: [
      "images/01.1.jpg",
      "images/01.2.jpg",
      "images/01.3.png"
    ]
  },

  {
    id: "maker",
    no: "02",
    title: "什么是创客",
    date: "第 1 课",
    tags: ["概念", "第一课"],
    body: `
第一节课之后，我发现“创客”和我原来想的不太一样。

## 我原来以为
创客就是一群手很巧、什么都会做的人。

## 现在我觉得
- **会失败**：做十次坏九次是正常的，重要的是知道第九次坏在哪。
- **会分享**：图纸、代码、翻车现场都发出来，别人才能少走弯路。
- **会动手**：想法停在脑子里不算数，得先做出一个很丑的原型。
`,
    images: []
  },

  {
    id: "git",
    no: "03",
    title: "Git",
    date: "第 2 课",
    tags: ["工具", "版本控制"],
    body: `

## 我学会的四条命令
    git status
    git add .
    git commit -m "说明这次改了什么"
    git push

## 人话解释
- commit 就像游戏存档：每做完一小步存一次，做坏了可以读档。
- push 就是把存档上传到 Gitee，老师那边才看得见。

## 踩过的坑
- 忘记先 commit 就 push，结果提示 Everything up-to-date，其实什么都没传上去。
- 把文件名和用户名搞混，导致上传作业时的链接都是错的
`,
    images: ["images/03.1.jpg"]
  },

  {
    id: "printing",
    no: "04",
    title: "3D 设计、3D 打印",
    date: "第 3–4 课",
    tags: ["建模", "打印"],
    body: `
从屏幕上的一坨数字，到手里能摸到的实物。

## 我用的软件
- soildworks
- deepseek

## 打印参数
- 层高：0.2 mm
- 填充：15%
- 支撑：需要

## 翻车记录
- 作品翘边了，原因是我自己建模时把模型弄太小了
- 作品没把我的细节都打印出来

`,
    images: [
      "images/04.1.jpg",
      "images/04.2.jpg"
    ]
  },

  {
    id: "solder",
    no: "05",
    title: "电子焊接",
    date: "第 5 课",
    tags: ["烙铁", "手抖"],
    body: `
第一次拿烙铁，手抖得像在拆炸弹。

## 我记住的几件事
- 烙铁温度 350 ℃ 左右：太低会虚焊，太高会烫坏焊盘。
- 先给焊盘和引脚分别上锡，再把它们靠在一起加热。
- 焊点应该是光滑的小山包，不是一坨球。

## 遇到的问题
- 小灯不亮
- 焊点太丑，接触不良
- 效率比较低
`,
    images: [
      "images/05.1.jpg|有两个小灯其实接触不良的",
      "images/05.2.jpg|焊点确实有点小丑"
    ]
  },

  {
    id: "mcu",
    no: "06",
    title: "嵌入式计算",
    date: "第 6 课",
    tags: ["单片机", "代码"],
    body: `
让一行代码去控制一个真实的灯泡，比想象中震撼。

## 我用的是什么板子
- stm32
- esp32

## 干的几件事
- 点亮一颗 LED
- 完成循迹小车
- 中期项目的追光云台

## 卡住最久的地方
在烧录完追光云台的代码后，它不按我想象的方式运行
`,
    images: ["images/06.1.jpg"]
  },

  {
    id: "midterm",
    no: "07",
    title: "中期创客项目",
    date: "第 7–8 课",
    tags: ["组队", "原型"],
    body: `
中期项目是我第一次把好几样技能拼在一起用。

## 队友
曹冲

## 队名
农业生产合作社

## 我们做的是什么
能够自动追踪光线的云台

## 我负责的部分
后期调试以及问题的查找

## 最大的困难
步进电机不按我们设想的方式运转

## 如果重做一次
我会先排查我材料和设备的可靠性，不让自己卡在材料质量问题上

##过程简述
起初，我们决定用步进电机来控制水平转动，用舵机来控制上下的转动，以追踪光源。当我们把3D打印的的底座拿到时发现底座跟步进电机不匹配且步进电机上的传动轮也取不下来，
于是我们就想着把步进电机倒过来用它屁股上的另一个转轴来控制水平转动，同时把控制左右转动的代码对换了一下。想法很美好，但是步进电机不知道什么原因始终不按代码运作，
我们排查了很多原因，依旧不起任何作用。最后我们放弃了用步进电机来控制左右，转而使用双舵机。这样之后，连我们的线路都简单了很多。最后，经过多轮调整，我们成功完成了
我们的作品。
`,
    images: [
      "images/07.1.jpg",
      "images/07.2.png",
      "images/07.3.png",
      "images/07.4.jpg",
      "images/07.5.jpg",
      "images/07.6.jpg"
    ]
  },

  {
    id: "pcb",
    no: "08",
    title: "PCB 设计",
    date: "第 9–10 课",
    tags: ["原理图", "打样"],
    body: `
从原理图到实物板子，中间隔着一整个下午的学习。

## 用到的工具
- 嘉立创EDA标准版

## 整个流程
- 画原理图 → 分配封装 → 布线 → 导出 Gerber → 打样 → 焊接 → 上电测试

## 学到的小技巧
- 电源线走宽一点
- 晶振下面不要走线
- 丝印标清楚，不然焊的时候会怀疑人生

## 成品
我把自己的头像转换成dxf格式，印在了我的板子上

`,
    images: [
      "images/08.1.jpg",
      "images/08.2.jpg"
    ]
  },

  {
    id: "design",
    no: "09",
    title: "设计思维",
    date: "第 11 课",
    tags: ["访谈", "原型"],
    body: `
设计思维让我先闭嘴，去听别人怎么说。

## 五个步骤
- 共情：去看真实的人怎么用东西
- 定义：把“我想要个更好的杯子”变成“谁在什么场景下被烫到手”
- 发散：先想 50 个烂点子
- 原型：用纸板做出来
- 测试：拿给别人用，然后闭嘴记录


`,
    images: []
  },

  {
    id: "final",
    no: "10",
    title: "期末创新项目",
    date: "第 12–16 课",
    tags: ["期末", "还在搞"],
    body: `


## 队名
就是干

## 队员
李熙喆，黎和金，胡林，王梓睿

## 项目名称
迷你真空干燥除湿机

## 个人贡献
- 统筹项目
- 完成任务分配
- 完成接线
- 完成零件建模

## 产品定义
VacDry（迷你真空除湿干燥机）是一台用于教学演示的小型半导体工艺原理样机。它以"芯片封装前必须除湿"这一真实工序为背景，把待干燥对象抽象为一块
湿海绵、把工业烘箱抽象为玻璃真空腔：真空泵将腔内空气与水汽一同抽出，DHT22 温湿度传感器实时读取腔内湿度，当湿度降至设定值（默认 35%）时，继
电器自动切断真空泵；湿度回潮时又自动补抽——构成"传感 → 判断 → 执行"的完整闭环控制。整机以 ESP32-S2 Mini 为控制核心，OLED 屏实时显示温湿度、
下降曲线与进度，串口同步输出数据，可在一台设备上同时讲清"真空除湿""低压加速蒸发""闭环控制"三个原理。

## 周六上午
起初我们比较迷茫，不知道做什么，后来我们看着耗材表，再结合AI的帮助敲定了我们的第一版计划——迷你真空镀膜机。

## 周六下午
当我们准备大展拳脚时，被告知大部分我们需要的材料已经没有了。当时，我们对这次考核还是有一点生气🤯，也有一点慌张，不知道接下来该做什么。于是，我们紧急修改我们的
方案，在现有材料的基础上转而去做一款迷你真空除湿干燥机。后来，项目稳步进行，我们各司其职，将样机做了出来。我们很幸运，第一次进行功能验证时就成功了。

## 周日上午
我们对我们的作品进行了一定美化——将杂乱的线分清楚，将所有元件有序安装在一块木板上。

## 硬件清单
- 12v电源适配器
- LM2596降压模块
- 面包板
- 木板
- 蜂鸣器
- 船型开关
- esp32 s2 mini
- OLED屏
- 继电器
- 真空泵
- 塑胶软管
- 玻璃瓶
- 温湿度传感器
- 3D打印件

## 核心代码

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
 
/* ---------- 引脚（ESP32-S2 Mini，改成你板上丝印的编号！） ---------- */
#define PIN_SDA     8    // OLED SDA（I2C 数据）
#define PIN_SCL     9    // OLED SCL（I2C 时钟）
#define PIN_RELAY   5    // 继电器 IN（控制真空泵）
#define PIN_BUZZER  6    // 有源蜂鸣器 +
#define PIN_BTN_A   7    // 按键 A：开始 / 停止
#define PIN_DHT     10   // DHT22 数据线（模块一般自带 10kΩ 上拉）
 
#define RELAY_ON    HIGH     // 继电器若是“低电平触发”，把 HIGH 改成 LOW
#define DHTTYPE     DHT22    // 用 DHT11 就把 DHT22 改成 DHT11
 
DHT dht(PIN_DHT, DHTTYPE);
 
/* ---------- 目标值（按你的机器调） ---------- */
#define RH_TARGET     35.0f   // 目标湿度 %：降到 35% 认为“已干燥”（可改 20~45）
#define RH_HYST       5.0f    // 回差：湿度回升超过 5% 就补抽
#define PUMP_TIMEOUT  120000UL// 抽 2 分钟还没达标就停（先检查密封）
 
Adafruit_SSD1306 display(128, 64, &Wire, -1);
 
enum { ST_IDLE, ST_PUMP, ST_HOLD };
int  state = ST_IDLE;
bool pumpOn = false;
float t = -999.0f, rh = -999.0f;
uint32_t tStart = 0, tRead = 0;
 
/* 蜂鸣器（非阻塞） */
int  beepsLeft = 0; bool beepOn = false; uint32_t tBeep = 0;
 
void setPump(bool on) { pumpOn = on; digitalWrite(PIN_RELAY, on ? RELAY_ON : !RELAY_ON); }
void beep(int n) { beepsLeft = n; }
 
void beepUpdate() {
  uint32_t now = millis();
  if (!beepsLeft) { digitalWrite(PIN_BUZZER, LOW); beepOn = false; return; }
  if (beepOn) {
    if (now - tBeep >= 120) { digitalWrite(PIN_BUZZER, LOW); beepOn = false; tBeep = now; beepsLeft--; }
  } else {
    if (now - tBeep >= 100) { digitalWrite(PIN_BUZZER, HIGH); beepOn = true; tBeep = now; }
  }
}
 
void readSensor() {
  float h = dht.readHumidity();
  float tmp = dht.readTemperature();
  if (!isnan(h))   rh = h;      // 读失败就保留上一次的值
  if (!isnan(tmp)) t = tmp;
}
 
void render(uint32_t now) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("VacDry");
  display.setCursor(66, 0);
  display.print("T:"); display.print(t, 1); display.print("C");
  display.setCursor(0, 16);
  display.print("RH: "); display.print(rh, 1); display.print("% -> ");
  display.print((int)RH_TARGET); display.print("%");
  display.setCursor(0, 32);
  display.print("STATE: ");
  if (state == ST_IDLE)       display.print("READY");
  else if (state == ST_PUMP)  display.print("PUMPING");
  else                        display.print("DRY OK");
  display.setCursor(0, 48);
  display.print(pumpOn ? "PUMP: ON" : "PUMP: OFF");
  if (state == ST_PUMP) {
    long remain = (PUMP_TIMEOUT - (now - tStart)) / 1000;
    if (remain < 0) remain = 0;
    display.setCursor(66, 48);
    display.print(remain); display.print("s");
  }
  display.display();
}
 
void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAY, OUTPUT); setPump(false);
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_BTN_A, INPUT_PULLUP);
  dht.begin();
  Wire.begin(PIN_SDA, PIN_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    // 屏没接好：连续短响报警
    while (1) { digitalWrite(PIN_BUZZER, HIGH); delay(100); digitalWrite(PIN_BUZZER, LOW); delay(200); }
  }
  display.setTextColor(SSD1306_WHITE);
  beep(1);
  Serial.println("VacDry ready");
}
 
void loop() {
  uint32_t now = millis();
 
  /* 每 2 秒读一次 DHT22 + 跑闭环 */
  if (now - tRead >= 2000) {
    tRead = now;
    readSensor();
    if (state == ST_PUMP) {
      if (rh >= 0 && rh <= RH_TARGET) {          // 达标 → 停泵保干
        setPump(false); state = ST_HOLD; beep(3);
        Serial.println("dry ok");
      } else if (now - tStart > PUMP_TIMEOUT) {  // 超时保护
        setPump(false); state = ST_HOLD; beep(5);
        Serial.println("timeout, check sealing");
      }
    } else if (state == ST_HOLD) {
      if (rh >= 0 && rh > RH_TARGET + RH_HYST) { // 漏气回潮 → 补抽
        setPump(true); tStart = now; state = ST_PUMP; beep(1);
      }
    }
  }
 
  /* 按键 A：开始 / 停止 */
  static bool lastBtn = HIGH;
  bool btn = digitalRead(PIN_BTN_A);
  if (lastBtn == HIGH && btn == LOW) {
    delay(20);
    if (digitalRead(PIN_BTN_A) == LOW) {
      if (state == ST_IDLE || state == ST_HOLD) {
        setPump(true); tStart = now; state = ST_PUMP; beep(1);
      } else {
        setPump(false); state = ST_IDLE; beep(2);
      }
    }
  }
  lastBtn = btn;
 
  render(now);
  beepUpdate();
  delay(50);
}

## 遇到的问题
- 很多3D打印件都用不了
- 海绵太湿了，传感器监测到的湿度一直下不来


## 个人思考
- 1. 设计的起点不是"想做什么"，而是"手里有什么"

一开始我们拿到的是"真空镀膜腔"的手册，思路很完整——真空泵、气压计、温湿度、OLED、继电器，闭环加检漏。可清点材料才发现，方案里最核心的两个传感器（BMP280 气压计、DS18B20 水温计）都不在。那一刻才明白：一份漂亮的设计，离开了它依赖的关键器件，就只是一页纸。

第一版"最简化"砍掉了所有传感器，改成"定时抽气"——机器能转，但它是开环的：泵只知道"抽 90 秒"，不知道"抽到位没有"。这让我真正理解了"闭环"的分量：没有传感器当眼睛，就没有闭环当判断，控制器再聪明也是盲人摸象。

- 2. 与其硬凑，不如推翻重做

硬做一个没有传感器的泵，只能展示"会抽气"，讲不出"半导体工艺"的门道。所以我们推翻了整个方案，重新问一句：手里真正能用的，是真空泵和 DHT22 温湿度传感器——这两个能做什么？

答案是：把"真空沸腾（镀膜）"换成"真空除湿（封装干燥）"。真空泵抽水汽，DHT22 看湿度；一个传感器测出温度 + 湿度两个量，正好顶上"传感器/执行器联动"的要求，还做出了真闭环——湿度降到 35% 自动停泵、回潮自动补抽。换一个思路，缺失的材料不再是短板，反而逼出了更合适的选题。

- 3. 设计是在一次次"细节修正"里磨出来的

后半程几乎每一轮都在改细节：板子是 ESP32-S2 Mini 不是 C3；没有扩展板；没有按键、改用两个船型开关；没有 5V 充电器、改用 12V + LM2596 降压；瓶口是 47/52mm 不是 51mm……这些看似琐碎，其实每条都直接决定"能不能装上、会不会烧"。真正卡住你的从来不是大方向，而是一个引脚号、一个供电电压、一个 0.5mm 的尺寸公差。

- 4. 工程不止"能用"，还要"能看"

功能跑通之后，我们又花力气在"逼格"上：OLED 画湿度下降曲线、进度条、干燥完成报告、串口导出数据、一体化外壳和面板。回头看这不是锦上添花——答辩时评委看到的是"一台像成品、有数据、有曲线的仪器"，而不是一摊裸露的线。呈现本身，就是工程能力的一部分。
`,
    images: [
      "images/10.1.jpg|小组合照",
      "images/10.2.jpg|功能试验品",
      "images/10.3.jpg|打印机出错",
      "images/10.4.jpg|代码错误",
      "images/10.5.jpg",
      "images/10.6.jpg|最终作品"
    ],
    // ↓ 视频：把 mp4 放进 videos 文件夹后，按下面格式写（可以放好几个）
    // videos: ["videos/final-1.mp4 | 期末项目演示", "videos/final-2.mp4 | 上电测试"]
    videos: [
      "videos/4.mp4|钻孔",
      "videos/1.mp4",
      "videos/2.mp4",
      "videos/3.mp4|最终成品"
    ]
  }
];
