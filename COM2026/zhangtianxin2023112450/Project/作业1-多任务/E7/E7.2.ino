/* E7（PWM 版）：不用 Servo 库，直接用 LEDC 硬件 PWM 发 50Hz 脉冲
 * 板子：LOLIN S2 Mini（ESP32-S2）
 *
 * 接线：
 *   舵机 橙/黄（信号）→ GPIO5
 *   舵机 红（电源）   → 5V（板上的 VBUS / 5V）
 *   舵机 棕/黑（地）  → GND
 */

#define SERVO_PIN  5
#define PWM_FREQ   50     // 舵机标准 50Hz，周期 20ms
#define PWM_RES    12     // 12 位，占空比 0~4095

// 角度 → 占空比：duty = 4096 × 脉宽(ms) / 20
int angleToDuty(float angle) {
  float pulse = 0.5 + angle / 180.0 * 2.0;   // 0.5ms~2.5ms 对应 0°~180°
  return (int)(4096.0 * pulse / 20.0);
}

void setup() {
  Serial.begin(115200);
  ledcAttach(SERVO_PIN, PWM_FREQ, PWM_RES);   // 绑定引脚、频率、分辨率
  Serial.println("PWM servo ready");
}

void loop() {
  int seq[] = {90, 0, 180, 90};               // 中 → 左 → 右 → 中
  for (int i = 0; i < 4; i++) {
    int duty = angleToDuty(seq[i]);
    ledcWrite(SERVO_PIN, duty);
    Serial.printf("%3d 度  duty=%d\n", seq[i], duty);
    delay(220);                                // 每步只停 220ms，动作干脆
  }
  delay(1200);                                 // 停顿，和库版慢扫区分开
}
