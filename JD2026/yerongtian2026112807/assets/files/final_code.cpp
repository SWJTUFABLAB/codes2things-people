#include <Arduino.h>

/* ================= 引脚定义：按扩展板丝印修改 ================= */
#define PIN_SENSOR             3       // 光电限位开关输出
#define PIN_RELAY              4       // 继电器控制输入
#define PIN_LED                5       // 可选状态 LED

/* ================= 电平配置 ================= */
#define SENSOR_ACTIVE_LEVEL    LOW     // 检测到晶圆时的电平
#define RELAY_ACTIVE_LEVEL     LOW     // 继电器吸合电平，低电平触发填 LOW
#define LED_ACTIVE_LEVEL       HIGH    // LED 点亮电平

/* ================= 时间参数 ================= */
#define SENSOR_DEBOUNCE_MS     80UL    // 光电信号去抖
#define RELEASE_DEBOUNCE_MS    250UL   // 晶圆离开后延时停泵
#define PUMP_MIN_ON_MS         500UL   // 泵最短运行时间，防止频繁启停
#define PUMP_MIN_OFF_MS        600UL   // 泵最短停止时间
#define MAX_RUN_MS             0UL     // 0=不限制；演示建议改 120000UL

/* ================= 全局状态 ================= */
bool sensorStable = false;
bool pumpOn = false;
bool emergencyStop = false;

uint32_t pumpOnAt = 0;
uint32_t pumpOffAt = 0;
uint32_t lastSeenAt = 0;

/* ================= 底层 IO ================= */
static inline bool sensorRawActive() {
  return digitalRead(PIN_SENSOR) == SENSOR_ACTIVE_LEVEL;
}

static inline void relayWrite(bool on) {
  digitalWrite(PIN_RELAY, on ? RELAY_ACTIVE_LEVEL : !RELAY_ACTIVE_LEVEL);
}

static inline void ledWrite(bool on) {
  digitalWrite(PIN_LED, on ? LED_ACTIVE_LEVEL : !LED_ACTIVE_LEVEL);
}

/* ================= 泵控制 ================= */
void pumpForceOff(const char *reason) {
  relayWrite(false);
  ledWrite(false);

  if (pumpOn) {
    Serial.print("[PUMP] OFF: ");
    Serial.println(reason);
  }

  pumpOn = false;
  pumpOffAt = millis();
}

bool pumpSet(bool on) {
  uint32_t now = millis();

  if (on == pumpOn) {
    return true;
  }

  if (on) {
    if (emergencyStop) {
      return false;
    }

    if (now - pumpOffAt < PUMP_MIN_OFF_MS) {
      return false;
    }

    relayWrite(true);
    ledWrite(true);
    pumpOn = true;
    pumpOnAt = now;

    Serial.print("[PUMP] ON at ");
    Serial.print(now);
    Serial.println(" ms");
    return true;
  } else {
    if (now - pumpOnAt < PUMP_MIN_ON_MS) {
      return false;
    }

    pumpForceOff("normal release");
    return true;
  }
}

/* ================= 光电去抖 ================= */
void updateSensor() {
  static bool rawLast = false;
  static uint32_t rawChangedAt = 0;

  bool raw = sensorRawActive();
  uint32_t now = millis();

  if (raw != rawLast) {
    rawLast = raw;
    rawChangedAt = now;
  }

  if (raw != sensorStable &&
      (now - rawChangedAt) >= SENSOR_DEBOUNCE_MS) {
    sensorStable = raw;

    if (sensorStable) {
      lastSeenAt = now;
      Serial.println("[SENSOR] wafer present");
    } else {
      Serial.println("[SENSOR] no wafer");
    }
  }
}

/* ================= 主控制逻辑 ================= */
void controlPump() {
  uint32_t now = millis();

  if (emergencyStop) {
    if (pumpOn) {
      pumpForceOff("emergency stop");
    }
    return;
  }

  if (sensorStable) {
    lastSeenAt = now;

    if (!pumpOn) {
      pumpSet(true);
    }
  } else {
    if (pumpOn && (now - lastSeenAt) >= RELEASE_DEBOUNCE_MS) {
      pumpSet(false);
    }
  }

  // 可选：泵连续运行超时保护
  if (MAX_RUN_MS > 0 &&
      pumpOn &&
      (now - pumpOnAt) >= MAX_RUN_MS) {
    pumpForceOff("max run time exceeded");
    emergencyStop = true;
    Serial.println("[FAULT] pump timeout, send 'r' to reset");
  }
}

/* ================= 串口命令 ================= */
void printStatus() {
  Serial.print("sensorRaw=");
  Serial.print(sensorRawActive() ? 1 : 0);
  Serial.print(", sensorStable=");
  Serial.print(sensorStable ? 1 : 0);
  Serial.print(", pumpOn=");
  Serial.print(pumpOn ? 1 : 0);
  Serial.print(", emergencyStop=");
  Serial.print(emergencyStop ? 1 : 0);
  Serial.print(", uptime_ms=");
  Serial.println(millis());
}

void handleSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    if (c == '?' || c == 's' || c == 'S') {
      printStatus();
    } else if (c == 'x' || c == 'X') {
      emergencyStop = true;
      pumpForceOff("serial e-stop");
      Serial.println("[CMD] emergency stop");
    } else if (c == 'r' || c == 'R') {
      emergencyStop = false;
      Serial.println("[CMD] reset");
    }
  }
}

/* ================= setup / loop ================= */
void setup() {
  // 先让继电器处于释放状态，避免上电误吸合
  digitalWrite(PIN_RELAY, !RELAY_ACTIVE_LEVEL);
  pinMode(PIN_RELAY, OUTPUT);
  relayWrite(false);

  pinMode(PIN_SENSOR, INPUT_PULLUP);

  pinMode(PIN_LED, OUTPUT);
  ledWrite(false);

  Serial.begin(115200);
  delay(300);

  pumpOffAt = millis();
  lastSeenAt = millis();

  Serial.println();
  Serial.println("Wafer vacuum chuck ready.");
  Serial.println("Commands: ? status, x emergency stop, r reset");
}

void loop() {
  updateSensor();
  controlPump();
  handleSerial();
  delay(10);
}