/*
 * 芯片分选机 —— 最终改进版 V2（单舵机）
 *
 * 相对 V1 的改动（代码里均用 [V2] 标注）：
 *  [V2-1] LEDC 分辨率 16 -> 14。ESP32-S2 / S3 / C3 的 LEDC 硬件最高只有 14 位，
 *         设成 16 位会让定时器配置失败、PWM 异常 —— 舵机抖动的常见根源。
 *  [V2-2] 兼容 arduino-esp32 2.x / 3.x 的 LEDC API。3.x 移除了 ledcSetup /
 *         ledcAttachPin，且 ledcWrite 的第一个参数变成 pin 而不是 channel。
 *  [V2-3] S1 去抖改为"连续稳定 20ms"。原版连续 3 次 loop 就认变化，而 loop 里
 *         没有延时、跑得飞快，3 次仅几十微秒，实际等于没去抖。
 *  [V2-4] 计数推迟到确认芯片离开料道后才执行；分选超时不计数并提示。
 *  [V2-5] OLED 地址 0x3C / 0x3D 自动探测。
 *  [V2-6] 修复编译错误：Arduino 会自动在文件顶部生成函数原型，若函数参数用了
 *         自定义类型（Axis / State）而类型定义在其后，就会报
 *         "variable or field 'axisSet' declared void"。现把类型定义前置并显式
 *         声明全部函数原型，杜绝自动原型生成踩坑。
 *
 * 接线（ESP32-S2 Mini）：
 *   S1  DO->GPIO 1    S2  AO->GPIO 2    舵机信号->GPIO 4
 *   舵机红线->外部 5V，棕线->电源负极，开发板 GND 必须与电源负极共地
 *   OLED SDA->GPIO 8  SCL->GPIO 9
 * 依赖库：Adafruit SSD1306、Adafruit GFX Library
 * 烧录：开发板选 "LOLIN S2 Mini"，"USB CDC On Boot" = Enabled
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#ifndef ESP_ARDUINO_VERSION_MAJOR
#define ESP_ARDUINO_VERSION_MAJOR 2
#endif

// ================= 类型定义（必须放在所有函数之前）[V2-6] =================
enum State { ST_IDLE, ST_SETTLE, ST_MEASURE, ST_SORT, ST_RESET };

// 角度常量（struct Axis 初始化要用到，必须放在它之前）
const int A_BLOCK = 90;
const int A_GOOD  = 30;
const int A_BAD   = 150;

struct Axis {
  int           cur     = A_BLOCK;
  int           tgt     = A_BLOCK;
  int           stepDeg = 3;
  unsigned long stepMs  = 15;
  unsigned long last    = 0;
};

// ---------------- OLED ----------------
#define OLED_W     128
#define OLED_H     64
#define PIN_SDA    8
#define PIN_SCL    9

Adafruit_SSD1306 oled(OLED_W, OLED_H, &Wire, -1);
bool oledOk = false;

// ---------------- 引脚 ----------------
const int PIN_INPLACE = 1;
const int PIN_BUMP    = 2;
const int PIN_SERVO   = 4;

// ---------------- 判定参数 ----------------
const int  INPLACE_ACTIVE    = LOW;
int        BUMP_THRESHOLD    = 1000;   // 良品约 1200、不良品约 800，取中点
bool       BUMP_HIGH_IS_GOOD = true;
const int  BUMP_SAMPLES      = 20;
const int  BUMP_TRIM         = 2;

// ---------------- 舵机 PWM ----------------
const int PWM_FREQ     = 50;
const int PWM_RES      = 14;      // [V2-1] S2/S3/C3 硬件上限 14 位
const int SERVO_MIN_US = 500;
const int SERVO_MAX_US = 2400;
uint8_t   pwmCh        = 0;

// ---------------- 时间 ----------------
const unsigned long SETTLE_MS     = 120;
const unsigned long SAMPLE_GAP_MS = 3;
const unsigned long INPLACE_DEBOUNCE_MS = 20;   // [V2-3]
const unsigned long T_SETTLE      = 800;
const unsigned long T_MEASURE     = 1000;
const unsigned long T_SORT        = 3000;
const unsigned long T_LEAVE       = 2000;
const unsigned long T_RESET       = 2000;

// ---------------- 全局变量 ----------------
Axis          sortAxis;
State         st         = ST_IDLE;
unsigned long stStart    = 0;
bool          leaving    = false;
unsigned long leaveStart = 0;
int           goodCount  = 0;
int           badCount   = 0;
int           samples[BUMP_SAMPLES];
int           sampleCnt  = 0;
unsigned long lastSample = 0;
int           lastAvg    = 0;
bool          pendingGood = false;   // [V2-4]

bool          rawPresent     = false;
bool          chipPresent    = false;
unsigned long inplaceChangeMs = 0;
bool          armed          = true;

// ================= 函数原型（显式声明，阻止 Arduino 自动生成）[V2-6] =================
void        pwmAttach();
void        writeAngle(int deg);
void        axisSet(Axis &a, int target);
bool        axisDone(const Axis &a);
void        axisUpdate(Axis &a);
void        updateInplace();
const char* stateAbbr(State s);
void        showCounts();
const char* stateName(State s);
void        enterState(State s);
void        timeOutReset(const char* where);
int         trimmedAverage();
void        printParams();
void        handleSerial();

// ---------------- 舵机控制 ----------------
void pwmAttach() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  pwmCh = ledcAttach(PIN_SERVO, PWM_FREQ, PWM_RES);   // [V2-2] 3.x 新 API
#else
  ledcSetup(0, PWM_FREQ, PWM_RES);                    // [V2-2] 2.x 老 API
  ledcAttachPin(PIN_SERVO, 0);
  pwmCh = 0;
#endif
}

void writeAngle(int deg) {
  deg = constrain(deg, 0, 180);
  long us   = SERVO_MIN_US + (long)(SERVO_MAX_US - SERVO_MIN_US) * deg / 180;
  long duty = us * ((1L << PWM_RES) - 1) / 20000;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_SERVO, duty);   // 3.x: 第一个参数是 pin
#else
  ledcWrite(pwmCh, duty);       // 2.x: 第一个参数是 channel
#endif
}

void axisSet(Axis &a, int target) {
  a.tgt  = target;
  a.last = millis();
}

bool axisDone(const Axis &a) { return a.cur == a.tgt; }

void axisUpdate(Axis &a) {
  if (a.cur == a.tgt) return;
  if (millis() - a.last < a.stepMs) return;
  a.last = millis();
  int d = (a.tgt > a.cur) ? a.stepDeg : -a.stepDeg;
  a.cur += d;
  if ((d > 0 && a.cur > a.tgt) || (d < 0 && a.cur < a.tgt)) a.cur = a.tgt;
  writeAngle(a.cur);
}

// ---------------- S1 采样 ----------------
void updateInplace() {
  bool now = (digitalRead(PIN_INPLACE) == INPLACE_ACTIVE);
  if (now != rawPresent) {
    rawPresent      = now;
    inplaceChangeMs = millis();
  }
  if (millis() - inplaceChangeMs >= INPLACE_DEBOUNCE_MS && chipPresent != rawPresent) {
    chipPresent = rawPresent;
  }
}

// ---------------- 屏幕 ----------------
const char* stateAbbr(State s) {
  switch (s) {
    case ST_IDLE:    return "IDLE";
    case ST_SETTLE:  return "SETL";
    case ST_MEASURE: return "MEAS";
    case ST_SORT:    return "SORT";
    case ST_RESET:   return "RST ";
  }
  return "?   ";
}

void showCounts() {
  if (!oledOk) return;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);

  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print("CHIP SORTER");
  oled.setCursor(104, 0);
  oled.print(stateAbbr(st));
  oled.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  oled.setTextSize(1);
  oled.setCursor(0, 18);
  oled.print("GOOD");
  oled.setTextSize(2);
  oled.setCursor(54, 16);
  oled.print(goodCount);

  oled.setTextSize(1);
  oled.setCursor(0, 38);
  oled.print("BAD");
  oled.setTextSize(2);
  oled.setCursor(54, 36);
  oled.print(badCount);

  oled.setTextSize(1);
  oled.setCursor(0, 56);
  oled.print("TOTAL ");
  oled.print(goodCount + badCount);
  oled.setCursor(92, 56);
  oled.print("A:");
  oled.print(lastAvg);

  oled.display();
}

// ---------------- 状态切换 ----------------
const char* stateName(State s) {
  switch (s) {
    case ST_IDLE:    return "待机";
    case ST_SETTLE:  return "稳定";
    case ST_MEASURE: return "测量";
    case ST_SORT:    return "分选";
    case ST_RESET:   return "复位";
  }
  return "?";
}

void enterState(State s) {
  st      = s;
  stStart = millis();
  Serial.print(">> 进入状态：");
  Serial.println(stateName(s));
  showCounts();
}

void timeOutReset(const char* where) {
  Serial.print("!! 状态超时：");
  Serial.print(where);
  Serial.println("，强制复位回中位");
  armed   = false;
  leaving = false;
  axisSet(sortAxis, A_BLOCK);
  enterState(ST_RESET);
}

// ---------------- 截尾平均 ----------------
int trimmedAverage() {
  int a[BUMP_SAMPLES];
  for (int i = 0; i < BUMP_SAMPLES; i++) a[i] = samples[i];

  for (int i = 1; i < BUMP_SAMPLES; i++) {
    int v = a[i], j = i - 1;
    while (j >= 0 && a[j] > v) {
      a[j + 1] = a[j];
      j--;
    }
    a[j + 1] = v;
  }

  long sum = 0;
  for (int i = BUMP_TRIM; i < BUMP_SAMPLES - BUMP_TRIM; i++) sum += a[i];
  return sum / (BUMP_SAMPLES - 2 * BUMP_TRIM);
}

// ---------------- 串口命令 ----------------
void printParams() {
  Serial.print("阈值=");
  Serial.print(BUMP_THRESHOLD);
  Serial.print("  极性=");
  Serial.println(BUMP_HIGH_IS_GOOD ? "良品读数高" : "良品读数低");
  Serial.println("命令：t<数值> 设阈值 | p 翻转极性 | c 清零计数 | ? 查看参数");
}

void handleSerial() {
  static String cmd;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      cmd.trim();
      if (cmd.length() == 0) continue;
      char k = cmd[0];
      if (k == 't' || k == 'T') {
        int v = cmd.substring(1).toInt();
        if (v > 0 && v < 4096) {
          BUMP_THRESHOLD = v;
          Serial.print("阈值已设为 ");
          Serial.println(BUMP_THRESHOLD);
        } else {
          Serial.println("数值无效，应在 1~4095");
        }
      } else if (k == 'p' || k == 'P') {
        BUMP_HIGH_IS_GOOD = !BUMP_HIGH_IS_GOOD;
        Serial.print("极性已翻转：");
        Serial.println(BUMP_HIGH_IS_GOOD ? "良品读数高" : "良品读数低");
      } else if (k == 'c' || k == 'C') {
        goodCount = 0;
        badCount  = 0;
        showCounts();
        Serial.println("计数已清零");
      } else if (k == '?') {
        printParams();
      } else {
        Serial.println("未知命令，输入 ? 查看帮助");
      }
      cmd = "";
    } else if (cmd.length() < 16) {
      cmd += c;
    }
  }
}

// ---------------- 初始化 ----------------
void setup() {
  Serial.begin(115200);

  Wire.begin(PIN_SDA, PIN_SCL);
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);          // [V2-5] 自动探测
  if (!oledOk) oledOk = oled.begin(SSD1306_SWITCHCAPVCC, 0x3D);
  if (!oledOk) Serial.println("OLED 未检测到，继续运行");

  pinMode(PIN_INPLACE, INPUT_PULLUP);
  rawPresent  = (digitalRead(PIN_INPLACE) == INPLACE_ACTIVE);
  chipPresent = rawPresent;
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_BUMP, ADC_11db);

  pwmAttach();                 // [V2-2]
  writeAngle(A_BLOCK);

  Serial.println("=== 芯片分选机启动（单舵机 V2）===");
  printParams();

  enterState(ST_IDLE);
}

// ---------------- 主循环 ----------------
void loop() {
  updateInplace();
  handleSerial();
  axisUpdate(sortAxis);

  unsigned long inState = millis() - stStart;

  switch (st) {

    case ST_IDLE:
      if (!chipPresent) {
        armed = true;
        break;
      }
      if (armed) enterState(ST_SETTLE);
      break;

    case ST_SETTLE:
      if (inState > T_SETTLE) { timeOutReset("稳定"); break; }
      if (!chipPresent) {
        Serial.println("-- 芯片在稳定期离开，放弃本次");
        enterState(ST_IDLE);
        break;
      }
      if (inState >= SETTLE_MS) {
        sampleCnt  = 0;
        lastSample = millis();
        enterState(ST_MEASURE);
      }
      break;

    case ST_MEASURE:
      if (inState > T_MEASURE) { timeOutReset("测量"); break; }
      if (!chipPresent) {
        Serial.println("-- 芯片在测量期离开，本次作废");
        enterState(ST_IDLE);
        break;
      }
      if (millis() - lastSample >= SAMPLE_GAP_MS) {
        lastSample = millis();
        samples[sampleCnt++] = analogRead(PIN_BUMP);
      }
      if (sampleCnt >= BUMP_SAMPLES) {
        lastAvg = trimmedAverage();
        pendingGood = BUMP_HIGH_IS_GOOD ? (lastAvg > BUMP_THRESHOLD)
                                        : (lastAvg < BUMP_THRESHOLD);

        Serial.print("S2 读数=");
        Serial.print(lastAvg);
        Serial.print("  阈值=");
        Serial.print(BUMP_THRESHOLD);
        Serial.println(pendingGood ? "  -> 良品（12mm）" : "  -> 不良品（8mm）");

        armed   = false;
        leaving = false;
        axisSet(sortAxis, pendingGood ? A_GOOD : A_BAD);
        enterState(ST_SORT);
      }
      break;

    case ST_SORT:
      if (inState > T_SORT) { timeOutReset("分选"); break; }
      if (!axisDone(sortAxis)) break;

      if (!leaving) {
        leaving    = true;
        leaveStart = millis();
      }
      // [V2-4] 只有确认芯片离开检测区才计数
      if (!chipPresent) {
        if (pendingGood) goodCount++; else badCount++;
        Serial.print("统计：良品 ");
        Serial.print(goodCount);
        Serial.print("  不良品 ");
        Serial.println(badCount);
        axisSet(sortAxis, A_BLOCK);
        enterState(ST_RESET);
      } else if (millis() - leaveStart > T_LEAVE) {
        Serial.println("!! 分选超时：芯片未按时离开，本次不计数");
        axisSet(sortAxis, A_BLOCK);
        enterState(ST_RESET);
      }
      break;

    case ST_RESET:
      if (inState > T_RESET) {
        Serial.println("!! 复位超时，强制回中位");
        sortAxis.cur = A_BLOCK;
        sortAxis.tgt = A_BLOCK;
        writeAngle(A_BLOCK);
        enterState(ST_IDLE);
        break;
      }
      if (axisDone(sortAxis)) {
        enterState(ST_IDLE);
      }
      break;
  }
}
