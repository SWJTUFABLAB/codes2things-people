#define DIR_PIN   2   // 方向脚：高=顺时针，低=逆时针
#define STEP_PIN  3   // 步进脚：每个上升沿走一步，速度由脉冲快慢决定
#define SLEEP_PIN 4   // 睡眠控制：必须拉高；拉低=输出全关（还不报错！）
#define RESET_PIN 5   // 复位控制：必须拉高；拉低=输出全关（还不报错！）
#define M2_PIN    6   // ┐ 细分选择三兄弟：全低 = 全步进（200 步/圈），
#define M1_PIN    7   // │ 高低组合决定细分倍数，
#define M0_PIN    8   // ┘ 9.4 节的改进版会用到它们
#define EN_PIN    9   // 使能脚：低=输出打开，高=输出关闭（电机失去力）

const int stepsPerRevolution = 200;   // 全步进一圈 = 200 步（1.8° × 200 = 360°）

void setup() {
  Serial.begin(115200);            // 打开串口，方便在监视器里看进度

  // 8 个引脚全部设为输出
  pinMode(STEP_PIN,  OUTPUT);
  pinMode(DIR_PIN,   OUTPUT);
  pinMode(SLEEP_PIN, OUTPUT);
  pinMode(RESET_PIN, OUTPUT);
  pinMode(M2_PIN,    OUTPUT);
  pinMode(M1_PIN,    OUTPUT);
  pinMode(M0_PIN,    OUTPUT);
  pinMode(EN_PIN,    OUTPUT);

  // 打开驱动器的三个开关：这三个脚弄错，电机纹丝不动还不报错
  digitalWrite(SLEEP_PIN, HIGH);   // SLP 低电平 = 睡眠，输出全关
  digitalWrite(RESET_PIN, HIGH);   // RST 低电平 = 复位，输出全关
  digitalWrite(EN_PIN,    LOW);    // EN 低电平 = 使能输出

  // M0/M1/M2 全低 = 全步进模式（一圈 200 步）
  digitalWrite(M0_PIN, LOW);
  digitalWrite(M1_PIN, LOW);
  digitalWrite(M2_PIN, LOW);

  digitalWrite(STEP_PIN, LOW);     // STEP 脚先保持在低电平
}

void loop() {
  digitalWrite(DIR_PIN, HIGH);       // ① 方向 = 顺时针
  Serial.println("Spin CW...");
  // ② 连发 200 个脉冲 = 走 200 步 = 正好一圈
  for (int i = 0; i < stepsPerRevolution; i++) {
    digitalWrite(STEP_PIN, HIGH);    // 上升沿！转子走一步
    delayMicroseconds(2000);         // 保持 2ms（脉冲宽度，太窄驱动器可能认不出）
    digitalWrite(STEP_PIN, LOW);     // 拉低，为下一个脉冲做准备
    delayMicroseconds(2000);         // 再等 2ms → 每步共 4ms
  }
  delay(1000);                       // ③ 停 1 秒（输出仍通电：有保持力矩）

  digitalWrite(DIR_PIN, LOW);        // 换方向 = 逆时针，再来一圈
  Serial.println("Spin CCW...");
  for (int i = 0; i < stepsPerRevolution; i++) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(2000);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(2000);
  }
  delay(1000);
}