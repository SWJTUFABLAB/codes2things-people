// LOLIN S2 Mini / Arduino-ESP32 3.x
//
// 本版改动（在上一版"LED 与红外解耦"的基础上）：
//   1) 删除红外检测：VL53L0X、Wire、LampLogic 状态机全部从固件中移除，
//      不再 include <Wire.h> / <VL53L0X.h> / "LampLogic.h"，GPIO33/35 释放。
//      ⚠️ LampLogic.h 与 tests/check.cpp 仍原样保留在工程里，只是固件不再引用
//        （传感器没了，状态机就失去输入源）。文件未删除、未改动。
//   2) 再次提高 LED 亮度：上一版占空比已是 10 位 PWM 满量程 1023 = 100% 导通，
//      软件上没有更高的占空比可给，所以这次换两条真实路径：
//        · 满亮时 ledcDetach() 脱离 PWM，改用 GPIO 恒定电平直流驱动，
//          消除 99.9% -> 100% 的最后一点占空比损失与 PWM 纹波；
//        · 同时把该引脚驱动能力提到 GPIO_DRIVE_CAP_3（约 40mA，默认档约 20mA）。
//          ⚠️ 若 LED 由 GPIO 直驱且无限流电阻，40mA 可能超过灯珠额定电流，
//            发现灯珠或芯片发热立刻把 LED_BOOST_DRIVE 改成 false。
//            若板上已有限流电阻，此项不改变电流（无害也无收益）。
//      软件侧到此已无余量，再要更亮只能动硬件：提高供电电压、减小限流电阻、
//      换更高光效的灯珠或增加灯珠数量。
//   3) 42 步进电机改为自主来回左右转动，单次行程不超过 90°：
//        序列 +90° -> 0 -> -90° -> 0 -> 循环，每一段行程正好 90°（上限）。
//        幅度可经串口在 1~90° 之间标定，代码层面硬限位，任何输入都超不过 90°。
//      并补上了基线缺失的梯形加减速：原来固定 200µs 发一个脉冲等于 562°/s
//      直接起步，25° 小行程还看不出来，90° 大行程惯性负载下必然丢步；
//      固件没有原点开关、不自动回零，丢步会累积成零点漂移并可能绞线，
//      所以起停 30% 巡航速度、斜坡 20° 是安全必需项而非可选项。
#include <Arduino.h>
#include "driver/gpio.h"
#include "hal/gpio_ll.h"

// ---------------------------------------------------------------- 引脚合同
constexpr int DIR_IO=2, STEP_IO=3, SLP_IO=4, RST_IO=5, M2_IO=6, M1_IO=7, M0_IO=8, EN_IO=9;
constexpr int SERVO_IO=16, LIGHT_IO=17;
// DRV8825 类驱动 M2/M1/M0 = 高/低/低 -> 1/16 细分；1.8°/整步 -> 3200 脉冲/圈
constexpr int REV=3200, YAW_SIGN=1, PITCH_SIGN=1;
constexpr int CENTER_US=1500, US_PER_DEG=10;

// ------------------------------------------------------------ 42 步进往复
constexpr float    AXIS_LIMIT_DEG=90.0f;                        // 单次行程硬上限
constexpr int      AXIS_LIMIT_STEPS=int(AXIS_LIMIT_DEG*REV/360.0f);  // 800 脉冲
constexpr int      AXIS_RAMP_DEG=20;                            // 加/减速各覆盖 20°
constexpr uint32_t STEP_TICK_US=200;                            // 定时器基础节拍
constexpr uint32_t AXIS_DWELL_MS=400;                           // 每到一个端点停多久
constexpr uint32_t START_DELAY_MS=3000;                         // 上电到首次转动的缓冲
constexpr bool     AUTO_START=true;   // 无传感器后电机自主往复，故默认上电即运行
static_assert(AXIS_LIMIT_DEG<=90.0f+1e-6f,"单次行程不得超过 90 度");
static_assert(AXIS_RAMP_DEG>0,"斜坡角度必须为正，否则 ISR 内会除零");

// 运行时可经串口标定（零位相关参数不做魔法常量）
float    axisLimitDeg=AXIS_LIMIT_DEG;   // 1 ~ 90
float    axisRunDegS=90.0f;             // 巡航角速度 15 ~ 300 °/s
uint32_t axisDwellMs=AXIS_DWELL_MS;     // 端点停留 0 ~ 5000 ms
int      axisLimitSteps=AXIS_LIMIT_STEPS;

// ---------------------------------------------------------------- LED 通道
constexpr uint32_t LIGHT_HZ=500;
constexpr int      LIGHT_BITS=10, LIGHT_CH=2;
constexpr uint32_t LIGHT_MAX_DUTY=(1UL<<LIGHT_BITS)-1;    // 1023 = PWM 满量程
constexpr uint32_t LIGHT_DUTY_DEFAULT=LIGHT_MAX_DUTY;     // 默认满亮
constexpr uint32_t LIGHT_STEP_DUTY=(LIGHT_MAX_DUTY+1)/20; // < / > 每次 ±5%
constexpr uint32_t LIGHT_TEST_DUTY=300;                   // l 命令：约 29%
// 极性开关：若发 L 灯反而灭、发 x 灯反而更亮，说明驱动是低有效，改成 true。
constexpr bool     LED_ACTIVE_LOW=false;
// 满亮时把 GPIO 驱动能力提到最大档（约 40mA）。见文件头警告。
constexpr bool     LED_BOOST_DRIVE=true;
static_assert(LIGHT_STEP_DUTY>0,"LED 亮度步进量不得为 0");
static_assert(LIGHT_TEST_DUTY<=LIGHT_MAX_DUTY,"LED 测试亮度超出量程");

// -------------------------------------------------------------------- 全局
hw_timer_t* timer=nullptr;
portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
volatile int pos=0,target=0;
volatile bool running=false;
// 梯形速度规划的 ISR 状态。放在文件级而非函数内 static，
// 是为了让 stopYaw() 能在临界区内把它们一起清零，避免残留时序污染下一段行程。
volatile uint32_t vStartUs=0,vRunUs=0,vRampSteps=1;
volatile uint32_t isrAcc=0,isrInterval=0,isrRamped=0;
volatile int isrDir=0;
volatile bool isrHigh=false;

bool readyHW=false, active=false, attached=false, attachedLight=false, servoOK=true;
bool lightDC=false;                 // true = 灯已脱离 LEDC，走 GPIO 恒定电平
uint32_t lightDuty=LIGHT_DUTY_DEFAULT;
uint32_t holdAt=0, arriveAt=0, startAt=0;
bool holding=false;
int sweepIdx=0;

// 往复目标序列：+L -> 0 -> -L -> 0，每一段行程都是 L（≤90°）
constexpr int SWEEP_LEN=4;
inline int sweepGoal(int i){
  switch(i%SWEEP_LEN){
    case 0: return  axisLimitSteps;
    case 1: return  0;
    case 2: return -axisLimitSteps;
    default:return  0;
  }
}

inline uint32_t usPerPulse(float degPerS){
  float pps=degPerS*float(REV)/360.0f;
  if(pps<1.0f)pps=1.0f;
  uint32_t us=uint32_t(1000000.0f/pps);
  return us<STEP_TICK_US ? STEP_TICK_US : us;   // 不能快于基础节拍
}

// 速度/幅度变化后重算 ISR 参数
void recalcAxis(){
  axisLimitDeg=constrain(axisLimitDeg,1.0f,AXIS_LIMIT_DEG);
  axisRunDegS=constrain(axisRunDegS,15.0f,300.0f);
  axisDwellMs=constrain(axisDwellMs,uint32_t(0),uint32_t(5000));
  axisLimitSteps=constrain(int(axisLimitDeg*float(REV)/360.0f),1,AXIS_LIMIT_STEPS);
  float startDegS=constrain(axisRunDegS*0.35f,10.0f,axisRunDegS);  // 起停 = 35% 巡航
  uint32_t su=usPerPulse(startDegS), ru=usPerPulse(axisRunDegS);
  if(ru>su)ru=su;                                                  // 巡航不得慢于起停
  int rs=int(float(AXIS_RAMP_DEG)*float(REV)/360.0f); if(rs<1)rs=1;
  portENTER_CRITICAL(&guard);
  vStartUs=su;vRunUs=ru;vRampSteps=uint32_t(rs);
  portEXIT_CRITICAL(&guard);
}

// 定时节拍：每 STEP_TICK_US 进一次，内部按梯形曲线决定是否发脉冲
void ARDUINO_ISR_ATTR pulseTick(){
  portENTER_CRITICAL_ISR(&guard);
  if(isrHigh){gpio_ll_set_level(&GPIO,STEP_IO,0);isrHigh=false;}
  else if(running && pos!=target){
    int sign=target>pos ? 1 : -1;
    if(sign!=isrDir){
      isrDir=sign;
      // YAW_SIGN 已在 setGoal() 里折算进 target，此处不得再乘一次，
      // 否则把 YAW_SIGN 改成 -1 时方向会被反向两次而失效。
      gpio_ll_set_level(&GPIO,DIR_IO,sign>0);
      isrAcc=0;isrRamped=0;isrInterval=vStartUs;   // 换向：从起停速度重新爬升
    } else {
      isrAcc+=STEP_TICK_US;
      if(isrAcc>=isrInterval){
        isrAcc=0;
        gpio_ll_set_level(&GPIO,STEP_IO,1);isrHigh=true;
        pos+=sign;isrRamped++;
        // 梯形：k = min(已发脉冲数, 剩余脉冲数, 斜坡脉冲数)
        //   k 小 -> 接近起停速度；k = 斜坡数 -> 巡航
        uint32_t remaining=uint32_t(target>pos ? target-pos : pos-target);
        uint32_t ramp=vRampSteps; if(ramp<1)ramp=1;
        uint32_t k=isrRamped;
        if(k>ramp)k=ramp;
        if(k>remaining)k=remaining;
        uint32_t hi=vStartUs,lo=vRunUs;
        isrInterval=hi-(hi-lo)*k/ramp;
      }
    }
  }
  portEXIT_CRITICAL_ISR(&guard);
}

// 设定目标脉冲位置，带 ±90° 硬限位（限位在脉冲域二次钳位，标定值绕不过去）
void setGoal(int steps){
  // 限位在脉冲域二次钳位：即便 axisLimitSteps 被串口标定改过，
  // 这里仍以 AXIS_LIMIT_STEPS（90°）为绝对上限，任何输入都绕不过。
  int goal=constrain(steps*YAW_SIGN,-AXIS_LIMIT_STEPS,AXIS_LIMIT_STEPS);
  portENTER_CRITICAL(&guard);target=goal;running=true;portEXIT_CRITICAL(&guard);
}
// 只停脉冲并把目标钉在当前位置，EN 仍保持低（励磁），转台不会因自重漂移
void stopYaw(){
  portENTER_CRITICAL(&guard);
  running=false;target=pos;isrAcc=0;isrRamped=0;isrInterval=vStartUs;
  portEXIT_CRITICAL(&guard);
}

// ------------------------------------------------------------------- LED
// 满亮/全灭走 GPIO 直流；中间亮度走 PWM。这是本版"再增亮"的落点。
void lightDcMode(bool on){
  if(attachedLight){ledcDetach(LIGHT_IO);attachedLight=false;}
  pinMode(LIGHT_IO,OUTPUT);
  // 注意：这里必须是运行期 if 而不是 #if —— LED_BOOST_DRIVE 是 constexpr bool
  // 而非预处理宏，#if 会把未定义标识符按 0 处理，导致这段代码被静默跳过。
  if(LED_BOOST_DRIVE)
    gpio_set_drive_capability(gpio_num_t(LIGHT_IO),
                              on ? GPIO_DRIVE_CAP_3 : GPIO_DRIVE_CAP_2);
  bool lvl = on ? !LED_ACTIVE_LOW : LED_ACTIVE_LOW;
  digitalWrite(LIGHT_IO,lvl);
  lightDC=on;
}
void lightPwmMode(){
  if(lightDC){digitalWrite(LIGHT_IO,LED_ACTIVE_LOW?HIGH:LOW);lightDC=false;}
  if(!attachedLight)attachedLight=ledcAttachChannel(LIGHT_IO,LIGHT_HZ,LIGHT_BITS,LIGHT_CH);
}
// LED 唯一写入口。刻意不接受任何传感器或状态机输入 —— 红外链路已整体删除。
void setLight(uint32_t duty){
  if(!readyHW)return;
  duty=constrain(duty,uint32_t(0),LIGHT_MAX_DUTY);
  lightDuty=duty;
  if(duty>=LIGHT_MAX_DUTY){lightDcMode(true);return;}   // 100% 直流，无纹波
  if(duty==0){lightDcMode(false);return;}               // 全灭也走直流，干净省电
  lightPwmMode();
  if(attachedLight)ledcWrite(LIGHT_IO,LED_ACTIVE_LOW?LIGHT_MAX_DUTY-duty:duty);
}

// 停机：只停运动（脉冲 + 舵机 PWM + 释放电机）。⚠️ 不碰灯，`x` 之后灯仍满亮。
void stopAll(){
  active=false;stopYaw();digitalWrite(EN_IO,HIGH);
  if(attached){ledcDetach(SERVO_IO);attached=false;}
  servoOK=false;
}

bool pitch(float deg){
  if(!attached)attached=ledcAttachChannel(SERVO_IO,50,14,0);
  if(!attached){servoOK=false;return false;}
  int us=constrain(CENTER_US+int(lroundf(deg*US_PER_DEG))*PITCH_SIGN,1100,1900);
  servoOK=ledcWrite(SERVO_IO,(us*16384UL+10000)/20000);
  return servoOK;
}

// 启动往复。⚠️ 软件零点取"启动瞬间的位置"，固件没有原点开关、不自动回零，
//    每次上电前必须人工把转台对正到机械中位，否则 ±90° 会整体偏移并可能绞线。
void arm(){
  if(!readyHW || active)return;
  stopAll();recalcAxis();
  portENTER_CRITICAL(&guard);pos=target=0;isrDir=0;portEXIT_CRITICAL(&guard);
  if(!pitch(0))Serial.println("arm: servo attach failed -> stepper + LED only");
  digitalWrite(EN_IO,LOW);delay(5);
  sweepIdx=0;arriveAt=0;active=true;
  setGoal(sweepGoal(sweepIdx));
  Serial.printf("ARMED: ZERO accepted. sweep +-%.1fdeg @ %.0fdeg/s dwell=%lums\n",
                axisLimitDeg,axisRunDegS,(unsigned long)axisDwellMs);
}

void printParams(){
  Serial.printf("CFG limit=%.1fdeg(%d steps, hard cap %.0f) run=%.0fdeg/s start=%.0fdeg/s "
                "ramp=%ddeg dwell=%lums | led duty=%lu/%lu (%lu%%) dc=%d boost=%d activeLow=%d | "
                "servo=%d autoStart=%d\n",
    axisLimitDeg,axisLimitSteps,AXIS_LIMIT_DEG,axisRunDegS,constrain(axisRunDegS*0.35f,10.0f,axisRunDegS),
    AXIS_RAMP_DEG,(unsigned long)axisDwellMs,
    (unsigned long)lightDuty,(unsigned long)LIGHT_MAX_DUTY,
    (unsigned long)((lightDuty*100)/LIGHT_MAX_DUTY),
    int(lightDC),int(LED_BOOST_DRIVE),int(LED_ACTIVE_LOW),int(servoOK),int(AUTO_START));
}

void setup(){
  Serial.begin(115200);
  uint32_t w0=millis();
  while(!Serial && millis()-w0<1500)delay(10);   // 等 USB CDC 枚举，否则丢头部日志

  pinMode(EN_IO,OUTPUT);digitalWrite(EN_IO,HIGH);
  for(int pin:{DIR_IO,STEP_IO,SLP_IO,RST_IO,M2_IO,M1_IO,M0_IO}){
    pinMode(pin,OUTPUT);digitalWrite(pin,LOW);
  }
  digitalWrite(M2_IO,HIGH);digitalWrite(RST_IO,HIGH);digitalWrite(SLP_IO,HIGH);
  readyHW=true;
  setLight(LIGHT_DUTY_DEFAULT);        // 上电即满亮，不依赖 arm()、不依赖任何传感器
  recalcAxis();

  timer=timerBegin(1000000);
  if(timer){timerAttachInterrupt(timer,pulseTick);timerAlarm(timer,STEP_TICK_US,true,0);}
  else{readyHW=false;Serial.println("TIMER FAILED: stepper motion disabled");}

  Serial.println("TD00: IR removed | LED independent full-bright | 42 stepper auto sweep <=90deg");
  printParams();
  if(AUTO_START && readyHW){
    startAt=millis()+START_DELAY_MS;
    Serial.printf("auto sweep in %lums - press x to cancel, align turntable to mechanical center NOW\n",
                  (unsigned long)START_DELAY_MS);
  } else {
    startAt=0;
    Serial.println("idle: send z to start sweep (LED already on)");
  }
}

void loop(){
  uint32_t t=millis();

  if(startAt && t>=startAt){startAt=0;arm();}
  if(holding && t-holdAt>=3000){holding=false;stopAll();Serial.println("HOLD test ended");}

  if(Serial.available()){
    char cmd=Serial.read();
    if(cmd=='x'){holding=false;startAt=0;stopAll();Serial.println("STOP: motion off, LED stays on");}
    if(cmd=='z'){startAt=0;if(!holding)arm();}
    if(cmd=='?')printParams();
    // LED 命令与 active 无关：灯完全独立，任何时候都能调
    if(cmd=='L')setLight(LIGHT_MAX_DUTY);
    if(cmd=='l')setLight(LIGHT_TEST_DUTY);
    if(cmd=='<' || cmd=='>'){
      int32_t nd=constrain(int32_t(lightDuty)+(cmd=='>' ? int32_t(LIGHT_STEP_DUTY)
                                                        : -int32_t(LIGHT_STEP_DUTY)),
                           0,int32_t(LIGHT_MAX_DUTY));
      setLight(uint32_t(nd));
      Serial.printf("LED duty=%lu/%lu (%lu%%) dc=%d\n",(unsigned long)lightDuty,
        (unsigned long)LIGHT_MAX_DUTY,(unsigned long)((lightDuty*100)/LIGHT_MAX_DUTY),int(lightDC));
    }
    // 往复参数标定：改完立即生效，正在跑的行程按新限位重新钳位
    if(cmd=='[' || cmd==']'){
      axisLimitDeg+= (cmd==']' ? 5.0f : -5.0f);
      recalcAxis();
      Serial.printf("sweep limit=%.1fdeg (%d steps)\n",axisLimitDeg,axisLimitSteps);
      if(active){stopYaw();arriveAt=0;setGoal(sweepGoal(sweepIdx));}
    }
    if(cmd=='{' || cmd=='}'){
      axisRunDegS+= (cmd=='}' ? 15.0f : -15.0f);
      recalcAxis();
      Serial.printf("run speed=%.0fdeg/s cruise=%lus/pulse\n",axisRunDegS,(unsigned long)vRunUs);
    }
    if(cmd=='d' || cmd=='D'){
      axisDwellMs+= (cmd=='d' ? 200 : -200);
      recalcAxis();
      Serial.printf("dwell=%lums\n",(unsigned long)axisDwellMs);
    }
    // 手动俯仰只在未激活时有效，否则下一轮 loop 会用 0 覆盖回去
    if(!active && !holding && readyHW){
      if(cmd=='h'){
        stopAll();digitalWrite(EN_IO,LOW);holdAt=t;holding=true;
        Serial.println("HOLD 3s: EN low, no STEP");
      }
      if(cmd=='c')pitch(0);
      if(cmd=='p')pitch(-5);
    }
  }

  // 往复推进：到位后停留 axisDwellMs，再取序列里的下一个目标
  if(active && !holding){
    int p,tg;
    portENTER_CRITICAL(&guard);p=pos;tg=target;portEXIT_CRITICAL(&guard);
    if(p==tg){
      if(!arriveAt)arriveAt=t;
      else if(t-arriveAt>=axisDwellMs){
        arriveAt=0;sweepIdx=(sweepIdx+1)%SWEEP_LEN;
        setGoal(sweepGoal(sweepIdx));
      }
    } else arriveAt=0;
  }

  static uint32_t report=0;
  if(t-report>=250 && Serial){
    report=t;
    Serial.printf("hw=%d run=%d pos=%d goal=%d idx=%d lim=%d spd=%.0f dwell=%lu "
                  "servo=%d led=%lu%% dc=%d [z go,x stop,? cfg,[ ] limit,{ } speed,d D dwell,"
                  "L full,l 29%%,</> level,h hold,c center,p nod]\n",
      int(readyHW),int(active),int(pos),int(target),sweepIdx,axisLimitSteps,
      axisRunDegS,(unsigned long)axisDwellMs,int(servoOK),
      (unsigned long)((lightDuty*100)/LIGHT_MAX_DUTY),int(lightDC));
  }
  delay(1);
}
