#define DIR_PIN   2   // 方向脚
#define STEP_PIN  3   // 步进脚：每个上升沿走一步
#define SLEEP_PIN 4   // 睡眠控制，必须拉高
#define RESET_PIN 5   // 复位控制，必须拉高
#define M2_PIN    6   // ┐
#define M1_PIN    7   // ├ 细分选择：M2=1、M1=0、M0=0 → 1/16 细分
#define M0_PIN    8   // ┘
#define EN_PIN    9   // 使能：低=输出开，高=输出关

// ---------- 运动参数（想调速度 / 平顺度就动这三行） ----------
#define STEPS_PER_REV 3200  // 一圈的步数：1/16 细分 = 200 × 16。改细分数必须同步改这里！
#define HALF_US_MIN   200   // 全速时半步间隔(µs)：200+200 = 400µs/步 ≈ 47rpm，避开共振区
#define RAMP_STEPS    200   // 起步和停止各用多少步完成渐变

// 生成一个 STEP 脉冲：us 是高、低电平各占的时间
void stepPulse(int us) {
  digitalWrite(STEP_PIN, HIGH);  // 上升沿 = 走一步
  delayMicroseconds(us);
  digitalWrite(STEP_PIN, LOW);   // 拉低，为下一个脉冲做准备
  delayMicroseconds(us);
}

// 走 n 步，cw 决定方向（true = 顺时针），自带缓启缓停
void moveSteps(int n, bool cw) {
  digitalWrite(DIR_PIN, cw ? HIGH : LOW);  // 先给方向信号
  delayMicroseconds(20);                   // 等 20µs，让方向信号「生效」
  for (int i = 0; i < n; i++) {
    int us = HALF_US_MIN;                  // 中段：全速
    int edge = min(i, n - 1 - i);          // 距离起点 / 终点，哪边更近
    if (edge < RAMP_STEPS) {               // 在坡道范围内 → 按比例渐变速度
      int startUs = HALF_US_MIN * 4;       // 坡道起点比全速慢 4 倍（起步很温柔）
      us = startUs - (long)(startUs - HALF_US_MIN) * edge / RAMP_STEPS;
    }
    stepPulse(us);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  // 8 个引脚全部输出（和第一个程序相同）
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(SLEEP_PIN, OUTPUT);
  pinMode(RESET_PIN, OUTPUT);
  pinMode(M2_PIN, OUTPUT);
  pinMode(M1_PIN, OUTPUT);
  pinMode(M0_PIN, OUTPUT);
  pinMode(EN_PIN, OUTPUT);

  digitalWrite(STEP_PIN, LOW);
  digitalWrite(SLEEP_PIN, HIGH);   // 唤醒驱动器
  digitalWrite(RESET_PIN, HIGH);   // 解除复位
  digitalWrite(EN_PIN,    LOW);    // 使能输出

  digitalWrite(M2_PIN, HIGH);      // ★ 与第一个程序唯一的「设置」差别：
  digitalWrite(M1_PIN, LOW);       //   M2=1、M1=0、M0=0 → 1/16 细分
  digitalWrite(M0_PIN, LOW);
}

// 停顿期间断电休息：芯片不再斩波发热，但电机失去保持力矩
void idle(unsigned long ms) {
  digitalWrite(EN_PIN, HIGH);    // 关闭输出，线圈断电
  delay(ms);
  digitalWrite(EN_PIN, LOW);     // 恢复输出
  delay(5);                      // 等 5ms 让电流重新建立
}

void loop() {
  Serial.println("CW");
  moveSteps(STEPS_PER_REV, true);   // 顺时针一圈（3200 步，带坡道）
  idle(800);                        // 停 0.8 秒（断电休息）
  Serial.println("CCW");
  moveSteps(STEPS_PER_REV, false);  // 逆时针一圈
  idle(800);
}