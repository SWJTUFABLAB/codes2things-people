/*
 * 面包板分段测试程序 —— ESP32-S2 Mini 密码锁
 * ------------------------------------------------------------
 * 用法：烧录后打开串口监视器（波特率 115200），发送单字符命令：
 *   1 = LED 测试（绿灯亮灭 10 次）
 *   2 = 蜂鸣器测试（响 5 声）
 *   3 = 矩阵键盘测试（打印每个按键，按 D 退出）
 *   h = 帮助，0 = 全部关闭
 *
 * 接线与完整步骤见 breadboard_test_plan.md
 * ------------------------------------------------------------
 */

#include <Arduino.h>

#define PIN_ROW1   1
#define PIN_ROW2   2
#define PIN_ROW3   3
#define PIN_ROW4   4
#define PIN_COL1   5
#define PIN_COL2   6
#define PIN_COL3   7
#define PIN_COL4   8
#define PIN_LED_G  17
#define PIN_BUZZER 21

const uint8_t ROW_PINS[4] = {PIN_ROW1, PIN_ROW2, PIN_ROW3, PIN_ROW4};
// ★ 实物接线补偿：键盘列线 C1↔C2、C3↔C4 两两接反，这里把列序对调回来，无需重新接线
const uint8_t COL_PINS[4] = {PIN_COL2, PIN_COL1, PIN_COL4, PIN_COL3};
const char KEY_MAP[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

bool keypadMode = false;

char scanRawKey() {
  char result = 0;
  for (uint8_t r = 0; r < 4; r++) {
    for (uint8_t i = 0; i < 4; i++) {
      digitalWrite(ROW_PINS[i], (i == r) ? LOW : HIGH);
    }
    delayMicroseconds(20);
    for (uint8_t c = 0; c < 4; c++) {
      if (digitalRead(COL_PINS[c]) == LOW) {
        result = KEY_MAP[r][c];
        break;
      }
    }
    if (result) break;
  }
  for (uint8_t i = 0; i < 4; i++) digitalWrite(ROW_PINS[i], HIGH);
  return result;
}

char getKey() {
  static char lastRaw = 0;
  static char reported = 0;
  static unsigned long changedAt = 0;
  char raw = scanRawKey();
  unsigned long now = millis();
  if (raw != lastRaw) {
    lastRaw = raw;
    changedAt = now;
  }
  if (now - changedAt < 50) return 0;
  if (raw == 0) {
    reported = 0;
    return 0;
  }
  if (raw == reported) return 0;
  reported = raw;
  return raw;
}

void allOff() {
  digitalWrite(PIN_LED_G, LOW);
  digitalWrite(PIN_BUZZER, HIGH);
  keypadMode = false;
  Serial.println(F("[OK] 全部输出已关闭"));
}

void testLeds() {
  Serial.println(F("[TEST 1] 绿灯亮灭 10 次"));
  for (int i = 0; i < 10; i++) {
    digitalWrite(PIN_LED_G, HIGH);
    delay(300);
    digitalWrite(PIN_LED_G, LOW);
    delay(300);
  }
  Serial.println(F("[OK] LED 测试结束"));
}

void testBuzzer() {
  Serial.println(F("[TEST 2] 蜂鸣器响 5 声"));
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_BUZZER, LOW);
    delay(120);
    digitalWrite(PIN_BUZZER, HIGH);
    delay(250);
  }
  Serial.println(F("[OK] 蜂鸣器测试结束"));
}

void printHelp() {
  Serial.println(F("========== 面包板测试菜单 =========="));
  Serial.println(F("1 = LED 测试（绿灯亮灭 10 次）"));
  Serial.println(F("2 = 蜂鸣器测试（响 5 声）"));
  Serial.println(F("3 = 矩阵键盘测试（按 D 退出）"));
  Serial.println(F("0 = 全部关闭    h = 本帮助"));
  Serial.println(F("==================================="));
}

void setup() {
  Serial.begin(115200);
  delay(50);

  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, HIGH);

  for (uint8_t i = 0; i < 4; i++) {
    pinMode(ROW_PINS[i], OUTPUT);
    digitalWrite(ROW_PINS[i], HIGH);
  }
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(COL_PINS[i], INPUT_PULLUP);
  }

  allOff();
  printHelp();
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = (char)Serial.read();
    if (cmd == '1') testLeds();
    else if (cmd == '2') testBuzzer();
    else if (cmd == '3') {
      keypadMode = true;
      Serial.println(F("[TEST 3] 键盘测试：逐键按下，按 D 退出"));
    }
    else if (cmd == '0') allOff();
    else if (cmd == 'h' || cmd == 'H') {
      printHelp();
    }
  }

  if (keypadMode) {
    char k = getKey();
    if (k) {
      Serial.print(F("[KEY] "));
      Serial.println(k);
      if (k == 'D') {
        keypadMode = false;
        Serial.println(F("[OK] 键盘测试结束"));
      }
    }
  }
}
