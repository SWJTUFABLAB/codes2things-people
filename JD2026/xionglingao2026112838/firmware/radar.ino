/*
 * ESP32 超声波雷达云台
 * =====================
 * 硬件：LOLIN S2 Mini + HC-SR04 + 舵机
 * 功能：舵机扫描 0-180°，超声波测距，串口输出角度和距离
 *
 * 引脚配置（LOLIN S2 Mini）：
 *   GPIO17 —— 舵机 PWM (Servo)
 *   GPIO18 —— 超声波 TRIG
 *   GPIO19 —— 超声波 ECHO
 *
 * 串口输出格式：
 *   angle,distance\n
 *   例如：90,42.3\n
 */

#include <Arduino.h>
#include <ESP32Servo.h>

// ========== 引脚定义 ==========
#define SERVO_PIN        17
#define TRIG_PIN         18
#define ECHO_PIN         19

// ========== 参数配置 ==========
#define SCAN_START       0      // 扫描起始角度
#define SCAN_END         180    // 扫描结束角度
#define SCAN_STEP        2      // 每步角度（越小分辨率越高）
#define STEP_DELAY_MS    25     // 每步延时（ms），舵机移动需要时间
#define SONIC_TIMEOUT_US 30000  // 超声波超时（约 5m）
#define MAX_DISTANCE_CM  400.0  // 最大有效距离（cm）

// ========== 全局变量 ==========
Servo radarServo;
int currentAngle = SCAN_START;
bool goingRight = true;

// ========== 函数声明 ==========
float measureDistance();
void setupServo();
void setupSonic();

// ========== Setup ==========
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== ESP32 Ultrasonic Radar ===");

  setupServo();
  setupSonic();

  // 舵机回到初始位置
  radarServo.write(SCAN_START);
  delay(500);

  Serial.println("Radar initialized, scanning...");
}

// ========== Loop ==========
void loop() {
  // 1. 控制舵机转到当前角度
  radarServo.write(currentAngle);
  delay(STEP_DELAY_MS);  // 等待舵机到位

  // 2. 触发超声波测距
  float distance = measureDistance();

  // 3. 串口输出：角度,距离
  if (distance > 0 && distance <= MAX_DISTANCE_CM) {
    Serial.print(currentAngle);
    Serial.print(",");
    Serial.println(distance, 1);  // 保留1位小数
  }

  // 4. 更新角度（来回扫描）
  if (goingRight) {
    currentAngle += SCAN_STEP;
    if (currentAngle >= SCAN_END) {
      currentAngle = SCAN_END;
      goingRight = false;
    }
  } else {
    currentAngle -= SCAN_STEP;
    if (currentAngle <= SCAN_START) {
      currentAngle = SCAN_START;
      goingRight = true;
    }
  }
}

// ========== 超声波测距 ==========
float measureDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, SONIC_TIMEOUT_US);
  if (duration == 0) {
    return -1.0;  // 超时无回波
  }

  // 距离 = 声速(0.034cm/us) × 时间 / 2
  float distance = duration * 0.0343 / 2.0;
  return distance;
}

// ========== 舵机初始化 ==========
void setupServo() {
  ESP32PWM::allocateTimer(0);
  radarServo.setPeriodHertz(50);        // 50Hz PWM
  radarServo.attach(SERVO_PIN, 500, 2400);  // 标准舵机脉宽范围
}

// ========== 超声波初始化 ==========
void setupSonic() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
}
