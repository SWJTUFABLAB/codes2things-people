/* 第一个步进电机程序：全步进，正转一圈、反转一圈
   接线：DIR=2 STEP=3 SLP=4 RST=5 M2=6 M1=7 M0=8 EN=9 */

#define DIR_PIN   2
#define STEP_PIN  3
#define SLEEP_PIN 4
#define RESET_PIN 5
#define M2_PIN    6
#define M1_PIN    7
#define M0_PIN    8
#define EN_PIN    9

const int stepsPerRevolution = 200;   // 全步进：一圈 200 个脉冲

void setup() {
  Serial.begin(115200);

  // 8 个引脚全部设为输出
  pinMode(STEP_PIN,  OUTPUT);
  pinMode(DIR_PIN,   OUTPUT);
  pinMode(SLEEP_PIN, OUTPUT);
  pinMode(RESET_PIN, OUTPUT);
  pinMode(M2_PIN,    OUTPUT);
  pinMode(M1_PIN,    OUTPUT);
  pinMode(M0_PIN,    OUTPUT);
  pinMode(EN_PIN,    OUTPUT);

  // 唤醒驱动器：这三个脚弄错，电机纹丝不动还不报错
  digitalWrite(SLEEP_PIN, HIGH);   // SLP 低电平 = 睡眠，输出全关
  digitalWrite(RESET_PIN, HIGH);   // RST 低电平 = 复位，输出全关
  digitalWrite(EN_PIN,    LOW);    // EN 低电平 = 使能输出

  // M0/M1/M2 全低 = 全步进模式（一圈 200 步）
  digitalWrite(M0_PIN, LOW);
  digitalWrite(M1_PIN, LOW);
  digitalWrite(M2_PIN, LOW);

  digitalWrite(STEP_PIN, LOW);
}

void loop() {
  digitalWrite(DIR_PIN, HIGH);       // 方向 = 顺时针
  Serial.println("Spin CW...");
  for (int i = 0; i < stepsPerRevolution; i++) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(2000);         // 每步 4ms，一圈约 0.8 秒
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(2000);
  }
  delay(1000);                       // 停 1 秒

  digitalWrite(DIR_PIN, LOW);        // 方向 = 逆时针
  Serial.println("Spin CCW...");
  for (int i = 0; i < stepsPerRevolution; i++) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(2000);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(2000);
  }
  delay(1000);
}