// 半自动固晶工作站交付固件，接口版本 2026-12-20。ESP32-C3 原生 USB CDC。
// 首次标定用串口 set；之后可脱离电脑，用双键和 OLED 独立完成六步工艺。
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include <stdlib.h>
#include <errno.h>

#if !defined(CONFIG_IDF_TARGET_ESP32C3) || !ARDUINO_USB_CDC_ON_BOOT
#error Select ESP32C3 Dev Module with USB CDC On Boot enabled
#endif
constexpr int NTC=0, KEY=1, VALVE=2, HEAT=3, PUMP=4, STEP_PIN=5, DIR_PIN=6;
constexpr int LIMIT_PIN=7, SDA_PIN=8, SCL_PIN=9, TIP=10, SITE=20, BUZZ=21;
constexpr long STEPS_PER_MM=800, TRAVEL=40*STEPS_PER_MM;
constexpr float MAX_RATE=8*STEPS_PER_MM, ACCEL=4*STEPS_PER_MM;
constexpr float PICK_KPA=25, LOSS_KPA=15, RELEASE_KPA=5;
constexpr float HEAT_ON=115, TARGET_C=120, HEAT_OFF=125, MAX_C=130;
constexpr unsigned long MOTION_TIMEOUT=30000, WARMUP_MARGIN=300000;

// 上位=0，向下的位置为正。下面的机械参数没有通用安全值，首次须从实机录入。
struct Settings {
  int32_t version, downHigh, pick, firstContact, lastContact, tipActive, siteActive, holdSeconds;
};
Settings cfg={};
Preferences nv;
Adafruit_BMP280 bmp;
Adafruit_SSD1306 oled(128,64,&Wire,-1);
enum State { CONFIG, REFERENCE, READY, PICK_DOWN, PICK_WAIT, PICK_LIFT, ALIGN,
             BOND_DOWN, BOND_HOLD, RELEASE, RELEASE_CHECK, RETURN_UP, CURE, INSPECT, PASS, FAULT };
enum Key { K_NONE, K_START, K_ABORT, K_INVALID };
void change(State next);
bool validConfig(const Settings& s);
bool moving(State s);
Key decodeKey(unsigned mv);
void moveTo(long destination,State next);
State state=CONFIG;
const char* names[]={"SETUP","REF UPPER","READY","PICK approach","PICK vacuum","PICK lift","ALIGN",
  "BOND down","BOND dwell","RELEASE","RELEASE check","RELEASE up","CURE","PBI","PBI PASS","FAULT"};
const char* why="";
int bmpAddress=0, screenAddress=0;
bool nvOK=false, heating=false, holding=false, referenceValid=false, switchReleased=false;
bool displayDirty=true, resetReady=false, resetPressed=false, buttonArmed=false;
unsigned long entered, lastSample, lastFrame, lastLog, holdAt, lastKey, rawSince;
unsigned long pressSince, pressLength, vacuumSince, presentSince, lastGraph, lastDevice;
unsigned long lastPulse, stepInterval;
unsigned long bondMs=2000;
bool timingVacuum=false, timingPresent=false, insidePress=false;
long pos=0, origin=0, target=0, contact=0;
Key rawKey=K_INVALID, stableKey=K_INVALID;
float temp=NAN, pAbs=NAN, ambient=NAN, vac=NAN;
int graph[55]={}, graphHead=0, graphLen=0;
char commandLine[110];
size_t charsUsed=0;
bool skipLine=false;

bool validConfig(const Settings& s) {
  return s.version==1 && (s.downHigh==0 || s.downHigh==1) &&
    s.pick>0 && s.pick<=TRAVEL && s.firstContact>0 && s.firstContact<s.lastContact &&
    s.lastContact<=TRAVEL && (s.tipActive==0 || s.tipActive==1) &&
    (s.siteActive==0 || s.siteActive==1) && s.holdSeconds>=1 && s.holdSeconds<=600;
}
bool moving(State s) { return s==PICK_DOWN || s==PICK_LIFT || s==BOND_DOWN || s==RETURN_UP; }
bool limitOpen() { return digitalRead(LIMIT_PIN)==HIGH; }
bool onTip() { return digitalRead(TIP)==cfg.tipActive; }
bool onSite() { return digitalRead(SITE)==cfg.siteActive; }
void heat(bool on) { heating=on; digitalWrite(HEAT,on); }
void allOff() {
  heat(false); digitalWrite(PUMP,LOW); digitalWrite(VALVE,LOW); digitalWrite(STEP_PIN,LOW);
  // EN 常接地。所有故障均停止发脉冲；软件不能切断驱动器保持电流。
}
void change(State next) {
  state=next; entered=millis(); displayDirty=true;
  buttonArmed=false; insidePress=false; pressLength=0;
  Serial.printf("%lu,%s,z=%ld,T=%.1f,vac=%.2f,%s\n",entered,names[state],pos,temp,vac,why);
}
void fault(const char* cause) {
  if (state==FAULT) return;
  allOff(); referenceValid=false; why=cause;
  resetReady=false; resetPressed=false; digitalWrite(BUZZ,HIGH); change(FAULT);
}
bool ack(int addr) {
  if (!addr) return false;
  Wire.beginTransmission(addr); return Wire.endTransmission()==0;
}
void sample() {
  unsigned mv=analogReadMilliVolts(NTC);
  // 固定 100k 在上臂，25°C/100k B3950 NTC 在下臂。C3 高端可能先于 3.3V 饱和。
  temp=NAN;
  if (mv>=15 && mv<=2300) {
    float r=100000.0f*mv/(3300.0f-mv);
    temp=1.0f/(1.0f/298.15f+logf(r/100000.0f)/3950.0f)-273.15f;
  }
  pAbs=ack(bmpAddress)?bmp.readPressure()/1000.0f:NAN;
  if (pAbs<30 || pAbs>110) pAbs=NAN;
  vac=ambient-pAbs;
}
Key decodeKey(unsigned mv) {
  if (mv<250) return K_ABORT;
  if (mv>=1250 && mv<=1950) return K_START;
  if (mv>=2150) return K_NONE;
  return K_INVALID;
}
void readKey() {
  Key now=decodeKey(analogReadMilliVolts(KEY));
  if (now!=rawKey) { rawKey=now; rawSince=millis(); }
  if (millis()-rawSince>=35) stableKey=now;
  // ABORT 直接接地，优先处理。模糊电压持续存在也要停止。
  if (rawKey==K_ABORT || (rawKey==K_INVALID && millis()-rawSince>=35))
    fault(rawKey==K_ABORT?"Operator abort":"Key voltage invalid");
  if (stableKey==K_NONE && rawKey==K_NONE) {
    buttonArmed=true;
    if (insidePress) { pressLength=millis()-pressSince; insidePress=false; }
  } else if (buttonArmed && stableKey==K_START && rawKey==K_START && !insidePress) {
    insidePress=true; pressSince=millis(); buttonArmed=false;
  }
}
void printSettings() {
  Serial.printf("cfg valid=%d down=%ld pick=%ld min=%ld max=%ld tip=%ld site=%ld hold_s=%ld\n",
    validConfig(cfg),(long)cfg.downHigh,(long)cfg.pick,(long)cfg.firstContact,(long)cfg.lastContact,
    (long)cfg.tipActive,(long)cfg.siteActive,(long)cfg.holdSeconds);
  Serial.println("set DOWN_HIGH PICK_STEPS MIN_CONTACT MAX_CONTACT TIP_ACTIVE SITE_ACTIVE HOLD_SECONDS");
}
void command(char* line) {
  if (!strcmp(line,"stop")) { fault("USB stop"); return; }
  if (!strcmp(line,"show")) { printSettings(); return; }
  if (strncmp(line,"set ",4)) { Serial.println("Commands: show / set ... / stop"); return; }
  if (state!=CONFIG && state!=REFERENCE && state!=READY) { Serial.println("Settings locked during cycle"); return; }
  // 保存一份完整结构，掉电或输入错误时不会留下半套参数。
  long values[7]; char* p=line+4;
  for (unsigned i=0;i<7;i++) {
    errno=0; char* end=nullptr; values[i]=strtol(p,&end,10);
    if (end==p || errno || (*end && *end!=' ')) { Serial.println("Invalid number"); return; }
    p=end;
  }
  while (*p==' ') ++p;
  Settings proposed={1,(int32_t)values[0],(int32_t)values[1],(int32_t)values[2],(int32_t)values[3],
    (int32_t)values[4],(int32_t)values[5],(int32_t)values[6]};
  if (*p || !validConfig(proposed)) { Serial.println("Rejected: check all seven fields"); return; }
  if (!nvOK || nv.putBytes("profile",&proposed,sizeof(proposed))!=sizeof(proposed)) { fault("NVS write error"); return; }
  cfg=proposed; referenceValid=false; ambient=NAN; why=""; change(REFERENCE); printSettings();
}
void pollSerial() {
  if (!Serial.available()) return;
  int c=Serial.read();
  if (c=='\r' || c=='\n') {
    if (!skipLine && charsUsed) { commandLine[charsUsed]=0; command(commandLine); }
    charsUsed=0; skipLine=false;
  } else if (c>=32 && !skipLine) {
    if (charsUsed+1<sizeof(commandLine)) commandLine[charsUsed++]=char(c);
    else skipLine=true;
  }
}
void moveTo(long destination,State next) {
  if (!referenceValid || destination<0 || destination>TRAVEL) { fault("Z reference/range"); return; }
  target=destination; origin=pos;
  digitalWrite(DIR_PIN,(destination>pos)==bool(cfg.downHigh)?HIGH:LOW);
  stepInterval=1000000UL/(unsigned)sqrtf(2*ACCEL); lastPulse=micros(); change(next);
}
void tickMotion() {
  // 对称加减速，距终点越近速度越低。每次只发一个脉冲；遇到阻塞不会补发脉冲串。
  if (pos==target || micros()-lastPulse<stepInterval) return;
  lastPulse=micros(); digitalWrite(STEP_PIN,HIGH); delayMicroseconds(4); digitalWrite(STEP_PIN,LOW);
  pos+=(target>pos)?1:-1;
  long ramp=min(labs(pos-origin)+1,labs(target-pos));
  float rate=min(MAX_RATE,sqrtf(2.0f*ACCEL*max(1L,ramp)));
  stepInterval=(unsigned long)(1000000.0f/rate);
}
const char* prompt() {
  switch(state) {
    case CONFIG: return "USB: set profile";
    case REFERENCE: return "Upper+vent: hold 2s";
    case READY: return "Tap GO / hold SET";
    case ALIGN: return "Align XY; tap START";
    case PASS: return "Remove die; tap";
    case FAULT: return why;
    default: return "";
  }
}
void displayFrame() {
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1); oled.setCursor(0,0);
  oled.println(names[state]); oled.println(prompt());
  oled.printf("T %.1fC H%d\nVac %.1fkPa\nBond %.1fs\nZ %ld\n",temp,heating,vac,bondMs/1000.0,pos);
  if (state==CURE) {
    // 右下角最近约 27 秒的台温趋势，纵向量程 0–140°C。
    for (int i=1;i<graphLen;i++) {
      int start=(graphHead-graphLen+55)%55;
      oled.drawLine(71+i-1,63-graph[(start+i-1)%55],71+i,63-graph[(start+i)%55],SSD1306_WHITE);
    }
  }
  oled.display();
}
void runCycle(unsigned long press) {
  unsigned long age=millis()-entered;
  bool open=limitOpen();
  if (moving(state) && age>=MOTION_TIMEOUT) { fault("Z timeout"); return; }
  // 从取片抬升开始到贴装停留结束，持续检查吸嘴光电和管路压力。
  if ((state==PICK_LIFT || state==ALIGN || state==BOND_DOWN || state==BOND_HOLD) &&
      (!onTip() || !isfinite(vac) || vac<LOSS_KPA)) { fault("Lost die/vacuum"); return; }
  if (open && (state==READY || state==PICK_DOWN || state==PICK_WAIT || state==PICK_LIFT ||
      state==ALIGN || state==CURE || state==INSPECT)) { fault("Unexpected limit"); return; }
  switch(state) {
    case CONFIG: break;
    case REFERENCE:
      // 操作者将 Z 对准真实上位标记，管路通大气。每次开机/故障/新一轮均重新确认。
      if (press>=2000 && !open && isfinite(pAbs)) {
        pos=0; ambient=pAbs; vac=0; referenceValid=true; change(READY);
      }
      break;
    case READY:
      if (press>=1200) {
        bondMs=bondMs>=5000?500:bondMs+500; displayDirty=true;
      } else if (press) {
        if (!referenceValid || !isfinite(vac) || fabsf(vac)>2) { fault("Recheck upper/vent"); break; }
        if (onSite()) { fault("PBI site not empty"); break; }
        moveTo(cfg.pick,PICK_DOWN);
      }
      break;
    case PICK_DOWN:
      if (pos!=target) tickMotion();
      else { digitalWrite(PUMP,HIGH); timingVacuum=false; change(PICK_WAIT); }
      break;
    case PICK_WAIT:
      if (age>=10000) { fault("Pickup timeout"); break; }
      if (vac>=PICK_KPA && onTip()) {
        if (!timingVacuum) { timingVacuum=true; vacuumSince=millis(); }
        if (millis()-vacuumSince>=150) moveTo(0,PICK_LIFT);
      } else timingVacuum=false;
      break;
    case PICK_LIFT:
      if (pos!=target) tickMotion(); else change(ALIGN);
      break;
    case ALIGN:
      if (press) moveTo(cfg.lastContact,BOND_DOWN);
      break;
    case BOND_DOWN:
      if (open) {
        if (pos<cfg.firstContact) fault("Limit too early");
        else { contact=pos; change(BOND_HOLD); }
      } else if (pos==target) fault("No contact in range");
      else tickMotion();
      break;
    case BOND_HOLD:
      if (!open) fault("Contact lost");
      else if (age>=bondMs) { digitalWrite(PUMP,LOW); digitalWrite(VALVE,HIGH); change(RELEASE); }
      break;
    case RELEASE:
      if (age>=1000) { digitalWrite(VALVE,LOW); change(RELEASE_CHECK); }
      break;
    case RELEASE_CHECK:
      if (fabsf(vac)<=RELEASE_KPA) { switchReleased=!open; moveTo(0,RETURN_UP); }
      else if (age>=2000) fault("Vent failed");
      break;
    case RETURN_UP:
      if (!open) switchReleased=true;
      if (open && (switchReleased || contact-pos>=2*STEPS_PER_MM)) fault("Limit stuck/reopened");
      else if (pos!=target) tickMotion();
      else if (open) fault("Limit stuck");
      else { holding=false; graphLen=0; graphHead=0; change(CURE); }
      break;
    case CURE: {
      unsigned long holdMs=(unsigned long)cfg.holdSeconds*1000UL;
      if (age>=WARMUP_MARGIN+holdMs) { fault("Cure timeout"); break; }
      if (temp>=HEAT_OFF) heat(false);
      else if (temp<=HEAT_ON || (!holding && temp<TARGET_C)) heat(true);
      if (temp<HEAT_ON) holding=false;
      if (!holding && temp>=TARGET_C) { holding=true; holdAt=millis(); }
      if (millis()-lastGraph>=500) {
        lastGraph=millis(); graph[graphHead]=constrain((int)(temp/5),0,28);
        graphHead=(graphHead+1)%55; graphLen=min(graphLen+1,55);
      }
      if (holding && millis()-holdAt>=holdMs) { heat(false); timingPresent=false; change(INSPECT); }
      break;
    }
    case INSPECT:
      if (onSite()) {
        if (!timingPresent) { timingPresent=true; presentSince=millis(); }
        if (millis()-presentSince>=200) { allOff(); change(PASS); }
      } else timingPresent=false;
      if (state==INSPECT && age>=1000) fault("PBI missing/unstable");
      break;
    case PASS:
      if (press) { referenceValid=false; ambient=NAN; change(REFERENCE); }
      break;
    case FAULT: break;
  }
}
void setup() {
  const int lowPins[]={VALVE,HEAT,PUMP,STEP_PIN,DIR_PIN,BUZZ};
  for (int pin:lowPins) { pinMode(pin,OUTPUT); digitalWrite(pin,LOW); }
  pinMode(LIMIT_PIN,INPUT_PULLUP); pinMode(TIP,INPUT); pinMode(SITE,INPUT); pinMode(KEY,INPUT);
  analogReadResolution(12); analogSetPinAttenuation(KEY,ADC_11db); analogSetPinAttenuation(NTC,ADC_11db);
  Serial.begin(115200); Wire.begin(SDA_PIN,SCL_PIN); Wire.setTimeOut(20);
  for(int a=0x3C;a<=0x3D;a++) if(ack(a) && oled.begin(SSD1306_SWITCHCAPVCC,a,true,false)) {screenAddress=a; break;}
  for(int a=0x76;a<=0x77;a++) if(ack(a) && bmp.begin(a)) {bmpAddress=a; break;}
  nvOK=nv.begin("diebonder",false);
  if (nvOK && nv.getBytesLength("profile")==sizeof(cfg)) nv.getBytes("profile",&cfg,sizeof(cfg));
  sample(); change(validConfig(cfg)?REFERENCE:CONFIG);
  if (!screenAddress || !bmpAddress || !nvOK) fault("Device init failed");
  printSettings();
}
void loop() {
  if (millis()-lastKey>=2) { lastKey=millis(); readKey(); }
  pollSerial();
  if (millis()-lastSample>=50) { lastSample=millis(); sample(); }
  if (!isfinite(temp)) fault("NTC invalid");
  else if (temp>=MAX_C) fault("Overtemperature");
  else if (!isfinite(pAbs)) fault("Pressure invalid");
  if (millis()-lastDevice>=250) {
    lastDevice=millis(); if (!ack(screenAddress)) fault("OLED offline");
  }
  unsigned long press=pressLength; pressLength=0;
  if (state==FAULT) {
    // 先松键，再按一次 ABORT 并松开；原中止按压不能直接清故障。
    if (stableKey==K_NONE && rawKey==K_NONE) {
      if (resetPressed && isfinite(temp) && temp<125 && isfinite(pAbs) && !limitOpen() &&
          ack(screenAddress) && bmpAddress && nvOK) {
        digitalWrite(BUZZ,LOW); why=""; ambient=NAN; change(validConfig(cfg)?REFERENCE:CONFIG);
      }
      resetReady=true;
    } else if (resetReady && stableKey==K_ABORT && rawKey==K_ABORT) resetPressed=true;
  } else runCycle(press);
  if (screenAddress && (displayDirty || (!moving(state) && millis()-lastFrame>=300))) {
    displayDirty=false; lastFrame=millis(); displayFrame();
  }
  if (!moving(state) && millis()-lastLog>=500) {
    lastLog=millis();
    Serial.printf("%lu,%s,z=%ld,T=%.1f,vac=%.2f,tip=%d,site=%d,limit=%d,heat=%d,%s\n",
      millis(),names[state],pos,temp,vac,digitalRead(TIP),digitalRead(SITE),limitOpen(),heating,why);
  }
}
