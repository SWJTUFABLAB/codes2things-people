/*
 * 综合应用作业：光控小夜灯 SmartNightLight
 * 课程：从代码到实物 · 第五讲 嵌入式计算机
 *
 * 作业要求（课件 P37）：使用微动开关、光敏电阻、LED 灯中的至少 2 个，
 * 制作一个综合的小装置。本作业三个都用上了：
 *   光敏电阻 —— 模拟输入 analogRead()，读环境亮度
 *   微动开关 —— 数字输入 digitalRead()，切换工作模式
 *   LED      —— 模拟输出 analogWrite()，按环境亮度平滑调光
 *
 * ── 硬件连接（ESP32-S2 Mini / ESP32-C3 均可，改下面三个引脚宏即可）──
 *   LED：GPIO15（S2 Mini 板载 LED 也是 15；外接 LED 请串 220Ω 到 GND）
 *   光敏电阻 5516 与 10kΩ 分压：
 *        3V3 ── 光敏电阻 ──┬── 10kΩ ── GND
 *                          └── GPIO1（A0，12 位 ADC）
 *        环境越亮，光敏阻值越小，GPIO1 电压越高，采样值越大
 *   微动开关：GPIO33 ── 开关 ── GND（启用内部上拉，按下读到低电平）
 *
 * ── 三种模式（短按微动开关循环切换）──
 *   0 自动：环境越暗越亮，最暗处全亮，光线充足时熄灭
 *   1 常亮：固定满亮度
 *   2 关闭：彻底熄灭
 *
 * ── 串口监视器 ──
 *   115200 波特率，每 200 ms 打印一次：光敏采样值 / 当前模式 / 输出亮度
 *
 * 作者：熊聃　学号 2023112515　2026-12-08
 */

// ===== 引脚定义 =====
#define PIN_LED     15   // LED，PWM 输出
#define PIN_LIGHT   1    // 光敏电阻分压点，ADC 输入
#define PIN_BUTTON  33   // 微动开关，数字输入（内部上拉）

// ===== 参数 =====
const int  PWM_MAX    = 1023;  // analogWriteResolution(10) 的上限
const int  TH_DARK    = 600;   // 采样值低于此值＝环境很暗，开始点灯
const int  TH_BRIGHT  = 2200;  // 采样值高于此值＝环境够亮，完全熄灭
const unsigned long DEBOUNCE_MS = 30;    // 按键消抖
const unsigned long PRINT_MS    = 200;   // 串口打印间隔

// ===== 状态变量 =====
int  mode          = 0;        // 0 自动 / 1 常亮 / 2 关闭
int  brightness    = 0;        // 当前实际输出亮度（平滑用）
int  lastReading   = 0;        // 上一次按键电平
bool stableState   = HIGH;     // 消抖后的按键状态
unsigned long lastChangeTime = 0;
unsigned long lastPrintTime  = 0;

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  analogWriteResolution(10);   // 10 位 PWM，0-1023
  analogReadResolution(12);    // 12 位 ADC，0-4095
  Serial.begin(115200);
  Serial.println();
  Serial.println("SmartNightLight ready. 短按开关切换：自动 / 常亮 / 关闭");
}

// 读一次环境亮度（越大越亮）
int readLight() {
  return analogRead(PIN_LIGHT);
}

// 按键消抖：返回 true 表示检测到一次「按下」
bool buttonPressed() {
  int reading = digitalRead(PIN_BUTTON);
  bool pressed = false;

  if (reading != lastReading) {
    lastChangeTime = millis();
  }
  if ((millis() - lastChangeTime) > DEBOUNCE_MS) {
    if (reading != stableState) {
      stableState = reading;
      if (stableState == LOW) {   // 上拉接法：按下为低电平
        pressed = true;
      }
    }
  }
  lastReading = reading;
  return pressed;
}

void loop() {
  // 1) 按键：切换模式
  if (buttonPressed()) {
    mode = (mode + 1) % 3;
    Serial.print("switch mode -> ");
    Serial.println(mode);
  }

  // 2) 根据模式算出目标亮度
  int light = readLight();
  int target = 0;

  if (mode == 0) {
    // 自动：把 [TH_DARK, TH_BRIGHT] 映射到 [满亮, 熄灭]
    if (light <= TH_DARK) {
      target = PWM_MAX;
    } else if (light >= TH_BRIGHT) {
      target = 0;
    } else {
      target = map(light, TH_DARK, TH_BRIGHT, PWM_MAX, 0);
    }
  } else if (mode == 1) {
    target = PWM_MAX;
  } else {
    target = 0;
  }

  // 3) 平滑过渡，避免亮度跳变（呼吸感）
  brightness += (target - brightness) / 4;
  if (abs(target - brightness) < 6) {
    brightness = target;
  }
  analogWrite(PIN_LED, brightness);

  // 4) 串口打印状态
  if (millis() - lastPrintTime >= PRINT_MS) {
    lastPrintTime = millis();
    Serial.print("light=");
    Serial.print(light);
    Serial.print("  mode=");
    Serial.print(mode);
    Serial.print("  pwm=");
    Serial.println(brightness);
  }

  delay(5);
}
