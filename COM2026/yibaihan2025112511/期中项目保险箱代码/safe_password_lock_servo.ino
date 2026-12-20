/*
 * 三角洲小保险箱 —— ESP32-S2 Mini 密码锁 + SG90 旋转门闩（终版）
 * ------------------------------------------------------------
 * 硬件：LOLIN/WEMOS S2 Mini + 4x4 薄膜矩阵键盘 + 绿色 5mm LED
 *       + 220R 电阻×1 + TMB12A05 有源蜂鸣器 + SG90 舵机（横装驱动门搭把手）
 *
 * 接线（点对点硬接线，不用面包板；详见 handle_latch_wiring.svg / handle_latch_guide.md）：
 *   键盘行 R1~R4 -> GPIO 1, 2, 3, 4
 *   键盘列 C1~C4 -> GPIO 5, 6, 7, 8   (内部上拉，无需外接电阻)
 *   ★ 实物列线接反：C1↔C2、C3↔C4 交叉，代码已用 COL_PINS 对调补偿，无需重接线
 *   绿灯         -> GPIO17 经 220R 到 LED 正极，负极接 GND
 *   蜂鸣器       -> 正极接 3V3，负极接 GPIO21  (低电平响)
 *   SG90 舵机    -> 信号(橙/黄) GPIO33；V+(红) 接板子 VBUS；GND(棕) 接板子 GND
 *                   ★ 舵机 V+ 绝不接 3V3；USB 用 5V/2A 充电头 ★
 *                   ★ VBUS↔GND 并 470–1000µF 电容稳压，否则舵机启动会重启 ★
 *
 * 旋转门闩：舵机轴垂直安装，轴上粘/拧一片门闩片；门框内侧贴一小挡块（卡扣）。
 *   上锁 = 门闩片转到挡块下方卡住箱盖；开锁 = 转到让开位置，箱盖可掀开。
 *   两个角度按实际机构用 servo_calibrate 工具校准后填入下面的宏。
 *
 * 键盘：0~9 输入；A/# 确认；B 退格；D/* 清空或上锁；C 解锁后改密码
 * 默认密码 1234，存 NVS 掉电不丢；错 3 次锁 30 秒；解锁 20 秒自动上锁。
 * ------------------------------------------------------------
 */

#include <Arduino.h>
#include <Preferences.h>
#if __has_include(<esp32-hal.h>)
  #include <esp32-hal.h>
#endif
#ifndef ESP_ARDUINO_VERSION_MAJOR
  #define ESP_ARDUINO_VERSION_MAJOR 2
#endif

// ==================== 可配置参数 ====================
#define DEFAULT_PASSWORD       "1234"
#define FORCE_DEFAULT_PASSWORD 0       // 改 1 烧一次可恢复默认密码，之后再改回 0
#define PWD_MIN_LEN            4
#define PWD_MAX_LEN            8
#define MAX_WRONG              3
#define LOCKOUT_MS             30000UL
#define AUTO_RELOCK_MS         20000UL

// ==================== 舵机 / 旋转门闩配置 ====================
#define SERVO_ENABLED          1       // 终版固定启用
#define PIN_SERVO              33

// ★ 按你的门闩机构校准这两个角度（用 servo_calibrate 工具）
#define SERVO_LOCK_ANGLE       15      // 上锁角度：门闩片卡住挡块
#define SERVO_UNLOCK_ANGLE     105     // 开锁角度：门闩片让开

// 舵机脉宽标定（SG90 常用范围；若转动不到位可微调这两个值）
#define SERVO_US_MIN           500     // 0°   对应脉宽(us)
#define SERVO_US_MAX           2400    // 180° 对应脉宽(us)

// 转动手感：每步角度、每步延时（毫秒）。数值越小越慢越安全
#define SERVO_STEP_DEG         3
#define SERVO_STEP_DELAY_MS    18

// PWM 底层参数（一般不用改）
#define SERVO_PWM_FREQ         50
#define SERVO_PWM_RES          14
#define SERVO_PWM_CHANNEL      7

// ==================== 其他引脚 ====================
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
//   （现象：按2得1、按1得2、按3得A、按A得3、按5得4、按9得C —— 正是这两对列交叉的表现）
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

// ==================== 舵机 PWM 驱动（不依赖第三方库） ====================
static int servoAngle = SERVO_LOCK_ANGLE;   // 记录当前角度

static uint32_t usToDuty(uint16_t us) {
  // 20ms 周期，满量程 = 2^RES - 1
  return (uint32_t)us * ((1UL << SERVO_PWM_RES) - 1UL) / 20000UL;
}

static void servoWriteUs(uint16_t us) {
  uint32_t duty = usToDuty(us);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_SERVO, duty);                       // 3.x：用 pin
#else
  ledcWrite(SERVO_PWM_CHANNEL, duty);               // 2.x：用 channel
#endif
}

static void servoWriteAngle(int angle) {
  if (angle < 0) angle = 0;
  if (angle > 180) angle = 180;
  uint16_t us = SERVO_US_MIN +
                (uint16_t)((uint32_t)angle * (SERVO_US_MAX - SERVO_US_MIN) / 180UL);
  servoWriteUs(us);
}

static void servoAttach() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_SERVO, SERVO_PWM_FREQ, SERVO_PWM_RES);
#else
  ledcSetup(SERVO_PWM_CHANNEL, SERVO_PWM_FREQ, SERVO_PWM_RES);
  ledcAttachPin(PIN_SERVO, SERVO_PWM_CHANNEL);
#endif
}

// 平滑转到目标角度（逐小步，避免猛地撞门闩）
static void moveServoTo(int target) {
  if (!SERVO_ENABLED) return;
  if (target < 0) target = 0;
  if (target > 180) target = 180;
  if (target == servoAngle) return;

  int dir = (target > servoAngle) ? 1 : -1;
  while (servoAngle != target) {
    int next = servoAngle + dir * SERVO_STEP_DEG;
    if ((dir > 0 && next > target) || (dir < 0 && next < target)) next = target;
    servoWriteAngle(next);
    servoAngle = next;
    delay(SERVO_STEP_DELAY_MS);
  }
  Serial.printf("[SERVO] 门闩转到 %d°\n", servoAngle);
}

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

// ==================== 蜂鸣器与指示灯 ====================
void beep(uint16_t ms) { beepUntil = millis() + ms; }
void beepKey()   { beep(25); }
void beepOk()    { beep(70); delay(70); beep(70); delay(70); beep(130); }
void beepBad()   { beep(420); delay(470); }
void beepClick() { beep(60); delay(60); beep(60); }

void updateBuzzer() {
  bool on = (millis() < beepUntil);
  if (!on && state == ST_LOCKOUT) {
    on = ((millis() / 350UL) % 2UL) == 0UL;
  }
  digitalWrite(PIN_BUZZER, on ? LOW : HIGH);
}

// 只有一盏绿灯，用亮/灭/闪烁频率区分状态（替代原来的红+绿两灯）：
//   上锁待机  = 每 1s 慢闪一下（系统活着，等待输入）
//   已开锁    = 常亮；最后 5 秒快闪提醒即将自动上锁
//   改密码中  = 每 400ms 中速闪
//   锁定报警  = 每 150ms 快闪（蜂鸣器同步间歇响）
void updateLeds() {
  bool green = false;
  unsigned long t = millis();
  switch (state) {
    case ST_LOCKED:           green = ((t / 1000UL) % 2UL) == 0UL &&
                                      (t % 1000UL) < 200UL; break;  // 慢闪一下
    case ST_OPEN:
      green = true;
      if (openUntil && (openUntil - t) < 5000UL) {
        green = ((t / 250UL) % 2UL) == 0UL;                          // 快闪提醒
      }
      break;
    case ST_CHANGE_CURRENT:
    case ST_CHANGE_NEW:
    case ST_CHANGE_CONFIRM:   green = ((t / 400UL) % 2UL) == 0UL; break;  // 中速闪
    case ST_LOCKOUT:          green = ((t / 150UL) % 2UL) == 0UL; break;  // 快闪报警
  }
  digitalWrite(PIN_LED_G, green ? HIGH : LOW);
}

// ==================== 门闩执行器 ====================
void lockActuator()   { moveServoTo(SERVO_LOCK_ANGLE); }
void unlockActuator() { moveServoTo(SERVO_UNLOCK_ANGLE); }

// ==================== 状态切换 ====================
void doLock() {
  state = ST_LOCKED;
  inputBuf = "";
  openUntil = 0;
  beepClick();
  lockActuator();                 // 门闩卡入挡块，真正锁住
  updateLeds();
  Serial.println(F("[LOCK] 已上锁（门闩卡入）"));
}

void goOpen() {
  state = ST_OPEN;
  inputBuf = "";
  wrongCount = 0;
  openUntil = millis() + AUTO_RELOCK_MS;
  unlockActuator();               // 门闩让开，箱盖可掀开
  beepOk();
  updateLeds();
  Serial.println(F("[OPEN] 密码正确，门闩已让开"));
}

void goLockout() {
  state = ST_LOCKOUT;
  inputBuf = "";
  lockoutUntil = millis() + LOCKOUT_MS;
  lockActuator();                 // 锁定期间确保门闩处于上锁位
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
      if (inputBuf.length() == password.length() && inputBuf == password) {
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
  if (state == ST_LOCKOUT) return;

  if (k == 'B') {
    if (inputBuf.length() > 0) inputBuf.remove(inputBuf.length() - 1);
    return;
  }
  if (k == 'D' || k == '*') {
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
  if (k >= '0' && k <= '9') {
    if (inputBuf.length() < PWD_MAX_LEN) inputBuf += k;
    return;
  }
  if (k == 'A' || k == '#') { handleEnter(); return; }
  if (k == 'C') {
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
  digitalWrite(PIN_BUZZER, HIGH);

  for (uint8_t i = 0; i < 4; i++) {
    pinMode(ROW_PINS[i], OUTPUT);
    digitalWrite(ROW_PINS[i], HIGH);
  }
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(COL_PINS[i], INPUT_PULLUP);
  }

  // 舵机初始化：上电立即归位到上锁角度（不扫动，避免通电瞬间乱转撞机构）
  servoAttach();
  servoWriteAngle(SERVO_LOCK_ANGLE);
  servoAngle = SERVO_LOCK_ANGLE;
  delay(400);                     // 等舵机走到位

  prefs.begin("safe", false);
#if FORCE_DEFAULT_PASSWORD
  prefs.putString("pwd", DEFAULT_PASSWORD);
#endif
  password = prefs.getString("pwd", DEFAULT_PASSWORD);
  if (password.length() < PWD_MIN_LEN || password.length() > PWD_MAX_LEN) {
    password = DEFAULT_PASSWORD;
  }

  Serial.println(F("=== 保险箱密码锁启动（舵机门闩版）==="));
  Serial.printf("密码长度 %d 位；首次默认 %s，解锁后按 C 修改\n",
                password.length(), DEFAULT_PASSWORD);
  Serial.printf("门闩角度：上锁 %d° / 开锁 %d°\n",
                SERVO_LOCK_ANGLE, SERVO_UNLOCK_ANGLE);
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
