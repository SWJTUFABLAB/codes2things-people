/*
  八格药盒 · 仅 USB 单板演示 · LOLIN S2 Mini
  只连接主板 USB。仅控制板载灯，不连接驱动、电机、探头或蜂鸣器。
  串口 115200，选择换行。发送 DEMO，约 15 秒后看见 BASE slot=1 FULL。
  发 0 模拟取出，看到 TAKEN 后发 1 模拟放回。S 查状态，STOP 停止。
  演示结束后，实物联调须恢复 PillBox.ino。
*/
#include <Arduino.h>
#include <string.h>
const int LAMP = 15, SLOTS = 8;
const int FULL_MAX = 1300, EMPTY_MIN = 2700; // 沿用实物程序的示例阈值，当前读数为模拟值
const uint32_t STABLE_MS = 800;
const int DAILY[] = {8 * 60, 12 * 60, 18 * 60}; // 例：14:30 写成 14 * 60 + 30
// --------------------------------------------

const int UNKNOWN = -1, VACANT = 0, LOADED = 1;
enum Motion { REST, WARNING, TURNING, SETTLING };
Motion motion = REST;
int slot = 0;                           // 0 表示尚未开始
int stable = UNKNOWN, candidate = UNKNOWN;
uint32_t since = 0, sampled = 0, motionMs = 0;
bool packet[SLOTS + 1] = {};
bool running = false, pending = false, conflict = false;
uint32_t clockMs = 0, secondsToday = 0;


// 只模拟一只传感器在当前格的读数
int sampleDemo() { return packet[slot] ? 300 : 3800; }

void forgetSample() {
  stable = candidate = UNKNOWN;
  sampled = millis();
}


void serviceMotor() {
  // 仅延时模拟换格，不向任何驱动引脚发送信号
  if (motion == WARNING && millis() - motionMs >= 2000) {
    motion = TURNING;
    motionMs = millis();
    forgetSample();
    Serial.println("SIM moving 45 degrees");
  }
  if (motion == TURNING && millis() - motionMs >= 1100) {
    motion = SETTLING;
    motionMs = millis();
  }
  if (motion == SETTLING && millis() - motionMs >= 450) {
    slot = slot % SLOTS + 1;
    motion = REST;
    forgetSample();
    Serial.printf("SIM stopped slot=%d, wait for BASE\n", slot);
  }
}

// 白底贴近时反射强，光电三极管把 GPIO1 拉低。中间区间不作判断。
void sensePacket() {
  if (motion != REST || slot == 0 || millis() - sampled < 25) return;
  sampled = millis();
  int raw = sampleDemo();
  int v = raw <= FULL_MAX ? LOADED : (raw >= EMPTY_MIN ? VACANT : UNKNOWN);
  if (v != candidate) {
    candidate = v;
    since = sampled;
  }
  if (v == UNKNOWN || v == stable || sampled - since < STABLE_MS) return;
  if (stable == UNKNOWN) {                // 第一笔只作基准，不记取药或补药
    Serial.printf("BASE slot=%d %s\n", slot, v == LOADED ? "FULL" : "EMPTY");
  } else if (v == VACANT) {
    Serial.printf("TAKEN slot=%d\n", slot);
    pending = false;                     // 只有同格从有到空才消除取药提醒
  } else {
    Serial.printf("REFILL slot=%d\n", slot);
  }
  stable = v;
}

void onAlarm() {
  if (pending || motion != REST) {       // 上次未处理，禁止自动换掉当前格
    conflict = true;
    running = false;
    Serial.println("HOLD - check packets, then STOP and DEMO");
    return;
  }
  pending = true;
  motion = WARNING;
  motionMs = millis();
  Serial.println("DUE - SIM moving in 2s");
}

void serviceClock() {
  // 无网络和 RTC。只在时钟跨入整分时匹配一次，午夜回绕。
  while (running && millis() - clockMs >= 1000) {
    clockMs += 1000;
    secondsToday = (secondsToday + 1) % 86400;
    if (secondsToday % 60 == 0) {
      for (int minuteOfDay : DAILY) {
        if (int(secondsToday / 60) == minuteOfDay) {
          onAlarm();
          break;
        }
      }
    }
  }
}


void signalState() {
  bool light = pending;
  if (conflict) light = millis() % 500 < 250;
  else if (motion == TURNING || motion == SETTLING) light = millis() % 250 < 125;
  else if (pending && motion == REST && stable != LOADED) light = millis() % 2000 < 1000;
  digitalWrite(LAMP, light ? HIGH : LOW);
}

void command(const char *s) {
  if (!strcmp(s, "DEMO") || !strcmp(s, "STOP")) {
    running = !strcmp(s, "DEMO");
    conflict = pending = false;
    motion = REST;
    slot = running ? 8 : 0;
    for (int i = 1; i <= SLOTS; i++) packet[i] = true;
    forgetSample();
    clockMs = millis();
    secondsToday = 8 * 3600 - 10;
    if (running) Serial.println("SIM 07:59:50 - wait for BASE slot=1 FULL");
    else Serial.println("STOPPED - use DEMO to restart");
  } else if (!strcmp(s, "S")) {
    Serial.printf("SIM %02u:%02u:%02u slot=%d stable=%d pending=%d motion=%d\n",
      unsigned(secondsToday / 3600), unsigned(secondsToday / 60 % 60),
      unsigned(secondsToday % 60), slot, stable, int(pending), int(motion));
  } else if (!strcmp(s, "0") || !strcmp(s, "1")) {
    if (!running || motion != REST || stable == UNKNOWN || (slot == 8 && secondsToday < 28800)) {
      Serial.println("Wait for DEMO and BASE slot=1 FULL");
      return;
    }
    packet[slot] = *s == '1';
    Serial.println(packet[slot] ? "SIM input FULL" : "SIM input EMPTY");
  } else Serial.println("Use DEMO | 0 | 1 | S | STOP");
}

void readConsole() {
  static char buf[40];
  static size_t len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (len && len < sizeof(buf)) {
        buf[len] = 0;
        command(buf);
      }
      len = 0;
    } else if (len < sizeof(buf)) buf[len++] = c; // 丢弃超长的一行
  }
}


void setup() {
  Serial.begin(115200);
  pinMode(LAMP, OUTPUT);
  digitalWrite(LAMP, LOW);
  Serial.println("USB ONLY - send DEMO");
}

void loop() {
  readConsole();
  serviceClock();
  serviceMotor();
  sensePacket();
  signalState();
  delay(1);
}

