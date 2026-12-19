/*
 * 实验 E7（方案一）：使用 ESP32Servo 库控制 9g 舵机
 * 课程：《从代码到实物》—— Arduino 嵌入式开发
 * 适配开发板：Wemos Lolin S2 Mini (ESP32-S2)
 *
 * 【前置依赖】
 * - Arduino IDE -> 库管理器搜索并安装：ESP32Servo (by Kevin Harrington)
 *
 * 【SG90 9g 舵机三线接法】
 * - 橙色线 (PWM 信号) -> GPIO 16
 * - 红色线 (电源 VCC) -> VBUS (5V，力矩更稳；空载短时测试也可接 3.3V)
 * - 棕色线 (接地 GND) -> GND
 *
 * 【交互功能】
 * - 上电自动在 0° ~ 180° 之间平滑往复扫描；
 * - 也可在串口监视器输入任意角度（如 0、45、90、180）进入定点定位模式，
 *   输入 auto 可恢复自动扫描。
 */

#include <ESP32Servo.h>

constexpr int SERVO_PIN = 16;   // PWM 信号线接 GPIO 16

Servo myServo;
bool autoSweep = true;
int currentAngle = 90;
int sweepDir = 2;
unsigned long lastStepMs = 0;

void moveServoTo(int angle) {
  currentAngle = constrain(angle, 0, 180);
  myServo.write(currentAngle);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // 为 ESP32Servo 分配硬件定时器并设置标准 50Hz (20ms 周期)
  ESP32PWM::allocateTimer(0);
  myServo.setPeriodHertz(50);

  // SG90 常用脉宽范围：500us (0°) ~ 2400us (180°)
  myServo.attach(SERVO_PIN, 500, 2400);
  moveServoTo(90);

  Serial.println("[E7] ESP32Servo 舵机控制启动 (信号引脚: GPIO 16)");
  Serial.println("提示：串口输入 0~180 可定点旋转，输入 auto 恢复自动扫动。");
}

void loop() {
  // 1. 监听串口指令
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();

    if (cmd == "auto") {
      autoSweep = true;
      Serial.println("切换至：自动往复扫动模式");
    } else if (cmd.length() > 0) {
      int target = cmd.toInt();
      autoSweep = false;
      moveServoTo(target);
      Serial.print("手动定位至角度: ");
      Serial.print(currentAngle);
      Serial.println("°");
    }
  }

  // 2. 自动平滑往复扫描（非阻塞计时）
  if (autoSweep && millis() - lastStepMs >= 20) {
    lastStepMs = millis();
    currentAngle += sweepDir;

    if (currentAngle >= 180) {
      currentAngle = 180;
      sweepDir = -2;
      Serial.println("到达边界: 180° -> 反向回扫");
    } else if (currentAngle <= 0) {
      currentAngle = 0;
      sweepDir = 2;
      Serial.println("到达边界: 0° -> 正向扫动");
    }

    myServo.write(currentAngle);
  }
}
