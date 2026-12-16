/*
 * ============================================================
 *   ESP32-S3 智能垃圾桶 v4.0 —— 修复版
 *   ✅ 修复1：关盖后立刻能再开（冷却期500ms，够用）
 *   ✅ 修复2：开盖后手一直停着就不关（只有手离开才计时关）
 *   ✅ 修复3：舵机方向已反转（OPEN和CLOSE角度对调）
 *
 *   接线不变（同v3.0）
 *   Arduino IDE: Board=ESP32S3 Dev Module, USB CDC On Boot=Enabled
 * ============================================================
 */

#include <ESP32Servo.h>

// ============ 引脚 ============
#define TRIG_PIN   4
#define ECHO_PIN   5
#define SERVO_PIN  21
#define LED_PIN    2

// ============ 可调参数 ============
const int OPEN_ANGLE     = 0;      // 🔧 已反转：现在0°是开盖，90°是关盖
const int CLOSE_ANGLE    = 90;     // （如果还反了就把这俩值再对调）
const int TRIGGER_DIST   = 25;     // 触发距离(cm)
const int WAIT_TIME      = 2000;   // 手离开后等多久关(ms)

// 防抖参数
const int MIN_TRIG_HOLD  = 200;    // 距离持续低于阈值≥200ms才触发
const int COOLDOWN_TIME  = 500;    // 关盖后冷却期500ms（够防抖又不影响连续用）
const int SAMPLE_COUNT   = 5;      // 每次测5次取有效平均

Servo trashServo;

// 状态变量
bool isOpen = false;
unsigned long openedAt = 0;
unsigned long closedAt = 0;
unsigned long belowDistSince = 0;
unsigned long handLeftAt = 0;      // 🔧 手离开的时间戳（智能关盖用）

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);

  ESP32PWM::allocateTimer(0);
  trashServo.setPeriodHertz(50);
  trashServo.attach(SERVO_PIN, 500, 2500);
  trashServo.write(CLOSE_ANGLE);

  Serial.println();
  Serial.println("======================================");
  Serial.println("  🗑️ ESP32-S3 智能垃圾桶 v4.0");
  Serial.println("  ✅ 修复版：连续用不卡 + 舵机方向反转");
  Serial.println("======================================");
  Serial.print("开="); Serial.print(OPEN_ANGLE);
  Serial.print("° 关="); Serial.println(CLOSE_ANGLE);
  Serial.println();
}

void loop() {
  float dist = measureDistanceRobust();
  unsigned long now = millis();

  // ========== 状态机 ==========
  if (!isOpen) {
    // ---- 关着：能不能开？ ----
    bool inCooldown = (closedAt > 0 && (now - closedAt) < COOLDOWN_TIME);

    if (inCooldown) {
      belowDistSince = 0;
    } else if (dist > 0 && dist <= TRIGGER_DIST) {
      // 距离低 + 不在冷却期 → 防抖计时
      if (belowDistSince == 0) belowDistSince = now;
      else if (now - belowDistSince >= MIN_TRIG_HOLD) {
        openLid();
        belowDistSince = 0;
      }
    } else {
      belowDistSince = 0;
    }

  } else {
    // ---- 开着：智能关盖逻辑 ----
    if (dist > 0 && dist <= TRIGGER_DIST) {
      // 🔧 手还在！重置离开计时 → 保持开着不关
      handLeftAt = 0;
    } else {
      // 手离开了（或没测到）→ 开始计时
      if (handLeftAt == 0) handLeftAt = now;

      // 离开够久了才关
      if (now - handLeftAt >= WAIT_TIME) {
        closeLid();
        handLeftAt = 0;
      }
    }
  }

  // ========== 串口打印 ==========
  static unsigned long lastPrint = 0;
  if (now - lastPrint >= 500) {
    Serial.print("[");
    Serial.print(isOpen ? "开着" : "关着");
    Serial.print("] 距离=");
    Serial.print(dist);
    Serial.print("cm");

    if (!isOpen && closedAt > 0 && (now - closedAt < COOLDOWN_TIME)) {
      Serial.print(" ⏳冷却");
    }
    if (isOpen && handLeftAt > 0) {
      int left = (WAIT_TIME - (now - handLeftAt)) / 100;
      Serial.print(" ⏳离"); Serial.print(left); Serial.print("0ms关");
    }
    if (belowDistSince > 0 && !isOpen) {
      Serial.print(" (触发 "); Serial.print(now - belowDistSince); Serial.print("ms)");
    }

    Serial.println();
    lastPrint = now;
  }

  delay(50);
}

// ============================================================
float measureDistanceRobust() {
  trashServo.detach();

  float samples[SAMPLE_COUNT];
  int validCount = 0;
  for (int i = 0; i < SAMPLE_COUNT; i++) {
    float d = measureDistanceOnce();
    if (d >= 2 && d <= 400) samples[validCount++] = d;
    delay(10);
  }

  trashServo.attach(SERVO_PIN, 500, 2500);

  if (validCount == 0) return -1;
  float sum = 0;
  for (int i = 0; i < validCount; i++) sum += samples[i];
  return sum / validCount;
}

float measureDistanceOnce() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(15);
  digitalWrite(TRIG_PIN, LOW);
  long dur = pulseIn(ECHO_PIN, HIGH, 30000);
  if (dur == 0) return -1;
  return dur * 0.0343 / 2.0;
}

void openLid() {
  Serial.println("👉  开盖！");
  digitalWrite(LED_PIN, HIGH);
  trashServo.write(OPEN_ANGLE);
  isOpen = true;
  openedAt = millis();
  handLeftAt = 0;    // 重置离开计时
}

void closeLid() {
  Serial.println("👈  关盖！");
  digitalWrite(LED_PIN, LOW);
  trashServo.write(CLOSE_ANGLE);
  isOpen = false;
  closedAt = millis();   // 启动冷却期
}
