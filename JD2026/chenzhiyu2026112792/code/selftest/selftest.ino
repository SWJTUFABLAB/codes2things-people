/* =====================================================================
   接线自检 · 不装指针、不联网、不碰时钟逻辑
   ---------------------------------------------------------------------
   作用：在装针之前确认两件事
     1. 每个电机四相的顺序对不对（能连续转，不是抖一下就不动）
     2. 顺时针 = 代码里的 +1（决定 DIR_MIN / DIR_HR 是不是 +1）

   用法：
     烧进去 → 打开串口监视器（115200）→ 按数字键，每次转 45°
       '1' 分针电机 正向       '2' 分针电机 反向
       '3' 时针电机 正向       '4' 时针电机 反向
       '0' 两个电机各正向转 1/4 圈（看两针是否同向）

   判读：
     · 转 45° 用 3 秒左右，声音是均匀的“嗒嗒嗒”
     · 只抖不转 / 有嗡嗡声 = 相序错，检查 IN1~IN4 是否按顺序接
     · ULN2003 板上 4 颗 LED 应该 1→2→3→4 轮流亮，跳着亮 = 接线错位
   ===================================================================== */

static const int MOTOR_A[4] = {5, 6, 7, 8};    // 分针
static const int MOTOR_B[4] = {9, 10, 11, 12}; // 时针

static const uint8_t SEQ[8][4] = {
  {1,0,0,0}, {1,1,0,0}, {0,1,0,0}, {0,1,1,0},
  {0,0,1,0}, {0,0,1,1}, {0,0,0,1}, {1,0,0,1}
};

static int8_t phaseA = 0, phaseB = 0;

void coilOff(const int* p) {
  for (int i = 0; i < 4; i++) digitalWrite(p[i], LOW);
}

/* 走 n 个半步，每步 3ms（约 1/8 圈用 1.5 秒，看得清又不吵） */
void run(const int* pins, int8_t& phase, int dir, int n) {
  for (int k = 0; k < n; k++) {
    phase = (phase + (dir > 0 ? 1 : 7)) & 7;
    for (int i = 0; i < 4; i++)
      digitalWrite(pins[i], SEQ[phase][i] ? HIGH : LOW);
    delayMicroseconds(3000);
    coilOff(pins);           // 走一步就断电，电机不会发烫
  }
}

void setup() {
  Serial.begin(115200);
  delay(400);
  for (int i = 0; i < 4; i++) {
    pinMode(MOTOR_A[i], OUTPUT);
    pinMode(MOTOR_B[i], OUTPUT);
  }
  coilOff(MOTOR_A);
  coilOff(MOTOR_B);

  Serial.println();
  Serial.println("===== 接线自检 =====");
  Serial.println("1 分针正转   2 分针反转");
  Serial.println("3 时针正转   4 时针反转   0 两个一起");
  Serial.println("每次 45 度（509 半步）");
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();

  switch (c) {
    case '1': Serial.println("分针 正向 45 度");  run(MOTOR_A, phaseA, +1, 509); break;
    case '2': Serial.println("分针 反向 45 度");  run(MOTOR_A, phaseA, -1, 509); break;
    case '3': Serial.println("时针 正向 45 度");  run(MOTOR_B, phaseB, +1, 509); break;
    case '4': Serial.println("时针 反向 45 度");  run(MOTOR_B, phaseB, -1, 509); break;
    case '0':
      Serial.println("两个电机同时正向 90 度");
      for (int k = 0; k < 1018; k++) {
        phaseA = (phaseA + 1) & 7;
        phaseB = (phaseB + 1) & 7;
        for (int i = 0; i < 4; i++) {
          digitalWrite(MOTOR_A[i], SEQ[phaseA][i] ? HIGH : LOW);
          digitalWrite(MOTOR_B[i], SEQ[phaseB][i] ? HIGH : LOW);
        }
        delayMicroseconds(3000);
        coilOff(MOTOR_A);
        coilOff(MOTOR_B);
      }
      break;
  }
}
