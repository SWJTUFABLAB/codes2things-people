/*
 * 芯片分选机 —— 最终版（单舵机）
 *
 * 最终方案：
 *   S1 到位检测（TCRT5000 DO）      -> 判断有没有芯片停到位
 *   S2 厚度检测（TCRT5000 AO）      -> 判良品/不良品
 *   SG2 分拣舵机（SG90）            -> 良品拨左(30°)、不良品拨右(150°)、中位 90° 挡料
 *   OLED（可选）                    -> 显示累计良品/不良品数
 *
 * 判定标准（厚度法）：
 *   探头底面距台面 12mm，两种芯片本体尺寸相同，只有厚度不同。
 *   良品   厚 10mm -> 顶面离探头 2mm -> 反射强 -> 读数高
 *   不良品 厚 6mm  -> 顶面离探头 6mm -> 反射弱 -> 读数低
 *   程序连采 20 次取平均，与阈值比较。
 *
 * 状态机：
 *   待机 -> 稳定 -> 测量 -> 分选 -> 复位 -> 待机
 *   每个状态都有超时保护，超时即强制复位回中位，不会卡死。
 *
 * 接线（ESP32-S2 Mini）：
 *   S1   VCC->3.3V  GND->GND  DO->GPIO 1
 *   S2   VCC->3.3V  GND->GND  AO->GPIO 2
 *   SG2  信号->GPIO 4   红线->外部5V   棕线->电源负极（必须与开发板共地）
 *   OLED VCC->3.3V  GND->GND  SDA->GPIO 8  SCL->GPIO 9
 *
 * 依赖库：Adafruit SSD1306、Adafruit GFX Library
 *         舵机 PWM 直接用 ESP32 的 LEDC 生成，不需要 ESP32Servo
 *         （实测该库在本板上输出的 PWM 异常，导致舵机持续抖动）
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- OLED ----------------
#define OLED_W     128
#define OLED_H     64
#define OLED_ADDR  0x3C          // 不亮可试 0x3D
#define PIN_SDA    8
#define PIN_SCL    9

Adafruit_SSD1306 oled(OLED_W, OLED_H, &Wire, -1);
bool oledOk = false;

// ---------------- 引脚 ----------------
const int PIN_INPLACE = 1;       // S1 到位检测
const int PIN_BUMP    = 2;       // S2 厚度检测（ADC1）
const int PIN_SERVO   = 4;       // 分拣舵机

// ---------------- 判定参数 ----------------
const int  INPLACE_ACTIVE   = LOW;   // S1 检测到芯片时的电平
int        BUMP_THRESHOLD   = 1000;  // ★ 已标定：10mm读数1200，6mm读数800，取中点
bool       BUMP_HIGH_IS_GOOD = true; // ★ 已标定：10mm读数(1200)高于6mm读数(800)
const int  BUMP_SAMPLES     = 20;    // 采样次数

// ---------------- 角度 ----------------
const int A_BLOCK = 90;          // 中位：挡住芯片
const int A_GOOD  = 30;          // 良品道
const int A_BAD   = 150;         // 不良品道

// ---------------- 舵机 PWM（直接用 LEDC，不依赖 ESP32Servo）----------------
const int PWM_CH       = 0;      // LEDC 通道
const int PWM_FREQ     = 50;     // 舵机标准 50Hz（周期 20ms）
const int PWM_RES      = 16;     // 16 位分辨率
const int SERVO_MIN_US = 500;    // 0°   对应脉宽
const int SERVO_MAX_US = 2400;   // 180° 对应脉宽

// 角度 -> 脉宽(us) -> 占空比，写入 LEDC
void writeAngle(int deg) {
  deg = constrain(deg, 0, 180);
  long us   = SERVO_MIN_US + (long)(SERVO_MAX_US - SERVO_MIN_US) * deg / 180;
  long duty = us * ((1L << PWM_RES) - 1) / 20000;   // 20000us = 20ms 周期
  ledcWrite(PWM_CH, duty);
}

// ---------------- 时间 ----------------
const unsigned long SETTLE_MS     = 120;   // 芯片到位后先稳定再采样
const unsigned long SAMPLE_GAP_MS = 3;     // 相邻两次采样间隔
const unsigned long T_SETTLE      = 800;   // 稳定态超时
const unsigned long T_MEASURE     = 1000;  // 测量态超时
const unsigned long T_SORT        = 3000;  // 分选态超时
const unsigned long T_LEAVE       = 2000;  // 等待芯片离开的最长时间
const unsigned long T_RESET       = 2000;  // 复位态超时

// ---------------- 状态机 ----------------
enum State { ST_IDLE, ST_SETTLE, ST_MEASURE, ST_SORT, ST_RESET };

// ---------------- 舵机轴（非阻塞驱动）----------------
struct Axis {
  int           cur     = A_BLOCK;
  int           tgt     = A_BLOCK;
  int           stepDeg = 3;      // 每步 3°，60° 约 300ms
  unsigned long stepMs  = 15;
  unsigned long last    = 0;
};

Axis          sortAxis;
State         st         = ST_IDLE;
unsigned long stStart    = 0;
bool          leaving    = false;
unsigned long leaveStart = 0;
int           goodCount  = 0;
int           badCount   = 0;
long          sampleSum  = 0;
int           sampleCnt  = 0;
unsigned long lastSample = 0;

// ---------------- 舵机控制 ----------------
void axisSet(Axis &a, int target) {
  a.tgt  = target;
  a.last = millis();
}

bool axisDone(const Axis &a) {
  return a.cur == a.tgt;
}

void axisUpdate(Axis &a) {
  if (a.cur == a.tgt) return;
  if (millis() - a.last < a.stepMs) return;
  a.last = millis();
  int d = (a.tgt > a.cur) ? a.stepDeg : -a.stepDeg;
  a.cur += d;
  if ((d > 0 && a.cur > a.tgt) || (d < 0 && a.cur < a.tgt)) a.cur = a.tgt;
  writeAngle(a.cur);
}

// ---------------- 屏幕 ----------------
void showCounts() {
  if (!oledOk) return;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);

  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print("CHIP SORTER");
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
}

// 超时保护：强制回中位并回到待机
void timeOutReset(const char* where) {
  Serial.print("!! 状态超时：");
  Serial.print(where);
  Serial.println("，强制复位回中位");
  axisSet(sortAxis, A_BLOCK);
  leaving = false;
  enterState(ST_RESET);
}

void setup() {
  Serial.begin(115200);

  Wire.begin(PIN_SDA, PIN_SCL);
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (oledOk) showCounts();
  else        Serial.println("OLED 未检测到，继续运行");

  // 上拉：传感器没插或线松时不会悬空乱触发
  pinMode(PIN_INPLACE, INPUT_PULLUP);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_BUMP, ADC_11db);

  ledcSetup(PWM_CH, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_SERVO, PWM_CH);
  writeAngle(A_BLOCK);

  Serial.println("=== 芯片分选机启动（单舵机）===");
  Serial.print("阈值=");
  Serial.print(BUMP_THRESHOLD);
  Serial.print("  极性=");
  Serial.println(BUMP_HIGH_IS_GOOD ? "越近越高" : "越近越低");

  enterState(ST_IDLE);
}

void loop() {
  axisUpdate(sortAxis);

  unsigned long inState = millis() - stStart;

  switch (st) {

    // 等芯片到位
    case ST_IDLE:
      if (digitalRead(PIN_INPLACE) == INPLACE_ACTIVE) {
        enterState(ST_SETTLE);
      }
      break;

    // 先稳定 120ms，避免芯片回弹时采样
    case ST_SETTLE:
      if (inState > T_SETTLE) { timeOutReset("稳定"); break; }
      if (inState >= SETTLE_MS) {
        sampleSum  = 0;
        sampleCnt  = 0;
        lastSample = millis();
        enterState(ST_MEASURE);
      }
      break;

    // 非阻塞采样 20 次，取平均判定
    case ST_MEASURE:
      if (inState > T_MEASURE) { timeOutReset("测量"); break; }
      if (millis() - lastSample >= SAMPLE_GAP_MS) {
        lastSample = millis();
        sampleSum += analogRead(PIN_BUMP);
        sampleCnt++;
      }
      if (sampleCnt >= BUMP_SAMPLES) {
        int avg = sampleSum / BUMP_SAMPLES;
        bool good = BUMP_HIGH_IS_GOOD ? (avg > BUMP_THRESHOLD)
                                      : (avg < BUMP_THRESHOLD);

        Serial.print("S2 读数=");
        Serial.print(avg);
        Serial.print("  阈值=");
        Serial.print(BUMP_THRESHOLD);
        Serial.println(good ? "  -> 良品（10mm）" : "  -> 不良品（6mm）");

        if (good) goodCount++; else badCount++;
        showCounts();
        Serial.print("统计：良品 ");
        Serial.print(goodCount);
        Serial.print("  不良品 ");
        Serial.println(badCount);

        axisSet(sortAxis, good ? A_GOOD : A_BAD);
        leaving = false;
        enterState(ST_SORT);
      }
      break;

    // 拨向目标轨道，等芯片真正离开检测区再回位
    case ST_SORT:
      if (inState > T_SORT) { timeOutReset("分选"); break; }
      if (!axisDone(sortAxis)) break;

      if (!leaving) {
        leaving    = true;
        leaveStart = millis();
      }
      if (digitalRead(PIN_INPLACE) != INPLACE_ACTIVE
          || millis() - leaveStart > T_LEAVE) {
        axisSet(sortAxis, A_BLOCK);
        enterState(ST_RESET);
      }
      break;

    // 回中位
    case ST_RESET:
      if (inState > T_RESET) {
        // 复位也超时：直接强制回中位，转到待机，避免卡死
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
