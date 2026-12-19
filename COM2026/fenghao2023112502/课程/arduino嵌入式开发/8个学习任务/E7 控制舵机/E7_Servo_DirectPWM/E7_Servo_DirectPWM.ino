/*
 * 实验 E7（方案二）：零外部库，直接用 ESP32 硬件 PWM (LEDC) 控制 9g 舵机
 * 课程：《从代码到实物》—— Arduino 嵌入式开发
 * 适配开发板：Wemos Lolin S2 Mini (ESP32-S2)（同时兼容 Arduino-ESP32 2.x 与 3.x）
 *
 * 【舵机 PWM 时序原理（对照任务书第 43~44 页）】
 * - 周期：20ms（频率 50Hz）
 * - 脉宽与角度对应：
 *     0°  -> 0.5ms (500us)  | 90° (中位) -> 1.5ms (1500us) | 180° -> 2.5ms (2500us)
 * - 使用 14 位分辨率（0 ~ 16383），每微秒对应 16384 / 20000 ≈ 0.8192 个计数值。
 */

constexpr int SERVO_PIN = 16;          // 橙色信号线 -> GPIO 16
constexpr int PWM_FREQ = 50;           // 50Hz -> 20ms 周期
constexpr int PWM_RES_BITS = 14;       // 14 位分辨率 (0 ~ 16383)
constexpr int LEDC_CHANNEL = 0;        // 仅 Arduino-ESP32 2.x 需要通道号
constexpr int PERIOD_US = 20000;       // 20,000 us
constexpr int MIN_PULSE_US = 500;      // 0° 脉宽
constexpr int MAX_PULSE_US = 2500;     // 180° 脉宽

void writeServoAnglePWM(int angle) {
  angle = constrain(angle, 0, 180);
  int pulseUs = map(angle, 0, 180, MIN_PULSE_US, MAX_PULSE_US);
  uint32_t maxDuty = (1UL << PWM_RES_BITS) - 1;
  uint32_t duty = (uint32_t)((uint64_t)pulseUs * maxDuty / PERIOD_US);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcWrite(SERVO_PIN, duty);
#else
  ledcWrite(LEDC_CHANNEL, duty);
#endif
}

void setup() {
  Serial.begin(115200);
  delay(1000);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  ledcAttach(SERVO_PIN, PWM_FREQ, PWM_RES_BITS);
#else
  ledcSetup(LEDC_CHANNEL, PWM_FREQ, PWM_RES_BITS);
  ledcAttachPin(SERVO_PIN, LEDC_CHANNEL);
#endif

  Serial.println("[E7-PWM] 原生 LEDC 50Hz PWM 舵机驱动启动 (GPIO 16)");
}

void loop() {
  const int checkpoints[] = {0, 45, 90, 135, 180, 90};
  for (int deg : checkpoints) {
    writeServoAnglePWM(deg);
    Serial.print("PWM 定位角度 -> ");
    Serial.print(deg);
    Serial.println("°");
    delay(800);
  }
}
