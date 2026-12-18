/* ============================================================
   自动追光云台  LightTracker v3（双舵机版）
   ESP32-S2 Mini + SC90(俯仰) + MG90S/SC90(水平) + 4x GL5528
   ------------------------------------------------------------
   没有步进电机/DRV8825/VMOT：整机只吃 5V。
   传感：四象限（Q1 左上 / Q2 右上 / Q3 左下 / Q4 右下）
   水平：ep → 水平舵机角度（每 30ms 最多 3°，限 5°~175°）
   俯仰：et → 俯仰舵机角度（每 30ms 最多 2°，限 60°~120°）
   库  ：ESP32Servo
   ------------------------------------------------------------
   引脚：PAN=12  TILT=11  Q1=3  Q2=5  Q3=7  Q4=9
   ============================================================ */

#include <ESP32Servo.h>

// ---------------- 引脚 ----------------
const int PIN_PAN   = 12;   // 水平舵机信号
const int PIN_TILT  = 11;   // 俯仰舵机信号
const int PIN_Q1 = 3, PIN_Q2 = 5, PIN_Q3 = 7, PIN_Q4 = 9;

// ---------------- 机械/控制参数 ----------------
const int  SERVO_CENTER = 90;
const int  PAN_MIN   = 5;     // 180° 舵机 ±85°；再大容易顶机械限位/缠线
const int  PAN_MAX   = 175;
const int  TILT_MIN  = 60;    // ±30°；装好后手动转一圈确认不碰支架/线
const int  TILT_MAX  = 120;

const float DEAD_ZONE  = 0.035f;  // 归一化死区 3.5%
const float PAN_KP     = 8.0f;    // 每 30ms 的角度增量系数
const float TILT_KP    = 5.0f;
const float PAN_SLEW   = 3.0f;    // 每 30ms 水平最多转 3°
const float TILT_SLEW  = 2.0f;
const int   PAN_SIGN   = +1;      // 水平反了就改成 -1
const int   TILT_SIGN  = +1;      // 抬头反了就改成 -1

// ---------------- 时间片 ----------------
const uint32_t ADC_PERIOD_US  = 5000;   // 5ms 一路，20ms 四路
const uint32_t CTRL_PERIOD_US = 30000;  // 30ms 控制一次

// ---------------- 状态 ----------------
const int pinQ[4] = {PIN_Q1, PIN_Q2, PIN_Q3, PIN_Q4};
int      mv[4]    = {0, 0, 0, 0};
uint8_t  adcIndex = 0;
uint32_t lastAdc = 0, lastCtrl = 0;
int panAngle  = SERVO_CENTER;
int tiltAngle = SERVO_CENTER;

Servo panServo, tiltServo;

// ---------------- 控制 ----------------
void control() {
  long q1 = mv[0], q2 = mv[1], q3 = mv[2], q4 = mv[3];
  long sum = q1 + q2 + q3 + q4;
  if (sum < 250) return;              // 全黑：保持不动，别追噪声

  float ep = (float)((q2 + q4) - (q1 + q3)) / (float)sum;   // 左右
  float et = (float)((q1 + q2) - (q3 + q4)) / (float)sum;   // 上下

  // 水平
  if (fabs(ep) >= DEAD_ZONE) {
    float d = PAN_SIGN * ep * PAN_KP;
    d = constrain(d, -PAN_SLEW, PAN_SLEW);
    panAngle = constrain(panAngle + (int)(d >= 0 ? d + 0.5f : d - 0.5f),
                         PAN_MIN, PAN_MAX);
    panServo.write(panAngle);
  }

  // 俯仰
  if (fabs(et) >= DEAD_ZONE) {
    float d = TILT_SIGN * et * TILT_KP;
    d = constrain(d, -TILT_SLEW, TILT_SLEW);
    tiltAngle = constrain(tiltAngle + (int)(d >= 0 ? d + 0.5f : d - 0.5f),
                          TILT_MIN, TILT_MAX);
    tiltServo.write(tiltAngle);
  }

  // 串口观察（500ms 一行）
  static uint32_t tPrint = 0;
  if (millis() - tPrint > 500) {
    tPrint = millis();
    Serial.printf("Q1=%4d Q2=%4d Q3=%4d Q4=%4d | ep=%+.3f et=%+.3f | pan=%d tilt=%d\n",
                  mv[0], mv[1], mv[2], mv[3], ep, et, panAngle, tiltAngle);
  }
}

// ---------------- 初始化 ----------------
void setup() {
  Serial.begin(115200);
  delay(200);

  panServo.setPeriodHertz(50);
  panServo.attach(PIN_PAN, 500, 2400);
  tiltServo.setPeriodHertz(50);
  tiltServo.attach(PIN_TILT, 500, 2400);
  panServo.write(panAngle);          // 上电回 90° 中位
  tiltServo.write(tiltAngle);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  for (int i = 0; i < 4; i++) mv[i] = analogReadMilliVolts(pinQ[i]);

  lastAdc  = micros();
  lastCtrl = micros();

  Serial.println("LightTracker v3 dual-servo ready");
  Serial.println("上电前让两个舵机回到 90° 中位；串口 115200。");
}

// ---------------- 主循环（无 delay） ----------------
void loop() {
  uint32_t now = micros();

  if (now - lastAdc >= ADC_PERIOD_US) {
    lastAdc += ADC_PERIOD_US;
    int raw = analogReadMilliVolts(pinQ[adcIndex]);
    mv[adcIndex] = (mv[adcIndex] * 3 + raw) / 4;   // 一阶滤波
    adcIndex = (adcIndex + 1) & 3;
  }

  if (now - lastCtrl >= CTRL_PERIOD_US) {
    lastCtrl += CTRL_PERIOD_US;
    control();
  }
}
