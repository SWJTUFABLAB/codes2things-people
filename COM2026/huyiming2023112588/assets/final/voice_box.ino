/*
 * 声控助老取物盒  ·  ESP32-S2 Mini（LOLIN S2 MINI）
 * 期末创新项目：给老人 / 行动不便者放在床头的免手开盖小盒
 * 可放药片、眼镜布、小零食；拍手或按键即可开盖，5 秒后自动合上。
 *
 * ============ 接线（S2 Mini，请对照丝印）============
 *   声音模块 AO   -> GPIO2   （VCC 接 3V3，GND 接地）
 *   轻触按键      -> GPIO7   （另一端接 GND，用内部上拉，不用外接电阻）
 *   光敏电阻 LDR  -> GPIO1   （3V3 -> LDR -> GPIO1，GPIO1 -> 10kΩ -> GND）
 *   照明 LED      -> GPIO6   （串 220Ω 电阻，长脚接 GPIO 侧，短脚接 GND）
 *   舵机 信号线   -> GPIO5   （橙/黄）
 *   舵机 电源     -> 外部 5V （红）—— 不要用板子 3V3 带舵机！
 *   舵机 地       -> GND     （棕/黑，必须与外部 5V 电源共地，也要和板子 GND 相连）
 *   板载 LED      -> GPIO15  （状态灯，无需外接）
 *
 * ============ 关键提醒 ============
 *   S2 Mini 没有独立的 5V 脚，USB 的 5V 标成 VBUS，电流很小。
 *   单个 SG90 可先试接 VBUS；若一转就重启/抖动，必须换外部 5V 并共地。
 *
 * 上传：关串口监视器 -> 板型选 LOLIN S2 MINI -> USB CDC On Boot=Enabled
 *       -> 按住 BOOT 点一下 RESET 松开 -> 上传；若报 COM 口不存在，重选端口再传。
 */

#include <Arduino.h>

// ---------- 引脚定义 ----------
#define PIN_SOUND   2     // 声音模块 AO（ADC）
#define PIN_LDR     1     // 光敏电阻（ADC）
#define PIN_BTN     7     // 轻触按键（内部上拉）
#define PIN_LED     6     // 照明 LED（PWM）
#define PIN_SERVO   5     // 舵机信号（PWM）
#define PIN_BUILTIN 15    // 板载状态灯

// ---------- 可调参数（按你的实测微调）----------
#define CLAP_THRESHOLD   1800   // 拍手阈值：串口看安静值/拍手值，取中间偏上
#define CLAP_COOLDOWN    1200   // 两次拍手最小间隔 ms，防连触发
#define DARK_THRESHOLD   1200   // 光敏：低于此值算“暗”，照明才亮
#define LID_OPEN_MS      5000   // 开盖后自动合上的时间 ms

// 舵机用 50Hz、12 位 PWM（0~4095）。占空比换算：duty = 4096 * 脉宽ms / 20ms
#define SERVO_FREQ      50
#define SERVO_RES       12
#define DUTY_CLOSE      102    // 约 0.5ms -> 0°（关盖）
#define DUTY_OPEN       307    // 约 1.5ms -> 90°（开盖）
// 若盖子方向相反，把 DUTY_CLOSE 与 DUTY_OPEN 对调即可。

// ---------- 状态 ----------
enum Mode { MODE_AUTO = 0, MODE_MANUAL, MODE_LOCK, MODE_COUNT };
const char *MODE_NAME[] = {"声控+按键", "仅按键", "锁定(不开盖)"};

Mode mode = MODE_AUTO;
bool lidOpen = false;
unsigned long openAt = 0;          // 本次开盖时刻
unsigned long lastClap = 0;        // 上次拍手时刻
unsigned long lastPress = 0;       // 上次按键时刻（消抖）
unsigned long pressStart = 0;      // 按键按下时刻（判长按）
bool btnWasDown = false;

void setServo(bool open) {
  // 平滑转动：分 12 步从当前角度走到目标，避免“啪”地一下拽坏舵机
  int from = lidOpen ? DUTY_OPEN : DUTY_CLOSE;
  int to   = open   ? DUTY_OPEN : DUTY_CLOSE;
  for (int i = 1; i <= 12; i++) {
    int d = from + (to - from) * i / 12;
    ledcWrite(PIN_SERVO, d);
    delay(15);
  }
  lidOpen = open;
  if (open) openAt = millis();
  Serial.printf("[舵机] %s\n", open ? "开盖" : "合盖");
}

void openLid()  { if (!lidOpen) setServo(true); }
void closeLid() { if (lidOpen) setServo(false); }

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUILTIN, OUTPUT);

  // 舵机 PWM 初始化（Arduino-ESP32 3.x：ledcAttach(脚, 频率, 位数)）
  ledcAttach(PIN_SERVO, SERVO_FREQ, SERVO_RES);
  ledcWrite(PIN_SERVO, DUTY_CLOSE);   // 上电先合盖
  analogWrite(PIN_LED, 0);

  Serial.println("=== 声控助老取物盒 已启动 ===");
  Serial.println("模式: 0=声控+按键  1=仅按键  2=锁定");
  Serial.println("提示: 打开串口绘图器看声音值，用来校准 CLAP_THRESHOLD");
  // 上电自检：状态灯闪 3 下
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_BUILTIN, HIGH); delay(120);
    digitalWrite(PIN_BUILTIN, LOW);  delay(120);
  }
}

void loop() {
  unsigned long now = millis();

  // ---------- 1. 按键：短按开/关，长按切模式 ----------
  bool down = (digitalRead(PIN_BTN) == LOW);
  if (down && !btnWasDown) {           // 刚按下
    pressStart = now;
    btnWasDown = true;
  } else if (!down && btnWasDown) {    // 刚松开
    btnWasDown = false;
    unsigned long held = now - pressStart;
    if (held > 1500) {                 // 长按 -> 切换模式
      mode = (Mode)((mode + 1) % MODE_COUNT);
      Serial.printf("[模式] %d - %s\n", mode, MODE_NAME[mode]);
      for (int i = 0; i < (mode + 1); i++) {   // 用闪灯次数提示当前模式
        digitalWrite(PIN_BUILTIN, HIGH); delay(100);
        digitalWrite(PIN_BUILTIN, LOW);  delay(100);
      }
    } else if (now - lastPress > 300) {        // 短按 -> 开/关盖
      lastPress = now;
      if (mode != MODE_LOCK) {
        if (lidOpen) closeLid(); else openLid();
      } else {
        Serial.println("[锁定] 按键无效，长按可切模式");
      }
    }
  }

  // ---------- 2. 拍手：声音超过阈值触发开盖 ----------
  int sound = analogRead(PIN_SOUND);
  if (mode == MODE_AUTO && sound > CLAP_THRESHOLD &&
      now - lastClap > CLAP_COOLDOWN) {
    lastClap = now;
    Serial.printf("[拍手] 声音=%d -> 开盖\n", sound);
    openLid();                          // 拍手只负责开，关盖交给按键或自动
  }

  // ---------- 3. 照明：开盖且环境暗时点亮，越暗越亮 ----------
  int light = analogRead(PIN_LDR);
  if (lidOpen && light < DARK_THRESHOLD) {
    int bri = map(light, 0, DARK_THRESHOLD, 255, 60);
    analogWrite(PIN_LED, constrain(bri, 60, 255));
  } else {
    analogWrite(PIN_LED, 0);
  }

  // ---------- 4. 自动合盖 ----------
  if (lidOpen && now - openAt > LID_OPEN_MS) {
    Serial.println("[定时] 5 秒到，自动合盖");
    closeLid();
  }

  // ---------- 5. 状态灯：开盖常亮，关盖慢闪 ----------
  if (lidOpen) {
    digitalWrite(PIN_BUILTIN, HIGH);
  } else {
    digitalWrite(PIN_BUILTIN, (now % 1000) < 150 ? HIGH : LOW);
  }

  // ---------- 6. 串口输出（采样值，用于校准阈值）----------
  // 想看波形：打开 IDE 右上角「串口绘图器」
  Serial.printf("声音=%d  光强=%d  盖=%s  模式=%d\n",
                sound, light, lidOpen ? "开" : "关", mode);
  delay(30);
}
