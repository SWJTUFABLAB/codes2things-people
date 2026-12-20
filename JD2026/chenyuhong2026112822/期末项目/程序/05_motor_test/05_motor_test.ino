// 05_motor_test.ino
// S2 Mini · B3040M 开环测试：PWM + DIR + FG + 急停分压检测
//
// 接线：
//   B3040M 红 -> 急停 NC -> 12V 主节点；黑 -> GND
//   蓝 PWM -> GPIO5；黄 DIR -> GPIO6；绿 FG -> GPIO7
//   急停分压检测（可选）：电机 12V 节点(急停后) -> 100k -> GPIO14 -> 33k -> GND
//   XL1509 的 5V 必须在急停之前取电（控制侧不能断），否则 GPIO14 检测不到
//
// 串口 115200 命令：
//   P 0~1023   设置 PWM 占空比（P 0 停；20%/50% 可测 P 204 / P 512）
//   D 0 / D 1  设置方向
//   S          停电机并清急停锁存
//   Z          fgTotal 清零（手转 10 圈标 FG_PPR）
//   ?          帮助
//
// 注意：如果还没有接 100k/33k 分压，把 HAS_ESTOP 改成 0，避免 GPIO14 悬空误报。

#include <Arduino.h>

#define HAS_ESTOP       1
#define ESTOP_PIN       14
#define ESTOP_ACTIVE_LOW 1

#define PIN_MOTOR_PWM   5
#define PIN_MOTOR_DIR   6
#define PIN_MOTOR_FG    7
#define PIN_BUZZER      21   // 备用，不在此测试中使用

#define MOTOR_PWM_FREQ  20000
#define MOTOR_PWM_BITS  10
#define FG_PPR          1    // 先按 1；手转标定后改

static volatile uint32_t fgTotal = 0;
static uint32_t lastFgTotal = 0;
static uint32_t lastSampleMs = 0;
static uint32_t lastPrintMs = 0;
static uint16_t motorDuty = 0;
static bool motorDir = true;
static bool estopLatched = false;
static float fgRpm = 0.0f;

static char lineBuf[48];
static uint8_t lineLen = 0;

static void IRAM_ATTR fgIsr() {
  fgTotal = fgTotal + 1;
}

static bool estopPressed() {
#if HAS_ESTOP
  int v = digitalRead(ESTOP_PIN);
#if ESTOP_ACTIVE_LOW
  return v == LOW;
#else
  return v == HIGH;
#endif
#else
  return false;
#endif
}

static void setPWM(uint16_t d) {
  if (d > 1023) d = 1023;
  motorDuty = d;
  ledcWrite(PIN_MOTOR_PWM, d);
}

static void setDir(bool dir) {
  motorDir = dir;
  digitalWrite(PIN_MOTOR_DIR, dir ? HIGH : LOW);
}

static void printHelp() {
  Serial.println();
  Serial.println("=== 05_motor_test (S2 Mini, B3040M) ===");
  Serial.println("P 0~1023   PWM 占空比（P204=20%, P512=50%）");
  Serial.println("D 0|1      方向");
  Serial.println("S          停电机 + 清急停锁存");
  Serial.println("Z          fgTotal 清零（手转标 FG_PPR）");
  Serial.println("?          帮助");
  Serial.println("FG 标定：P 0 停 -> Z -> 手转 10 圈 -> 增量/10 = FG_PPR");
  Serial.println("注意：如果没接分压，把 HAS_ESTOP 改成 0");
  Serial.println();
}

static void printSnapshot() {
  noInterrupts();
  uint32_t total = fgTotal;
  interrupts();

  uint32_t now = millis();
  uint32_t dt = now - lastSampleMs;
  uint32_t delta = total - lastFgTotal;
  if (dt > 0) {
    fgRpm = (float)delta * 60000.0f / ((float)FG_PPR * (float)dt);
  }
  lastSampleMs = now;
  lastFgTotal = total;

  Serial.printf("pwm=%u dir=%d fg=%d fgTotal=%lu estop=%d latched=%d\n",
                motorDuty, motorDir ? 1 : 0, (int)(fgRpm + 0.5f),
                (unsigned long)total, estopPressed() ? 1 : 0,
                estopLatched ? 1 : 0);
}

static void processLine(char* s) {
  while (*s == ' ') s++;
  if (*s == '\0') return;
  char cmd = *s;
  if (cmd >= 'a' && cmd <= 'z') cmd = cmd - 'a' + 'A';

  if (cmd == 'P') {
    if (estopLatched) {
      Serial.println("E-STOP latched；先松开急停并按 S 复位");
      return;
    }
    int v = atoi(s + 1);
    if (v < 0) v = 0;
    if (v > 1023) v = 1023;
    setPWM((uint16_t)v);
    Serial.printf("PWM set to %d\n", v);
  } else if (cmd == 'D') {
    int v = atoi(s + 1);
    setDir(v != 0);
    Serial.printf("DIR set to %d\n", v);
  } else if (cmd == 'S') {
    setPWM(0);
    estopLatched = false;
    Serial.println("MOTOR STOP / E-STOP latch cleared");
  } else if (cmd == 'Z') {
    noInterrupts();
    fgTotal = 0;
    interrupts();
    lastFgTotal = 0;
    lastSampleMs = millis();
    Serial.println("fgTotal zeroed");
  } else if (cmd == '?') {
    printHelp();
  } else {
    Serial.printf("Unknown command: %s\n", s);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(PIN_MOTOR_DIR, OUTPUT);
  digitalWrite(PIN_MOTOR_DIR, HIGH);
  ledcAttach(PIN_MOTOR_PWM, MOTOR_PWM_FREQ, MOTOR_PWM_BITS);
  ledcWrite(PIN_MOTOR_PWM, 0);

  pinMode(PIN_MOTOR_FG, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_MOTOR_FG), fgIsr, RISING);

#if HAS_ESTOP
  pinMode(ESTOP_PIN, INPUT);   // 分压输出，不加内部上拉
#endif

  lastSampleMs = millis();
  lastPrintMs = millis();

  Serial.println();
  Serial.println("05_motor_test ready. 115200.");
  printHelp();
}

void loop() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (lineLen > 0) {
        lineBuf[lineLen] = '\0';
        processLine(lineBuf);
        lineLen = 0;
      }
    } else if (lineLen < sizeof(lineBuf) - 1) {
      lineBuf[lineLen++] = c;
    }
  }

  // 急停分压检测：低 -> 锁存 + PWM 立即 0；松开也不会自动恢复。
  if (HAS_ESTOP && estopPressed()) {
    if (!estopLatched) {
      estopLatched = true;
      setPWM(0);
      Serial.println("E-STOP: PWM 0, latched (release + S to reset)");
    }
  }

  // 测试期间若锁存，强制 PWM=0（即使有其他代码试图写）
  if (estopLatched && motorDuty != 0) {
    setPWM(0);
  }

  uint32_t now = millis();
  if ((uint32_t)(now - lastPrintMs) >= 500) {
    lastPrintMs = now;
    printSnapshot();
  }
}
