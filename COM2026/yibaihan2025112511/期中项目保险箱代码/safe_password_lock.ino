/*
 * 三角洲小保险箱 —— ESP32-S2 Mini 密码锁
 * ------------------------------------------------------------
 * 硬件：LOLIN/WEMOS S2 Mini + 4x4 薄膜矩阵键盘 + 绿色 5mm LED
 *       + 220R 电阻 + TMB12A05 有源蜂鸣器（可选 SG90 舵机）
 *
 * 接线（详见 README.md / wiring.svg）：
 *   键盘行 R1~R4 -> GPIO 1, 2, 3, 4
 *   键盘列 C1~C4 -> GPIO 5, 6, 7, 8   (内部上拉，无需外接电阻)
 *   绿灯         -> GPIO 17 经 220R 到 LED 正极，负极接 GND
 *   蜂鸣器       -> 正极接 3V3，负极接 GPIO 21  (低电平响)
 *   舵机(可选)   -> 信号 GPIO 33，5V 接 VBUS，GND 共地
 *
 * 键盘功能：
 *   0~9 数字   A 或 # 确认   B 退格   D 或 * 清空/上锁
 *   C 修改密码（仅在解锁状态下有效）
 *
 * 默认密码 1234，解锁后按 C 可修改，密码保存在 NVS，掉电不丢失。
 * 连续 3 次错误锁定 30 秒；解锁 20 秒后自动上锁。
 * ------------------------------------------------------------
 */

#include <Arduino.h>
#include <Preferences.h>

// ==================== 可配置参数 ====================
#define DEFAULT_PASSWORD       "1234"   // 首次烧录的默认密码
#define FORCE_DEFAULT_PASSWORD 0       // 改为 1 可强制恢复默认密码（烧录一次后记得改回 0）
#define PWD_MIN_LEN            4
#define PWD_MAX_LEN            8
#define MAX_WRONG              3
#define LOCKOUT_MS             30000UL
#define AUTO_RELOCK_MS         20000UL
#define USE_SERVO              0       // 有舵机并想真正带动锁舌时改为 1

// ==================== 引脚定义 ====================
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
#define PIN_SERVO  33

#if USE_SERVO
  #include <ESP32Servo.h>
  Servo lockServo;
  #define SERVO_LOCK_ANGLE    0
  #define SERVO_UNLOCK_ANGLE  90
#endif

// ==================== 全局状态 ====================
enum LockState {
  ST_LOCKED,
  ST_OPEN,
  ST_CHANGE_CURRENT,
  ST_CHANGE_NEW,
  ST_CHANGE_CONFIRM,
  ST_LOCKOUT
};

const uint8_t ROW_PINS[4] = {PIN_ROW1, PIN_ROW2, PIN_ROW3, PIN_ROW4};
// ★ 实物接线补偿：键盘列线 C1↔C2、C3↔C4 两两接反，这里把列序对调回来，无需重新接线
const uint8_t COL_PINS[4] = {PIN_COL2, PIN_COL1, PIN_COL4, PIN_COL3};
const char KEY_MAP[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

Preferences prefs;
LockState state = ST_LOCKED;
String password = DEFAULT_PASSWORD;
String newPassword;
String inputBuf;
uint8_t wrongCount = 0;
unsigned long lockoutUntil = 0;
unsigned long openUntil = 0;
unsigned long beepUntil = 0;

// ==================== 矩阵键盘扫描 ====================
// 逐行输出低电平，列用 INPUT_PULLUP 读取；按下时对应列被拉低。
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

// 50ms 消抖，一次按压只返回一个键值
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

// ==================== 蜂鸣器与指示灯 ====================
// 有源蜂鸣器：正极接 3V3、负极接 GPIO，输出 LOW 时发声。
void beep(uint16_t ms) {
  beepUntil = millis() + ms;
}

void beepKey()   { beep(25); }
void beepOk()    { beep(70); delay(70); beep(70); delay(70); beep(130); }
void beepBad()   { beep(420); delay(470); }
void beepClick() { beep(60); delay(60); beep(60); }

void updateBuzzer() {
  bool on = (millis() < beepUntil);
  if (!on && state == ST_LOCKOUT) {
    on = ((millis() / 350UL) % 2UL) == 0UL;   // 锁定期间歇报警
  }
  digitalWrite(PIN_BUZZER, on ? LOW : HIGH);
}

// 只有一盏绿灯，用亮/灭/闪烁频率区分状态：
//   上锁待机=每1s慢闪一下；已开锁=常亮(最后5秒快闪)；改密码=中速闪；锁定报警=快闪
void updateLeds() {
  bool green = false;
  unsigned long t = millis();

  switch (state) {
    case ST_LOCKED:
      green = ((t / 1000UL) % 2UL) == 0UL && (t % 1000UL) < 200UL;
      break;
    case ST_OPEN:
      green = true;
      if (openUntil && (openUntil - t) < 5000UL) {
        green = ((t / 250UL) % 2UL) == 0UL;   // 最后 5 秒闪烁提醒
      }
      break;
    case ST_CHANGE_CURRENT:
    case ST_CHANGE_NEW:
    case ST_CHANGE_CONFIRM:
      green = ((t / 400UL) % 2UL) == 0UL;
      break;
    case ST_LOCKOUT:
      green = ((t / 150UL) % 2UL) == 0UL;
      break;
  }

  digitalWrite(PIN_LED_G, green ? HIGH : LOW);
}

// ==================== 锁舌执行器（可选舵机） ====================
void lockActuator() {
#if USE_SERVO
  lockServo.write(SERVO_LOCK_ANGLE);
#endif
}

void unlockActuator() {
#if USE_SERVO
  lockServo.write(SERVO_UNLOCK_ANGLE);
#endif
}

// ==================== 状态切换 ====================
void doLock() {
  state = ST_LOCKED;
  inputBuf = "";
  openUntil = 0;
  lockActuator();
  beepClick();
  Serial.println(F("[LOCK] 已上锁"));
}

void goOpen() {
  state = ST_OPEN;
  inputBuf = "";
  wrongCount = 0;
  openUntil = millis() + AUTO_RELOCK_MS;
  unlockActuator();
  beepOk();
  Serial.println(F("[OPEN] 密码正确，已解锁"));
}

void goLockout() {
  state = ST_LOCKOUT;
  inputBuf = "";
  lockoutUntil = millis() + LOCKOUT_MS;
  Serial.printf("[LOCKOUT] 连续 %d 次错误，锁定 %lu 秒\n",
                MAX_WRONG, LOCKOUT_MS / 1000UL);
}

void wrongPassword() {
  inputBuf = "";
  wrongCount++;
  beepBad();
  Serial.printf("[ERR] 密码错误 (%d/%d)\n", wrongCount, MAX_WRONG);
  if (wrongCount >= MAX_WRONG) goLockout();
}

void savePassword(const String &pwd) {
  prefs.putString("pwd", pwd);
  password = pwd;
}

// ==================== 按键处理 ====================
void handleEnter() {
  switch (state) {
    case ST_LOCKED:
      if (inputBuf.length() != password.length()) {
        wrongPassword();
      } else if (inputBuf == password) {
        goOpen();
      } else {
        wrongPassword();
      }
      break;

    case ST_CHANGE_CURRENT:
      if (inputBuf == password) {
        inputBuf = "";
        state = ST_CHANGE_NEW;
        beep(70);
        Serial.println(F("[PWD] 验证通过，请输入新密码"));
      } else {
        inputBuf = "";
        state = ST_OPEN;
        beepBad();
        Serial.println(F("[PWD] 当前密码错误，已取消修改"));
      }
      break;

    case ST_CHANGE_NEW:
      if (inputBuf.length() < PWD_MIN_LEN) {
        beepBad();
      } else {
        newPassword = inputBuf;
        inputBuf = "";
        state = ST_CHANGE_CONFIRM;
        beep(70);
        Serial.println(F("[PWD] 请再输入一次新密码"));
      }
      break;

    case ST_CHANGE_CONFIRM:
      if (inputBuf == newPassword) {
        savePassword(newPassword);
        inputBuf = "";
        state = ST_OPEN;
        beepOk();
        Serial.println(F("[PWD] 密码修改成功并已保存"));
      } else {
        inputBuf = "";
        state = ST_OPEN;
        beepBad();
        Serial.println(F("[PWD] 两次输入不一致，已取消修改"));
      }
      break;

    default:
      break;
  }
}

void processKey(char k) {
  beepKey();

  if (state == ST_LOCKOUT) return;   // 锁定期忽略所有按键

  if (k == 'B') {                     // 退格
    if (inputBuf.length() > 0) inputBuf.remove(inputBuf.length() - 1);
    return;
  }

  if (k == 'D' || k == '*') {         // 清空 / 上锁 / 取消
    if (state == ST_OPEN) {
      doLock();
    } else if (state == ST_LOCKED) {
      inputBuf = "";
    } else {
      state = ST_OPEN;
      inputBuf = "";
      beepClick();
      Serial.println(F("[PWD] 已取消修改密码"));
    }
    return;
  }

  if (k >= '0' && k <= '9') {         // 数字输入
    if (inputBuf.length() < PWD_MAX_LEN) inputBuf += k;
    return;
  }

  if (k == 'A' || k == '#') {         // 确认
    handleEnter();
    return;
  }

  if (k == 'C') {                     // 修改密码
    if (state == ST_OPEN) {
      inputBuf = "";
      state = ST_CHANGE_CURRENT;
      beep(80);
      Serial.println(F("[PWD] 请输入当前密码，然后按 A 确认"));
    } else {
      beepBad();
    }
    return;
  }
}

// ==================== 初始化与主循环 ====================
void setup() {
  Serial.begin(115200);
  delay(50);

  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, HIGH);     // 蜂鸣器默认关闭

  for (uint8_t i = 0; i < 4; i++) {
    pinMode(ROW_PINS[i], OUTPUT);
    digitalWrite(ROW_PINS[i], HIGH);
  }
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(COL_PINS[i], INPUT_PULLUP);
  }

#if USE_SERVO
  lockServo.attach(PIN_SERVO);
  lockServo.write(SERVO_LOCK_ANGLE);
#endif

  prefs.begin("safe", false);
#if FORCE_DEFAULT_PASSWORD
  prefs.putString("pwd", DEFAULT_PASSWORD);
#endif
  password = prefs.getString("pwd", DEFAULT_PASSWORD);
  if (password.length() < PWD_MIN_LEN || password.length() > PWD_MAX_LEN) {
    password = DEFAULT_PASSWORD;
  }

  Serial.println(F("=== 保险箱密码锁启动 ==="));
  Serial.printf("密码长度 %d 位，首次使用默认 %s，解锁后按 C 修改\n",
                password.length(), DEFAULT_PASSWORD);
  doLock();
}

void loop() {
  unsigned long now = millis();

  if (state == ST_LOCKOUT && now >= lockoutUntil) {
    wrongCount = 0;
    state = ST_LOCKED;
    inputBuf = "";
    beepClick();
    Serial.println(F("[LOCKOUT] 锁定结束，可重新输入"));
  }

  if ((state == ST_OPEN || state == ST_CHANGE_CURRENT ||
       state == ST_CHANGE_NEW || state == ST_CHANGE_CONFIRM) &&
      now >= openUntil) {
    doLock();
    Serial.println(F("[AUTO] 超时自动上锁"));
  }

  char k = getKey();
  if (k) {
    Serial.printf("[KEY] %c\n", k);
    processKey(k);
  }

  updateLeds();
  updateBuzzer();
}
