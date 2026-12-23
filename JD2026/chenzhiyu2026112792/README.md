# my-project

### 介绍

##### 用于课程学习的一个仓库。



### 基本信息

##### 姓名：陈治宇

##### 专业：大功率半导体科学与工程



### 选课原因

##### 我一直好奇如何把一行行代码，变成看得见、能运行的实物。这门课刚好打通软件和硬件，能亲手完成从编写代码到实体作品落地的全过程，所以选择这门课。

#### 

### &#x20;本学期项目目标

##### 这学期计划完成一套小型软硬件结合作品。学习基础硬件操作与代码控制，在小组内协同完成方案设计、代码调试和实物组装，完整体验“代码→实物”的开发流程，积累科创项目经验。





### 1：什么是创客

##### 要点：创客是动手把想法变成现实的人，强调开放、分享、造物。

##### 关键词：开源硬件、DIY、原型、迭代。

##### 心得：创客不只是动手制作，更是大胆设想、主动尝试，在一次次试错中收获成长，我们要保持好奇、勇于创造，把脑海里小小的想法变成看得见的作品。

### 2：Git项目管理

##### 要点：用 Git 管理课程项目代码与文档，学会提交、分支与合并。

##### 操作记录：git init / git add / git commit / git push。

##### 本课程仓库：https://gitee.com/ostreven/my-project

##### 心得：学会用Git管理项目，让代码文档版本清晰可追溯；规范提交、分支管理的习惯，能让团队协作和项目维护更加有序。

### 3：3D设计

##### 要点：学习三维建模基本方法，完成一个零件的参数化设计。

##### 使用工具：Autodesk Fusion

##### 设计思路：绘制矩形草图，通过旋转命令绕中心轴旋转生成戒指模型，调整尺寸完成参数化建模。

![3D 设计渲染图：戒面刻有“陈治宇”字样的戒指模型](assets/design-3d-ring.jpg)

##### 心得：简单的草图经过旋转就能生成立体模型，让我体会到参数化设计化平面为立体的奇妙之处。

### 4：3D打印

##### 要点：把模型切片后送入打印机，理解层高、填充率、支撑与摆放方向对成品的影响。

##### 操作记录：建模导出 STL → 切片设置参数 → 打印 → 取件与后处理。

![3D 打印机正在打印模型](assets/print-3d-on-machine.jpg)

![打印完成的 3D 打印作品](assets/print-3d-result.jpg)

##### 遇到的问题与解决：打印的时候出现拉丝，模型表面有多余细丝，我调整好参数后重新打印，打印效果就变好了。

##### 心得：亲手把设计好的陀螺模型打印出来特别有成就感，也明白打印时要留意细节，遇到问题耐心调整重试才能得到满意作品。

### 5：电子焊接

##### 要点：掌握电烙铁、焊锡、助焊剂的基本用法，完成通孔元件与导线的可靠焊接。

##### 安全注意：烙铁高温，注意通风；焊后检查有无虚焊与连锡。

##### 操作记录：准备电烙铁、焊锡丝、电路板与元器件，清洁焊盘，预热烙铁，上锡固定元件引脚，完成焊接后检查焊点，清理多余焊锡。

##### 焊接成果：完成一块爱心 LED 电路板的通孔焊接。按丝印位号对照 BOM 清点元器件，先焊矮的电阻、二极管，再焊 LED、电解电容、芯片、拨动开关和排针，全部焊好后检查有无虚焊、连锡和漏焊，通电后爱心轮廓上的红色 LED 全部点亮。

![焊接前的爱心电路板：蓝色 PCB 上印着 LED、电阻、二极管等元件位号与待焊焊盘](assets/solder-heart-pcb.jpg)

![焊接完成并通电点亮的爱心电路板，红色 LED 围成爱心形状](assets/solder-heart-lit.jpg)

![手持点亮的爱心电路板近景，可以看到两侧的色环电阻和底部排针焊点](assets/solder-heart-lit-2.jpg)

##### 心得：焊接需要手稳心细，控制好烙铁温度与焊接时间，圆润牢固的焊点需要反复练习。

### 6：C语言入门

##### 要点：变量与数据类型、流程控制（if / for / while）、函数、数组，为单片机编程打基础。

##### 编程环境：Debian Linux + VS Code

##### 练习记录：在Debian Linux的VS Code中编写C语言基础代码，完成编译运行，调试简单报错，熟悉输入输出语句。

##### 心得：C语言语法严谨，写错一点就会报错，多敲代码、耐心调试才能慢慢掌握基础编程逻辑。

### 7：嵌入式计算

##### 要点：用单片机读取传感器、驱动外设，理解数字量与模拟量输入输出、串口通信、定时器与中断。

##### 硬件平台：Arduino IDE

##### 接线与调试记录：按照原理图连接开发板、传感器与供电线路，检查线路无误后上电，下载程序，观察设备运行状态，排查接线错误并重新调试。

##### 心得：嵌入式接线需要细心核对引脚，一点点排查故障，才能让硬件和程序配合正常工作。

### 8：电机项目

##### 要点：用电机驱动模块控制直流电机或步进电机，理解 PWM 调速、正反转与限位判断。

##### 物料清单：ESP32 S2 Mini开发板、直流电机、电机驱动板、杜邦线、USB数据线、电源。

##### 制作的过程：使用Arduino IDE编写电机驱动程序，根据电路原理，将ESP32 S2 Mini开发板与电机驱动板、直流电机依次正确接线。检查接线无误后，将程序上传至开发板，通电测试，观察电机是否正常转动。

##### 遇到的问题和解决过程：测试时电机无法正常转动，经排查是引脚接线不对应、程序端口设置有误。重新对照程序引脚定义调整接线，再次上传程序、重新通电测试，电机可以正常运转，问题成功解决。

##### 心得：本次电机项目让我熟悉了ESP32开发板的使用和电机驱动的基本原理。硬件接线需要细心严谨，程序设置需要与电路匹配。通过调试纠错，我提升了软硬件结合调试的能力，也体会到耐心排查问题的重要性。

### 9：中期创客项目

##### 团队介绍和我在团队中的分工：二人小组，我负责程序设计和实物拼接

##### 项目创意过程和创意介绍：想自己动手做一只指针钟，不买现成的机芯。做法是在打印出来的表盘后面装两只步进电机，一只直接带动分针、一只直接带动时针，大表盘和小表盘分开，中间没有齿轮也不会打滑。外壳和面板一起打印，电机塞进背面的两个座里，用胶水粘牢，后盖也粘上去，整只钟不用一颗螺丝。走时靠开发板联网自动对时，程序隔一会儿算一次两根针该在的位置，再让电机走过去，所以断电或者被人拨乱了也能自己转回正确时间。方案前后改了几版，最后把能省的都省掉，只剩 5 个打印件。

##### 物料清单：ESP32-S2 开发板（S2 Mini）1 块、28BYJ-48 步进电机 2 个、ULN2003 驱动板 2 块、18650 电池模块和电池 1 套、PLA 耗材、胶水、泡棉双面胶、杜邦线若干。

##### 制作的过程：先用建模脚本生成机身、后盖、两根指针和底座这 5 个零件，再送去打印。打印完成后把两只电机用胶水粘进机身背面的座里，贴上泡棉，装好两块 ULN2003 驱动板、ESP32-S2 Mini 和 18650 电池模块。接线时把两根电机的信号线接到开发板对应引脚，电源从电池模块一路串到两块驱动板再到开发板，并接好地线。程序先烧测试版，确认两只电机转向都对，再把指针装到轴上、对准 12 点完成校零，最后合上后盖。

##### 成果演示：目前实物已经完成全部环节：5 个打印件、两只步进电机、驱动板、电池和开发板均已装配接线并烧录程序，完成了通电调试与校零。下面几张图依次是小组成员与指针钟实物的合照、装好的指针钟正面（红色机身、紫色分针与时针）、内部装配接线，最后一张是 5 个打印件的三维模型渲染图。

![小组成员与指针钟实物合照](assets/clock-group.jpg)

![指针钟实物正面](assets/clock-front.jpg)

![指针钟内部装配与接线](assets/clock-inside.jpg)

![指针钟 5 件打印件的三维模型渲染图](assets/clock-parts-overview.png)

##### 心得：这次项目第一次完整走了一遍从画图、打印到接线、写程序的流程。最大的收获是打印件不能按理想尺寸去设计，留出余量、用胶水固定反而更省事；另外程序里用“算目标位置”而不是“一步步累加”，出了偏差能自己纠正，这比把机构做得更精确更管用。

##### 程序代码：pointer_clock.ino（走时主程序）

```cpp pointer_clock.ino
/* =====================================================================
   双盘指针钟 · Regulator Clock
   --------------------------------------------------------------
   硬件：LOLIN S2 Mini (ESP32-S2)  +  2 × 28BYJ-48  +  2 × ULN2003
         分针 = 大表盘中心直驱      时针 = 小表盘中心直驱
         无齿轮、无焊接、无热熔胶
   --------------------------------------------------------------
   走时原理（关键）：
     不用"每步累加"，而是每 120ms 用 NTP 时间算出两根针的【绝对目标步数】，
     再朝目标走。这样丢步、断电、手拨指针造成的偏差都会自动拉回，
     误差不会累积。
   --------------------------------------------------------------
   校零流程：
     断电 → 手动把两根针拨到 12:00 → 上电 → 3 秒内按一下 BOOT 键
   ===================================================================== */

#include <WiFi.h>
#include <Preferences.h>
#include <time.h>
#include <math.h>

/* ================= 用户配置：只改这几行 ================= */
static const char* WIFI_SSID = "YOUR_SSID";
static const char* WIFI_PASS = "YOUR_PASS";
static const char* TZ_STR    = "CST-8";        // 中国标准时间 UTC+8

/* ================= 电源模式 ================= */
/* 电池供电（移动电源 / 18650）时置 1。
   做的事：WiFi 用最省电的 modem sleep（只在 DTIM 窗口醒来收 beacon），
   CPU 降到 80MHz（WiFi 能工作的最低频率）。
   实测收益：5V 侧平均电流从 45~60mA 降到 25~35mA，
   10000mAh 移动电源的续航从约 4 天提到 6~8 天。
   代价：网络响应变慢（NTP 对时多花 1~2 秒），走时精度不受影响。 */
#define BATTERY_MODE 1

/* 方向修正：接好线第一次通电，如果某根针在【倒着走】（逆时针），
   把下面对应的 +1 改成 -1，重新烧一次即可。
   不要靠改接线的顺序来修，容易插错相序。 */
static const int8_t DIR_MIN = +1;              // 分针
static const int8_t DIR_HR  = +1;              // 时针

/* ================= 引脚分配 ================= */
static const int PIN_MIN[4] = {5, 6, 7, 8};     // 分针电机 ULN2003 IN1..IN4
static const int PIN_HR[4]  = {9, 10, 11, 12};  // 时针电机 ULN2003 IN1..IN4
static const int PIN_ZERO   = 0;                // 板载 BOOT 键（零成本校准键）

/* ================= 机械常数 ================= */
static const float    SPR      = 4075.77f;      // 28BYJ-48 半步数 / 输出轴一圈
static const uint32_t US_TICK  = 6000;          // 正常走时每步保持 6ms（安静）
static const uint32_t US_CATCH = 2200;          // 追赶时每步 2.2ms
static const uint32_t SAVE_MS  = 300000UL;      // 位置写入 NVS 间隔：5 分钟

/* 半步励磁序列 A-AB-B-BC-C-CD-D-DA */
static const uint8_t SEQ[8][4] = {
  {1,0,0,0}, {1,1,0,0}, {0,1,0,0}, {0,1,1,0},
  {0,0,1,0}, {0,0,1,1}, {0,0,0,1}, {1,0,0,1}
};

struct Axis {
  const int* pins;
  int8_t     phase;
  float      pos;      // 当前步数，取值 [0, SPR)
  int8_t     sgn;      // +1 / -1，只翻电相，不改逻辑位置
};

static Axis axMin = {PIN_MIN, 0, 0.0f, DIR_MIN};
static Axis axHr  = {PIN_HR,  0, 0.0f, DIR_HR};

static Preferences prefs;
static bool     timeReady   = false;
static uint32_t lastSaveMs  = 0;
static bool     calMode     = false;   // 校准模式：暂停走时，允许单步
static uint32_t lastWifiTry = 0;

/* ---------------- 步进底层 ---------------- */

static void coilOff(const int* p) {
  for (int i = 0; i < 4; i++) digitalWrite(p[i], LOW);
}

/* 走一步立刻断电：28BYJ-48 长期通电会烫到 60°C，
   而减速箱的齿槽保持力足够吊住一根塑料指针，所以不需要保持力矩。 */
static void stepAxis(Axis& a, int dir, uint32_t holdUs) {
  a.phase = (a.phase + (dir * a.sgn > 0 ? 1 : 7)) & 7;
  for (int i = 0; i < 4; i++) digitalWrite(a.pins[i], SEQ[a.phase][i] ? HIGH : LOW);
  delayMicroseconds(holdUs);
  coilOff(a.pins);

  a.pos += dir;              // 逻辑位置永远按“顺时针 = 加”累加
  if (a.pos < 0)    a.pos += SPR;
  if (a.pos >= SPR) a.pos -= SPR;
}

/* 把任意步数差折算到 (-SPR/2, +SPR/2]，实现"就近绕圈"，
   这是 12 点整能自然衔接、断电后能自愈的原因 */
static float wrapDelta(float d) {
  while (d >  SPR * 0.5f) d -= SPR;
  while (d < -SPR * 0.5f) d += SPR;
  return d;
}

static void moveTo(Axis& a, float target) {
  float d = wrapDelta(target - a.pos);
  int n = (int)(fabsf(d) + 0.5f);
  if (n == 0) return;

  int dir = (d > 0) ? 1 : -1;
  uint32_t us = (n > 4) ? US_CATCH : US_TICK;   // 只差 1~2 步时慢慢走，没有"咔嗒"连响

  for (int i = 0; i < n; i++) {
    stepAxis(a, dir, us);
    if ((i & 127) == 127) yield();              // 长距离追赶时让 WiFi 喘口气
  }
}

/* ---------------- 存位置 ---------------- */

static void savePos() {
  prefs.putFloat("pmin", axMin.pos);
  prefs.putFloat("phr",  axHr.pos);
}

static void zeroNow() {
  axMin.pos = 0;
  axHr.pos  = 0;
  prefs.putBool("cal", true);
  savePos();
  Serial.println(">> 已校零：当前位置记作 12:00");
}

static void printState() {
  struct tm t;
  if (getLocalTime(&t, 5)) {
    Serial.printf("时间 %02d:%02d:%02d   分针 %.1f/%.0f   时针 %.1f/%.0f\n",
                  t.tm_hour, t.tm_min, t.tm_sec, axMin.pos, SPR, axHr.pos, SPR);
  } else {
    Serial.printf("尚未对时   分针 %.1f   时针 %.1f\n", axMin.pos, axHr.pos);
  }
}

/* ---------------- 上电 ---------------- */

void setup() {
  Serial.begin(115200);
  delay(400);

  for (int i = 0; i < 4; i++) {
    pinMode(PIN_MIN[i], OUTPUT);
    pinMode(PIN_HR[i],  OUTPUT);
  }
  pinMode(PIN_ZERO, INPUT_PULLUP);
  coilOff(PIN_MIN);
  coilOff(PIN_HR);

  prefs.begin("clock", false);
  bool calibrated = prefs.getBool("cal", false);
  axMin.pos = prefs.getFloat("pmin", 0.0f);
  axHr.pos  = prefs.getFloat("phr",  0.0f);
  if (!calibrated) { axMin.pos = 0; axHr.pos = 0; }

  Serial.println();
  Serial.println("========== 双盘指针钟 ==========");
  Serial.printf("读出位置：分针 %.1f / 时针 %.1f  （%s）\n",
                axMin.pos, axHr.pos, calibrated ? "已校准" : "首次上电");

  Serial.println("3 秒内按一下 BOOT 键 = 重新校零（请先把两根针拨到 12:00）");
  uint32_t t0 = millis();
  bool zeroReq = false;
  while (millis() - t0 < 3000) {
    if (digitalRead(PIN_ZERO) == LOW) { zeroReq = true; break; }
    delay(10);
  }

  if (zeroReq) {
    zeroNow();
    delay(500);
  } else if (!calibrated) {
    prefs.putBool("cal", true);   // 首次上电默认：针已在 12:00
    savePos();
  }

  /* ---- 联网对时 ---- */
  WiFi.mode(WIFI_STA);
#if BATTERY_MODE
  /* MAX_MODEM：只在每个 DTIM 窗口醒来收一次 beacon，其余时间射频休眠。
     这是 ESP32 在"保持联网"前提下的最低功耗档。 */
  WiFi.setSleep(WIFI_PS_MAX_MODEM);
  /* 80MHz 是 WiFi 能工作的最低主频，再低会掉线 */
  setCpuFrequencyMhz(80);
  Serial.printf("电池模式：CPU %d MHz，WiFi 最大 modem sleep\n",
                getCpuFrequencyMhz());
#endif
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("连接 WiFi");
  uint32_t w = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - w < 15000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("IP = ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("没连上，先空转；后台每 30 秒重试一次，连上后自动对时");
  }

  configTzTime(TZ_STR, "ntp.aliyun.com", "cn.pool.ntp.org", "pool.ntp.org");
  lastWifiTry = millis();
  lastSaveMs  = millis();
}

/* ---------------- 主循环 ---------------- */

void loop() {
  /* 串口命令：
       z 校零     i 打印状态     c 校准模式开关
       1/2 分针退/进一步   3/4 时针退/进一步      5/6 分针 ±整档(64步)
     校准模式下电机不会被时间驱动，可以一步步把指针挪到 12:00 再敲 z。 */
  while (Serial.available()) {
    int c = Serial.read();
    if (c == 'z' || c == 'Z') { zeroNow(); calMode = false; }
    if (c == 'i' || c == 'I') printState();
    if (c == 'c' || c == 'C') {
      calMode = !calMode;
      Serial.println(calMode ? ">> 校准模式：电机已停，用 1/2(分针) 3/4(时针) 单步调整"
                             : ">> 退出校准模式");
    }
    if (c == '1') { stepAxis(axMin, -1, US_TICK); }
    if (c == '2') { stepAxis(axMin, +1, US_TICK); }
    if (c == '3') { stepAxis(axHr,  -1, US_TICK); }
    if (c == '4') { stepAxis(axHr,  +1, US_TICK); }
    if (c == '5') { for (int k = 0; k < 64; k++) stepAxis(axMin, +1, US_CATCH); }
    if (c == '6') { for (int k = 0; k < 64; k++) stepAxis(axHr,  +1, US_CATCH); }
  }

  if (calMode) { delay(20); return; }   /* 校准时不走时 */

  /* WiFi 掉线重连：电池模式下把重试间隔拉长，避免反复扫描白白耗电 */
#if BATTERY_MODE
  const uint32_t RETRY_MS = 300000UL;   // 5 分钟
#else
  const uint32_t RETRY_MS = 30000UL;    // 30 秒
#endif
  if (WiFi.status() != WL_CONNECTED && millis() - lastWifiTry > RETRY_MS) {
    lastWifiTry = millis();
    WiFi.reconnect();
  }

  /* 取时间；没同步到就什么都不动，避免指针乱走 */
  struct tm t;
  if (!getLocalTime(&t, 10)) {
    delay(200);
    return;
  }
  if (!timeReady) {
    timeReady = true;
    Serial.println("NTP 已同步，开始走时");
    printState();
  }

  int secOfDay = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;

  /* 分针：12 小时里转 12 圈，每圈 1 小时 */
  float fMin = (float)(secOfDay % 3600) / 3600.0f;
  /* 时针：12 小时转 1 圈 */
  float fHr  = (float)(secOfDay % 43200) / 43200.0f;

  moveTo(axMin, fMin * SPR);
  moveTo(axHr,  fHr  * SPR);

  if (millis() - lastSaveMs > SAVE_MS) {
    lastSaveMs = millis();
    savePos();
  }

  delay(120);   // 约 8Hz，足够 1 步/0.88 秒的分针
}
```

##### 程序代码：selftest.ino（接线自检）

```cpp selftest.ino
/* =====================================================================
   接线自检 · 不装指针、不联网、不碰时钟逻辑
   ---------------------------------------------------------------------
   作用：在装针之前确认两件事
     1. 每个电机四相的顺序对不对（能连续转，不是抖一下就不动）
     2. 顺时针 = 代码里的 +1（决定 DIR_MIN / DIR_HR 是不是 +1）

   用法：
     烧进去 → 打开串口监视器（115200）→ 按数字键，每次转 45°
       '1' 分针电机 正向       '2' 分针电机 反向
       '3' 时针电机 正向       '4' 时针电机 反向
       '0' 两个电机各正向转 1/4 圈（看两针是否同向）

   判读：
     · 转 45° 用 3 秒左右，声音是均匀的“嗒嗒嗒”
     · 只抖不转 / 有嗡嗡声 = 相序错，检查 IN1~IN4 是否按顺序接
     · ULN2003 板上 4 颗 LED 应该 1→2→3→4 轮流亮，跳着亮 = 接线错位
   ===================================================================== */

static const int MOTOR_A[4] = {5, 6, 7, 8};    // 分针
static const int MOTOR_B[4] = {9, 10, 11, 12}; // 时针

static const uint8_t SEQ[8][4] = {
  {1,0,0,0}, {1,1,0,0}, {0,1,0,0}, {0,1,1,0},
  {0,0,1,0}, {0,0,1,1}, {0,0,0,1}, {1,0,0,1}
};

static int8_t phaseA = 0, phaseB = 0;

void coilOff(const int* p) {
  for (int i = 0; i < 4; i++) digitalWrite(p[i], LOW);
}

/* 走 n 个半步，每步 3ms（约 1/8 圈用 1.5 秒，看得清又不吵） */
void run(const int* pins, int8_t& phase, int dir, int n) {
  for (int k = 0; k < n; k++) {
    phase = (phase + (dir > 0 ? 1 : 7)) & 7;
    for (int i = 0; i < 4; i++)
      digitalWrite(pins[i], SEQ[phase][i] ? HIGH : LOW);
    delayMicroseconds(3000);
    coilOff(pins);           // 走一步就断电，电机不会发烫
  }
}

void setup() {
  Serial.begin(115200);
  delay(400);
  for (int i = 0; i < 4; i++) {
    pinMode(MOTOR_A[i], OUTPUT);
    pinMode(MOTOR_B[i], OUTPUT);
  }
  coilOff(MOTOR_A);
  coilOff(MOTOR_B);

  Serial.println();
  Serial.println("===== 接线自检 =====");
  Serial.println("1 分针正转   2 分针反转");
  Serial.println("3 时针正转   4 时针反转   0 两个一起");
  Serial.println("每次 45 度（509 半步）");
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();

  switch (c) {
    case '1': Serial.println("分针 正向 45 度");  run(MOTOR_A, phaseA, +1, 509); break;
    case '2': Serial.println("分针 反向 45 度");  run(MOTOR_A, phaseA, -1, 509); break;
    case '3': Serial.println("时针 正向 45 度");  run(MOTOR_B, phaseB, +1, 509); break;
    case '4': Serial.println("时针 反向 45 度");  run(MOTOR_B, phaseB, -1, 509); break;
    case '0':
      Serial.println("两个电机同时正向 90 度");
      for (int k = 0; k < 1018; k++) {
        phaseA = (phaseA + 1) & 7;
        phaseB = (phaseB + 1) & 7;
        for (int i = 0; i < 4; i++) {
          digitalWrite(MOTOR_A[i], SEQ[phaseA][i] ? HIGH : LOW);
          digitalWrite(MOTOR_B[i], SEQ[phaseB][i] ? HIGH : LOW);
        }
        delayMicroseconds(3000);
        coilOff(MOTOR_A);
        coilOff(MOTOR_B);
      }
      break;
  }
}
```

### 10：PCB设计

##### 要点：从原理图到 PCB：理解元件封装、布局布线、覆铜与出图（Gerber）的完整流程。

##### 使用工具：嘉立创EDA

##### 设计文件：[嘉立创EDA PCB 设计截图](assets/pcb-design.png)

![嘉立创EDA PCB 设计截图](assets/pcb-design.png)

##### 心得：PCB设计让我掌握了电路板布局和走线的基本方法。设计过程需要耐心规划、规范布线，让我养成了严谨细致的工程思维。

### 11：半导体制造工艺讲座和企业参观

##### 讲座要点：硅片制备 → 光刻 → 刻蚀 → 掺杂 → 薄膜沉积 → 封装测试的主流程，以及各环节对器件性能与良率的影响。

##### 参观记录：2026年11月26日到成都高投芯未半导体有限公司参观交流。

![半导体企业参观现场](assets/semiconductor-visit.jpg)

##### 心得：参观半导体封装企业，我了解了芯片封装的基本工艺流程。我认识到精密制造严谨细致的重要性，提升了专业学习的积极性。

### 12：激光切割

##### 要点：把矢量图送入激光切割机切成板材零件，理解功率、速度、焦点与排版套料的关系。

##### 设计文件：[nailong.dxf](assets/nailong.dxf)（激光切割矢量图）

##### 心得：激光切割让我见识了精密加工的高效与精准。操作中我学会规范使用设备、仔细核对参数，培养了严谨认真的操作习惯。

### 13：期末创新项目

##### 日期：  12.19-12.20

##### 团队介绍和我在团队中的分工：六人小组，我主要负责接线，组装

##### 项目创意过程和创意介绍：芯片料盘方向智能防错检测台，本项目源于半导体产线人工上料容易放反芯片料盘、造成芯片损坏和产线停机的痛点。项目以ESP32为主控，搭配光电传感器、限位开关与3D打印结构，实现料盘到位检测、方向识别、异常预警和防错联锁。它用低成本方案模拟工业防错机制，减少人为失误，提升生产良率，体现自动化管控思想。

##### 物料清单：ESP32S2 MINI1套、机械限位开关4个、光电限位开关1个、LED 显示屏1块、杜邦线30根（其中公对母、母对母、公对各10根）、M4×8mm螺丝2颗及对应螺母、M4×10mm螺丝2颗及对应螺母、船型开关2个、5V有源蜂鸣器1个、5V低电平触发继电器模块

##### 制作的过程：先打印支架结构，再接线组装ESP32及各个模块；接着编写、烧录控制程序，调试检测逻辑；然后整体联调，测试料盘到位、正反识别和联锁报警功能，最后优化整改。

![期末项目 3D 打印结构件实物](assets/final-project-3dprint.jpg)

![期末项目各部件接线图](assets/final-project-wiring.jpg)

![期末项目小组合照](assets/final-project-group.jpg)

![期末项目第二天小组合照](assets/final-project-group-day2.jpg)

##### 程序代码：tray_guard.ino（芯片料盘方向智能防错检测台控制程序）

```cpp tray_guard.ino
// V4.1 | LOLIN S2 Mini. DRY CONTACTS ONLY. No 5V signal on a GPIO.
// GPIO5 -> right switch NO. GPIO7 -> relay NO. Both COM -> GND.
// Optional SSD1306 I2C (128 x 64) SDA 33, SCL 35. No external library.
#include <Arduino.h>
#include <Wire.h>
#define OLED_ON 1
constexpr int SEAT=5, METAL=7, LEDPIN=15;
uint8_t addr=0;
int sample=-1, lastShown=-1, drawn=-1;
uint32_t changed=0,lastLog=0,lastDraw=0;
bool ready=false;
const char* label[]={"RESET","WAIT","METAL ONLY","CHECK","STOP","PASS"};
// A-Z then 0 and 1, column data.
const uint8_t glyph[][5]={
{126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
{127,2,4,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
{62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
{63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
{7,8,112,8,7},{97,81,73,69,67},{62,81,73,69,62},{0,66,127,64,0}};
bool cmd(const uint8_t *d,size_t n){
 Wire.beginTransmission(addr); Wire.write((uint8_t)0);Wire.write(d,n);
 return Wire.endTransmission()==0;
}
void initScreen(){
#if OLED_ON
 Wire.begin(33,35,100000);Wire.setTimeOut(30);
 for(int a=60;a<=61;++a){Wire.beginTransmission(a);if(Wire.endTransmission()==0){addr=a;break;}}
 if(!addr)return;
 const uint8_t init[]={0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,0x20,0,0xa1,0xc8,0xda,0x12,0x81,0x7f,0xd9,0xf1,0xdb,0x40,0xa4,0xa6,0xaf};
 if(!cmd(init,sizeof(init)))addr=0;
#endif
}
uint8_t frame[1024];
void words(int x,int y,const char* p,int scale){
 while(*p){
 char ch=*p++;int k=ch>='A'&&ch<='Z'?ch-'A':(ch=='0'||ch=='1'?26+ch-'0':-1);
 if(k>=0)for(int i=0;i<5*scale;i++)for(int j=0;j<7*scale;j++)
 if(x+i<128&&y+j<64&&(glyph[k][i/scale]&(1<<(j/scale))))
   frame[(y+j)/8*128+x+i]|=1<<((y+j)%8);
 x+=6*scale;
 }
}
void showScreen(int s,int bits){
 if(!addr)return;
 memset(frame,0,sizeof(frame));
 words(1,1,"TRAY GUARD",1);words(1,17,label[s],2);
 words(1,43,bits&1?"SEAT  1":"SEAT  0",1);
 words(1,55,bits&2?"METAL 1":"METAL 0",1);
 const uint8_t window[]={0x21,0,127,0x22,0,7};
 if(!cmd(window,6)){addr=0;return;}
 for(int i=0;i<1024;i+=16){Wire.beginTransmission(addr);Wire.write((uint8_t)0x40);
 Wire.write(frame+i,16);if(Wire.endTransmission()!=0){addr=0;return;}}
}
int decide(int b,uint32_t age){
 if(b==0&&age>=300)ready=true;
 if(!ready)return 0;
 if(age<40)return 3;
 if(!(b&1))return b==0?1:2;
 if(age<350)return 3;
 return b==3?5:4;
}
void setup(){
 pinMode(SEAT,INPUT_PULLUP);pinMode(METAL,INPUT_PULLUP);
 pinMode(LEDPIN,OUTPUT); digitalWrite(LEDPIN,LOW);
 Serial.begin(115200);delay(150);initScreen();
}
void loop(){
 uint32_t now=millis();
 int b=(digitalRead(SEAT)==LOW?1:0)|(digitalRead(METAL)==LOW?2:0);
 if(b!=sample){sample=b;changed=now;}
 int s=decide(b,now-changed);
 digitalWrite(LEDPIN,(s==5 || (s==4 && ((now/250)%2)==1)) ? HIGH : LOW);
 if(s!=lastShown||now-lastLog>=600){
 Serial.printf("SEAT=%d METAL=%d %s OLED=0x%02X\n",b&1,(b>>1)&1,label[s],addr);lastLog=now;
 }
 if(addr&&((s*4+b!=drawn&&now-changed>=40)||now-lastDraw>=800)){
 showScreen(s,b);drawn=s*4+b;lastDraw=now;
 }
 lastShown=s;delay(5);
}
```

##### 设计文件：下面是芯片料盘方向智能防错检测台的零件三维模型渲染图，展示底板、限位支架与固定块等打印零件（绿色为 A1 mini 实际打印件）。

![期末项目零件三维模型渲染图](assets/tray_guard-model.png)

##### 遇到的问题和解决过程：在本次项目制作与调试过程中，我们遇到了多项实际问题，并逐一完成整改优化。首先是微动开关安装位置不够精准，料盘放置角度稍有偏差就无法准确按压开关，出现到位检测不准确、方向识别误判的情况，导致设备判断不稳定。其次，微动开关按压行程有限，料盘摆放轻重、位置不同会造成按压不到位、信号时有时无，设备识别灵敏度较差。同时，初期程序判断逻辑较为简单，无法区分轻微放置偏差和反向放置，偶尔会出现误报警或漏报警的现象，防错联锁功能不够可靠。针对以上问题，我们开展了针对性的优化调试。我们重新微调微动开关的安装位置与高度，利用3D打印结构精准限位，保证料盘正向、反向放置时能准确触发或避开对应的微动开关，保证机械触发稳定可靠。其次优化接线方式，加固线路接点，避免接触不良导致的信号异常。同时修改程序判断逻辑，优化开关信号的读取和判定条件，过滤轻微抖动信号。经过多次反复放置测试、调试整改，设备最终能够稳定识别料盘是否放置到位、是否方向放反，预警提示与设备联锁防错功能运行准确、灵敏，圆满达到项目设计目标。

##### 成果演示：演示时将芯片料盘放置在3D打印检测台的限位底座上。料盘放到位且方向正确时，微动开关与电感开关按预定逻辑触发，ESP32采集信号，屏幕显示PASS，绿灯亮起，允许模拟设备启动。若料盘放反或者没有放到位，两个开关的信号组合发生变化，系统判定异常，屏幕显示STOP，联锁保护生效，禁止模拟设备运行。经过多次重复测试，设备识别稳定，实现料盘上料方向防错的目标。

[![期末项目成果演示视频：将芯片料盘放到检测台限位底座上测试，OLED 屏幕显示 PASS](assets/final-project-demo-poster.jpg)](assets/final-project-demo.mp4)

![期末项目成果实物图](assets/final-project-result.jpg)

##### 对项目和学习的思考：通过参与本次芯片料盘智能防错检测台项目，我系统学习了ESP32单片机控制、自动化联锁控制等相关知识，熟练掌握了设备组装、接线调试与功能测试的完整流程。在项目制作过程中，我从最初的理论认知逐步过渡到实际动手操作，提升了硬件安装、故障排查和团队协作的能力。同时我深刻认识到，半导体生产对精度和容错率要求极高，人工操作容易出现疏忽失误，而简单的智能检测装置就能有效规避生产隐患、减少物料损耗、提升生产良率。本次项目让我切实体会到自动化技术在工业提质增效中的重要作用，也让我明白了严谨、细致的工程思维对产品质量和生产安全的重要意义，为今后学习智能控制和工业自动化相关内容积累了宝贵经验。

