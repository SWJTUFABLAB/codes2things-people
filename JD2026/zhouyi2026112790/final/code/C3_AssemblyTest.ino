// 固晶工作站 · 完整模块联调（ESP32-C3，2026-12-20 接线表）
// 烧录一次；115200 串口，行结束符选“换行”或“NL & CR”。输入 help 查看命令。
// 全机接线保持不动：scan 先读输入，切换各模块时不必重新烧录。上电默认无动作。
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_SSD1306.h>
#include <ctype.h>
#include <math.h>
#if !defined(CONFIG_IDF_TARGET_ESP32C3) || !ARDUINO_USB_CDC_ON_BOOT
#error Select ESP32C3 Dev Module and enable USB CDC On Boot
#endif

constexpr int NTC=0, KEYS=1, VALVE=2, HEAT=3, PUMP=4, STEP_PIN=5, DIR_PIN=6;
constexpr int LIMIT_PIN=7, SDA_PIN=8, SCL_PIN=9, TIP=10, SITE=20, BUZZ=21;
constexpr float PICK_KPA=25, HOLD_KPA=15, RELEASE_KPA=5;
constexpr unsigned HOLD_MS=10000; // 热台模块测试保温 10 秒，生产配方另定。
constexpr unsigned JOG_STEPS=80;  // 800 步/mm 时单次约 0.1 mm，开环位移须实测。
enum Module { MENU, UI, VAC, ZAXIS, THERMAL, PBI };
enum Phase { IDLE, BEEP, SUCTION, GRIP, VENT, SETTLE, ARMED, JOG, LAMP, HEATING, FAULT };
void enter(Phase next);
void selectModule(Module next);
void runHeat();
Module module=MENU;
Phase phase=IDLE;
const char* moduleNames[]={"MENU","UI","VAC","Z","TEMP","PBI"};
Adafruit_BMP280 bmp;
Adafruit_SSD1306 screen(128,64,&Wire,-1);
int bmpAddr=0, oledAddr=0, emptyTip=-1, emptySite=-1, presentSite=-1;
int opticalRaw=-1;
unsigned long opticalSince, since, lastSample, lastLog, holdSince, pressSince, lastPulse;
unsigned pulses;
long signedSteps=0;  // 以 mark 为原点，DIR=HIGH 为正；仅记录发出的脉冲。
bool holding=false, confirming=false, uiReleased=false, heaterOn=false;
float baseline=NAN, pressure=NAN, degrees=NAN;
unsigned keyMv, ntcMv;
char line[32];
unsigned used=0;
bool discardLine=false;

void heat(bool on) { digitalWrite(HEAT,on); heaterOn=on; }
void outputsOff() {
  digitalWrite(PUMP,LOW); digitalWrite(VALVE,LOW); heat(false);
  digitalWrite(STEP_PIN,LOW); digitalWrite(BUZZ,LOW);
  // EN 按接口表硬接 GND。停止 STEP 不会切断电机保持电流。
}
void enter(Phase next) { phase=next; since=millis(); }
void finish(const char* message) {
  outputsOff(); enter(IDLE); Serial.println(message);
}
void fail(const char* message) {
  outputsOff(); enter(FAULT);
  Serial.printf("FAULT %s: %s. Inspect, release keys, then type reset.\n",moduleNames[module],message);
}
const char* keyState() {
  // 梯形双键：10k 外部上拉；START 经 10k 接地，ABORT 直接接地。
  if (keyMv<250) return "ABORT";
  if (keyMv>=1250 && keyMv<=1950) return "START";
  if (keyMv>=2150) return "IDLE";  // C3 ADC 高端饱和，实际空闲电压用表确认。
  return "INVALID";
}
float temperatureFromMv(unsigned mv) {
  // 3V3 → 固定100k → GPIO0 → 100k B3950 NTC → GND。
  if (mv<15 || mv>2300) return NAN;
  float resistance=100000.0f*mv/(3300.0f-mv);
  return 1.0f/(1.0f/298.15f+logf(resistance/100000.0f)/3950.0f)-273.15f;
}
float readTemperature() {
  ntcMv=analogReadMilliVolts(NTC);
  return temperatureFromMv(ntcMv);
}
bool responds(int addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission()==0;
}
float readPressure() {
  if (!bmpAddr || !responds(bmpAddr)) return NAN;
  float p=bmp.readPressure()/1000.0f;
  return isfinite(p) && p>=30 && p<=110 ? p : NAN;
}
void observeOptical() {
  int value=digitalRead(module==PBI ? SITE : TIP);
  if (value!=opticalRaw) { opticalRaw=value; opticalSince=millis(); }
}
bool opticalStable() { return opticalRaw>=0 && millis()-opticalSince>=200; }
void showMenu() {
  Serial.println("scan: read all inputs without driving loads. temp: simopen/simshort/simhot (software only).");
  Serial.println("MODULE: ui | vac | z | temp | pbi.  menu = leave; stop = stop; reset = clear fault.");
  Serial.println("UI: press START / ABORT. VAC: zero, empty, run. Z: f or r + hold START.");
  Serial.println("TEMP: lamp (dummy load), heatc:\Users\xcr\Desktop\die-bonder-selftest.ino (actual heater). PBI: empty, present, check.");
}
void scanAll() {
  // 不吸合继电器、不发步进脉冲。局部对象避免改变当前模块的标定状态。
  Adafruit_BMP280 sensor;
  float absolute=NAN;
  for (int a=0x76; a<=0x77; a++) if (responds(a) && sensor.begin(a)) {
    absolute=sensor.readPressure()/1000.0f; break;
  }
  Serial.printf("SCAN OLED_ack=%d Pabs=%.2fkPa T=%.1fC key=%s LIMIT=%d TIP=%d SITE=%d\n",
    responds(0x3C)||responds(0x3D),absolute,readTemperature(),keyState(),digitalRead(LIMIT_PIN),digitalRead(TIP),digitalRead(SITE));
}
void selectModule(Module next) {
  outputsOff(); enter(IDLE); module=next;
  opticalRaw=-1; emptyTip=-1; emptySite=-1; presentSite=-1;
  baseline=NAN; pressure=NAN; degrees=NAN; oledAddr=0; bmpAddr=0; uiReleased=false;
  lastLog=millis()-500;
  // 仅探测所选模块的 I2C 器件。缺少屏幕不会阻塞其他模块。
  if (module==UI) {
    for (int a=0x3C; a<=0x3D; ++a) {
      if (responds(a) && screen.begin(SSD1306_SWITCHCAPVCC,a,true,false)) { oledAddr=a; break; }
    }
    Serial.println(oledAddr?"UI: OLED detected; release, then press START":"UI: OLED missing; check screen then reselect ui");
  } else if (module==VAC) {
    for (int a=0x76; a<=0x77; ++a) if (bmp.begin(a)) { bmpAddr=a; break; }
    Serial.println(bmpAddr?"VAC: vent to atmosphere -> zero; empty nozzle -> empty; position dummy -> run":"VAC: BMP280 missing; check wiring then reselect vac");
  } else if (module==ZAXIS) Serial.println("Z: mark at upper reference; f/r then hold START. DIR HIGH = positive steps.");
  else if (module==THERMAL) Serial.println("TEMP: observe NTC; lamp=dummy load only; heat=120C test");
  else if (module==PBI) Serial.println("PBI: calibrate empty, then centred sample present; check an unknown sample");
  else showMenu();
}
void serialCommand(const char* cmd) {
  if (!strcmp(cmd,"help")) { showMenu(); return; }
  if (!strcmp(cmd,"stop")) {
    if (phase!=FAULT) fail("serial STOP");
    return;
  }
  if (module==THERMAL && (phase==IDLE || phase==HEATING || phase==LAMP) &&
      (!strcmp(cmd,"simopen") || !strcmp(cmd,"simshort") || !strcmp(cmd,"simhot"))) {
    // 合成读数直接进入当前热台判定。待机时保持实际输出关闭；
    // 加热过程中收到命令则验证已吸合的继电器能被同一故障路径释放。
    if (phase==IDLE) enter(LAMP);
    Serial.printf("SIMULATED %s\n",cmd);
    unsigned simulatedMv=!strcmp(cmd,"simhot")?80U:!strcmp(cmd,"simopen")?2500U:0U;
    degrees=temperatureFromMv(simulatedMv);
    runHeat(); return;
  }
  if (phase==FAULT) {
    if (!strcmp(cmd,"reset") && (module==MENU || module==PBI || !strcmp(keyState(),"IDLE"))) {
      selectModule(MENU); // 清除所有标定和动作；不自动续跑。
    } else Serial.println("LOCKED: release keys and type reset");
    return;
  }
  if (phase!=IDLE) { Serial.println("BUSY: stop first"); return; }
  if (!strcmp(cmd,"scan")) { scanAll(); return; }
  if (!strcmp(cmd,"menu")) { selectModule(MENU); return; }
  if (!strcmp(cmd,"ui"))   { selectModule(UI); return; }
  if (!strcmp(cmd,"vac"))  { selectModule(VAC); return; }
  if (!strcmp(cmd,"z"))    { selectModule(ZAXIS); return; }
  if (!strcmp(cmd,"temp")) { selectModule(THERMAL); return; }
  if (!strcmp(cmd,"pbi"))  { selectModule(PBI); return; }
  if (module==ZAXIS && !strcmp(cmd,"mark")) { signedSteps=0; Serial.println("Reference counter zeroed"); return; }
  if (module==VAC && !strcmp(cmd,"zero")) {
    baseline=readPressure(); Serial.printf("Vented baseline %.2f kPa\n",baseline); return;
  }
  if ((module==VAC || module==PBI) && !strcmp(cmd,"empty")) {
    observeOptical();
    if (!opticalStable()) { Serial.println("Wait for stable optical input"); return; }
    if (module==VAC) emptyTip=opticalRaw;
    else { emptySite=opticalRaw; presentSite=-1; }
    Serial.printf("EMPTY level=%d\n",opticalRaw); return;
  }
  if (module==PBI && (!strcmp(cmd,"present") || !strcmp(cmd,"check"))) {
    observeOptical();
    if (!opticalStable() || emptySite<0) { Serial.println("Need stable sample and empty calibration"); return; }
    if (!strcmp(cmd,"present")) {
      presentSite=opticalRaw!=emptySite ? opticalRaw : -1;
      Serial.println(presentSite<0?"FAIL: centred sample indistinguishable from empty":"Centred sample calibrated");
    } else if (presentSite<0) Serial.println("Calibrate present first");
    else Serial.println(opticalRaw==presentSite?"SITE OCCUPIED":"SITE EMPTY");
    return;
  }
  if (strcmp(keyState(),"IDLE")) { Serial.println("Release both keys; check GPIO1"); return; }
  if (module==VAC && !strcmp(cmd,"run")) {
    pressure=readPressure();
    if (!isfinite(baseline) || !isfinite(pressure) || fabsf(baseline-pressure)>2 || emptyTip<0) {
      Serial.println("Need valid vented baseline (+/-2 kPa) and empty calibration"); return;
    }
    digitalWrite(PUMP,HIGH); enter(SUCTION); Serial.println("PICK: pump on"); return;
  }
  if (module==ZAXIS && (!strcmp(cmd,"f") || !strcmp(cmd,"r"))) {
    if (digitalRead(LIMIT_PIN)) { fail("limit OPEN"); return; }
    digitalWrite(DIR_PIN,!strcmp(cmd,"f")?HIGH:LOW);
    pulses=0; confirming=false; enter(ARMED); Serial.println("ARMED: hold START"); return;
  }
  if (module==THERMAL && (!strcmp(cmd,"lamp") || !strcmp(cmd,"heat"))) {
    degrees=readTemperature();
    if (!isfinite(degrees) || degrees>=115) { fail("invalid/cold-start temperature"); return; }
    holding=false; enter(!strcmp(cmd,"lamp")?LAMP:HEATING); heat(true);
    Serial.println("GPIO3 heat output ON"); return;
  }
  Serial.println("Unknown command for this module; type help");
}
void pollSerial() {
  // 完整的一行才执行；长行整行丢弃。动作期间仍能识别串口 stop。
  if (!Serial.available()) return;
  int ch=Serial.read();
  if (ch=='\r' || ch=='\n') {
    if (!discardLine && used) { line[used]='\0'; serialCommand(line); }
    used=0; discardLine=false;
  } else if (!discardLine && ch>=0) {
    if (used+1<sizeof(line)) line[used++]=char(tolower((unsigned char)ch));
    else discardLine=true;
  }
}
void runVacuum() {
  float vacuum=baseline-pressure;
  if (!isfinite(vacuum)) { fail("BMP pressure invalid"); return; }
  unsigned long age=millis()-since;
  if (phase==SUCTION) {
    if (vacuum>=PICK_KPA && opticalStable() && opticalRaw!=emptyTip) {
      enter(GRIP); Serial.println("GRIP: pressure and optical confirmed");
    } else if (age>=5000) fail("pickup timeout: pressure or tip signal");
  } else if (phase==GRIP) {
    if (vacuum<HOLD_KPA || opticalRaw==emptyTip) { fail("lost grip"); return; }
    if (age>=1000) {
      digitalWrite(PUMP,LOW); digitalWrite(VALVE,HIGH); enter(VENT);
      Serial.println("RELEASE: pump off, valve on");
    }
  } else if (phase==VENT && age>=1000) {
    digitalWrite(VALVE,LOW); enter(SETTLE);
  } else if (phase==SETTLE) {
    if (fabsf(vacuum)<=RELEASE_KPA) finish("PASS pressure + pickup signal + vent; visually confirm release");
    else if (age>=2000) fail("vacuum did not return near baseline");
  }
}
void runMotion() {
  if (digitalRead(LIMIT_PIN)) { fail("limit OPEN: switch or wire"); return; }
  bool pressed=!strcmp(keyState(),"START");
  if (phase==ARMED) {
    if (millis()-since>=5000) { finish("Arm expired"); return; }
    if (!pressed) confirming=false;
    else if (!confirming) { confirming=true; pressSince=millis(); }
    else if (millis()-pressSince>=40) { enter(JOG); lastPulse=micros(); }
  } else if (!pressed) finish("STOP: START released");
  else if (micros()-lastPulse>=4000) {
    lastPulse=micros(); digitalWrite(STEP_PIN,HIGH); delayMicroseconds(4); digitalWrite(STEP_PIN,LOW);
    signedSteps += digitalRead(DIR_PIN)==HIGH ? 1 : -1;
    if (++pulses>=JOG_STEPS) finish("DONE 80 commanded steps; verify direction and travel");
  }
}
void runHeat() {
  if (!isfinite(degrees) || degrees>=130) { fail("NTC invalid or overtemperature"); return; }
  if (phase==LAMP) {
    if (degrees>=125 || millis()-since>=5000) finish("Lamp test ended: output off");
    return;
  }
  if (millis()-since>=300000) { fail("heat cycle timeout"); return; }
  if (degrees>=125) heat(false);
  if (degrees<=115) heat(true);
  if (degrees<115) holding=false;
  if (degrees>=120 && !holding) { holding=true; holdSince=millis(); Serial.println("HOLD started"); }
  if (holding && millis()-holdSince>=HOLD_MS) finish("DONE measured hold; verify plate temperature independently");
}
void runPanel() {
  const char* key=keyState();
  if (!strcmp(key,"ABORT") || !strcmp(key,"INVALID")) { fail("UI ABORT/invalid key"); return; }
  if (phase==BEEP && millis()-since>=250) finish("BEEP ended");
  if (!strcmp(key,"IDLE")) uiReleased=true;
  if (phase==IDLE && !strcmp(key,"START") && uiReleased) {
    uiReleased=false; digitalWrite(BUZZ,HIGH); enter(BEEP); Serial.println("START -> BEEP");
  }
}
void report() {
  if (module==MENU || phase==JOG || phase==ARMED || millis()-lastLog<300) return;
  lastLog=millis();
  if (module==VAC) Serial.printf("Pabs=%.2f vac=%.2f kPa TIP=%d pump=%d valve=%d\n",pressure,baseline-pressure,opticalRaw,digitalRead(PUMP),digitalRead(VALVE));
  if (module==THERMAL) Serial.printf("NTC=%u mV T=%.1fC heat=%d\n",ntcMv,degrees,heaterOn);
  if (module==PBI) Serial.printf("SITE GPIO20=%d\n",opticalRaw);
  if (module==ZAXIS) Serial.printf("LIMIT7=%d key=%s pulses=%u signedSteps=%ld\n",digitalRead(LIMIT_PIN),keyState(),pulses,signedSteps);
  if (module==UI) {
    Serial.printf("KEY=%s %u mV buzzer=%d\n",keyState(),keyMv,digitalRead(BUZZ));
    if (oledAddr && phase!=BEEP) {
      screen.clearDisplay(); screen.setTextColor(SSD1306_WHITE); screen.setTextSize(1); screen.setCursor(0,0);
      screen.printf("UI TEST  %lus\nKey %s\n%u mV\n%s",millis()/1000,keyState(),keyMv,phase==FAULT?"FAULT":"READY");
      screen.display();
    }
  }
}
void setup() {
  const int lowPins[]={VALVE,HEAT,PUMP,STEP_PIN,DIR_PIN,BUZZ};
  for (int pin:lowPins) { pinMode(pin,OUTPUT); digitalWrite(pin,LOW); }
  pinMode(KEYS,INPUT); pinMode(LIMIT_PIN,INPUT_PULLUP); pinMode(TIP,INPUT); pinMode(SITE,INPUT);
  analogReadResolution(12); analogSetPinAttenuation(KEYS,ADC_11db); analogSetPinAttenuation(NTC,ADC_11db);
  Wire.begin(SDA_PIN,SCL_PIN); Wire.setTimeOut(20);
  Serial.begin(115200); showMenu();
}
void loop() {
  keyMv=analogReadMilliVolts(KEYS);
  if (phase!=IDLE && phase!=FAULT && (keyMv<1250 || (keyMv>1950 && keyMv<2150))) fail("ABORT / key invalid");
  pollSerial();
  if (module==VAC || module==PBI) observeOptical();
  if (millis()-lastSample>=50) {
    lastSample=millis();
    if (module==VAC) pressure=readPressure();
    if (module==THERMAL) degrees=readTemperature();
  }
  if (phase!=FAULT) {
    if (module==UI) runPanel();
    else if (phase!=IDLE) {
      if (module==VAC) runVacuum();
      if (module==ZAXIS) runMotion();
      if (module==THERMAL) runHeat();
    }
  }
  report();
}
