/*
 * 三角洲小保险箱 —— 一键全量自检程序 (full_test.ino)
 * ------------------------------------------------------------
 * 用法：所有元件一次接好（见 full_wiring.svg / full_test_plan.md），
 *       烧录本程序后上电，无需发送任何串口命令，自动依次测试：
 *         1) 板载 LED (GPIO15) 闪 3 次
 *         2) 外接绿灯 (GPIO17) 亮灭 5 次
 *         3) 有源蜂鸣器 (GPIO21) 响 5 声
 *         4) 矩阵键盘：按串口提示依次按完 16 个键，自动核对
 *       全部通过打印 ALL PASS。波特率 115200。
 *
 * 接线与正式程序完全一致，测完直接换成 safe_password_lock.ino 即可。
 * ------------------------------------------------------------
 */

#include <Arduino.h>

// ==================== 引脚定义（与正式程序一致） ====================
#define PIN_ROW1     1
#define PIN_ROW2     2
#define PIN_ROW3     3
#define PIN_ROW4     4
#define PIN_COL1     5
#define PIN_COL2     6
#define PIN_COL3     7
#define PIN_COL4     8
#define PIN_LED_G    17
#define PIN_BUZZER   21
#define PIN_BOARD_LED 15

const uint8_t ROW_PINS[4] = {PIN_ROW1, PIN_ROW2, PIN_ROW3, PIN_ROW4};
// ★ 实物接线补偿：键盘列线 C1↔C2、C3↔C4 两两接反，这里把列序对调回来，无需重新接线
const uint8_t COL_PINS[4] = {PIN_COL2, PIN_COL1, PIN_COL4, PIN_COL3};
const char KEY_MAP[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

// 引导顺序：按键盘物理位置从上到下、从左到右，用户最顺手
const char KEY_ORDER[] = "123A456B789C*0#D";
const uint8_t KEY_COUNT = sizeof(KEY_ORDER) - 1;

uint8_t keyIndex = 0;
bool keyPhase = false;

// ==================== 矩阵键盘扫描 ====================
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
  if (raw != lastRaw) { lastRaw = raw; changedAt = now; }
  if (now - changedAt < 50) return 0;
  if (raw == 0) { reported = 0; return 0; }
  if (raw == reported) return 0;
  reported = raw;
  return raw;
}

// ==================== 输出辅助 ====================
void beep(uint16_t ms) {
  digitalWrite(PIN_BUZZER, LOW);   // 低电平响
  delay(ms);
  digitalWrite(PIN_BUZZER, HIGH);
}

void setLed(bool green) {
  digitalWrite(PIN_LED_G, green ? HIGH : LOW);
}

void promptKey() {
  if (keyIndex < KEY_COUNT) {
    Serial.printf("[KEY] 请按第 %d/%d 个键: %c\n",
                  keyIndex + 1, KEY_COUNT, KEY_ORDER[keyIndex]);
  }
}

void celebrate() {
  for (int i = 0; i < 3; i++) {
    setLed(true);  beep(60); delay(140);
    setLed(false); delay(200);
  }
}

// ==================== 初始化：自动跑完前 3 项 ====================
void setup() {
  Serial.begin(115200);
  delay(50);

  pinMode(PIN_BOARD_LED, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, HIGH);   // 先关，低电平响
  setLed(false);
  digitalWrite(PIN_BOARD_LED, LOW);

  for (uint8_t i = 0; i < 4; i++) {
    pinMode(ROW_PINS[i], OUTPUT);
    digitalWrite(ROW_PINS[i], HIGH);
  }
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(COL_PINS[i], INPUT_PULLUP);
  }

  Serial.println(F("========== 一键全量自检开始 =========="));

  // ---- 1) 板载 LED ----
  Serial.println(F("[1/4] 板载 LED (GPIO15) 闪 3 次"));
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_BOARD_LED, HIGH); delay(250);
    digitalWrite(PIN_BOARD_LED, LOW);  delay(250);
  }
  Serial.println(F("[1/4] OK  -> 主控与 USB 正常"));

  // ---- 2) 外接 LED ----
  Serial.println(F("[2/4] 绿灯亮灭 5 次"));
  for (int i = 0; i < 5; i++) {
    setLed(true);  delay(250);
    setLed(false); delay(250);
  }
  Serial.println(F("[2/4] OK  -> 绿灯与 220R 限流支路正常"));

  // ---- 3) 蜂鸣器 ----
  Serial.println(F("[3/4] 蜂鸣器响 5 声"));
  for (int i = 0; i < 5; i++) { beep(120); delay(200); }
  Serial.println(F("[3/4] OK  -> 蜂鸣器极性与 GPIO21 正常"));

  // ---- 4) 键盘引导 ----
  Serial.println(F("[4/4] 键盘：按串口提示依次按完 16 个键"));
  keyIndex = 0;
  keyPhase = true;
  promptKey();
}

// ==================== 主循环：键盘引导核对 ====================
void loop() {
  if (!keyPhase) return;

  char k = getKey();
  if (!k) return;

  if (k == KEY_ORDER[keyIndex]) {
    Serial.printf("[KEY] 正确: %c\n", k);
    beep(40);                 // 按对短滴一声
    keyIndex++;
    if (keyIndex >= KEY_COUNT) {
      keyPhase = false;
      Serial.println(F("[4/4] OK  -> 16 键全部正确"));
      Serial.println(F("========== ALL PASS 全部通过 =========="));
      celebrate();
    } else {
      promptKey();
    }
  } else {
    Serial.printf("[KEY] 按错了: %c （应为 %c），请重按\n",
                  k, KEY_ORDER[keyIndex]);
    beep(350);                // 按错长鸣一声
  }
}
