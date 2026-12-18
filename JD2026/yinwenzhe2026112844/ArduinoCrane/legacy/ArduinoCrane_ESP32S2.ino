/*
 * ArduinoCrane - ESP32-S2 Mini version
 *
 * 移植自 Arduino UNO / ArduinoCrane.ino
 * 功能：双轴摇杆控制两个 SG90 舵机（底座回转 + 吊臂俯仰），
 *       带速度斜坡（缓加速/缓减速）和动作指示灯。
 *
 * 使用的库：ESP32Servo（Arduino IDE 库管理器搜索并安装）
 * 开发板：LOLIN S2 Mini
 */

#include <ESP32Servo.h>

// ------------------------- 引脚定义 -------------------------
// 可根据实际接线修改，但建议保持使用下列“安全引脚”。
#define PIN_LED          21   // 外接 LED（经 220~330Ω 电阻接 GND）
#define PIN_SERVO_BASE   17   // 底座舵机信号线（橙/黄）
#define PIN_SERVO_LIFT   18   // 吊臂舵机信号线（橙/黄）

// 两个摇杆电位器必须接到 ADC1 引脚（GPIO1~GPIO10）。
#define PIN_JOYSTICK_X    2   // 摇杆 X：控制吊臂（LIFT）
#define PIN_JOYSTICK_Y    4   // 摇杆 Y：控制底座（BASE）

// ------------------------- 参数定义 -------------------------
const uint16_t ADC_MAX          = 4095; // ESP32-S2 的 12 位 ADC
const uint8_t  SERVO_MIN_ANGLE  = 50;   // 软件限位，避免机械顶死
const uint8_t  SERVO_MAX_ANGLE  = 135;
const uint8_t  SERVO_CENTER     = 90;
const uint8_t  LIFT_STEP        = 2;    // 吊臂每 40ms 转动的角度
const uint16_t LOOP_INTERVAL_MS = 40;   // 与原程序一致的更新周期

// 如果某个轴的方向与摇杆相反，把对应的值改成 true 即可，无需改接线。
const bool INVERT_BASE = false;
const bool INVERT_LIFT = false;

Servo servoBase;
Servo servoLift;

uint8_t joyBase, joyLift;
uint8_t actBase = SERVO_CENTER;
uint8_t actLift = SERVO_CENTER;
uint8_t toLed = 0;
bool baseRun = false;
bool liftRun = false;
uint32_t lastLoopMs = 0;

// 读取摇杆并映射到舵机角度。连续采样 4 次取平均，减小 ADC 抖动。
uint8_t readJoystick(int pin, bool invert)
{
  uint32_t sum = 0;
  for (uint8_t i = 0; i < 4; i++) {
    sum += analogRead(pin);
  }
  uint16_t raw = sum / 4;
  long angle = map(raw, 0, ADC_MAX, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
  if (invert) {
    angle = SERVO_MIN_ANGLE + SERVO_MAX_ANGLE - angle;
  }
  return (uint8_t)constrain(angle, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
}

void setup()
{
  // LED
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  // ADC：12 位分辨率，0~3.3V 量程
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  // SG90：50Hz，脉宽约 500~2400us
  servoBase.setPeriodHertz(50);
  servoLift.setPeriodHertz(50);
  servoBase.attach(PIN_SERVO_BASE, 500, 2400);
  servoLift.attach(PIN_SERVO_LIFT, 500, 2400);

  // 上电先回到中位
  servoBase.write(SERVO_CENTER);
  servoLift.write(SERVO_CENTER);
}

void loop()
{
  uint32_t now = millis();
  if (now - lastLoopMs < LOOP_INTERVAL_MS) {
    return;
  }
  lastLoopMs = now;

  // ------------------------- 指示灯 -------------------------
  if (toLed > 0) {
    toLed--;
  }
  if (toLed > 0 && toLed < 5) {
    digitalWrite(PIN_LED, HIGH);
  } else {
    digitalWrite(PIN_LED, LOW);
  }

  if (baseRun || liftRun) {
    if (toLed == 0 || toLed > 10) {
      toLed = 10;
    }
  } else if (toLed == 0) {
    toLed = 40;
  }

  // ------------------------- 底座 -------------------------
  joyBase = readJoystick(PIN_JOYSTICK_Y, INVERT_BASE);

  if (actBase < joyBase) {
    actBase++;
    baseRun = true;
  } else if (actBase > joyBase) {
    actBase--;
    baseRun = true;
  } else {
    baseRun = false;
  }

  if (actBase >= 88 && actBase <= 92) {
    servoBase.write(SERVO_CENTER);
  } else {
    servoBase.write(actBase);
  }

  // ------------------------- 吊臂 -------------------------
  joyLift = readJoystick(PIN_JOYSTICK_X, INVERT_LIFT);

  if (actLift < joyLift) {
    // 最后一步直接对齐目标，避免原程序 +2 造成的来回抖动
    actLift = (joyLift - actLift > LIFT_STEP) ? actLift + LIFT_STEP : joyLift;
    liftRun = true;
  } else if (actLift > joyLift) {
    actLift = (actLift - joyLift > LIFT_STEP) ? actLift - LIFT_STEP : joyLift;
    liftRun = true;
  } else {
    liftRun = false;
  }

  if (actLift >= 88 && actLift <= 92) {
    servoLift.write(SERVO_CENTER);
  } else {
    servoLift.write(actLift);
  }
}
