/* =====================================================================
 *  手持流沙模拟器  SandLight
 *  ---------------------------------------------------------------------
 *  硬件：LOLIN S2 Mini (ESP32-S2) + MAX7219 4合1点阵(32x8) + MPU6050
 *  依赖：无。只用 Arduino 自带的 SPI 和 Wire。
 *
 *  玩法：
 *    - 倾斜设备，沙子顺着重力方向流动、堆成沙堆
 *    - 沙子从"天花板"中央持续落下，像沙漏
 *    - 按一下按键 = 清空并重新铺一层底沙
 *
 *  第一次上电先测屏：把 SELF_TEST 改成 true，
 *  应该看到满屏棋盘格；不对就调下面三个方向开关。
 * ===================================================================== */

#include <SPI.h>
#include <Wire.h>

/* ---------------- 引脚（与原理图一致）---------------- */
const uint8_t PIN_SCK  = 7;    // U1.IO7  -> 74AHCT125 2A -> 点阵 CLK
const uint8_t PIN_MOSI = 11;   // U1.IO11 -> 74AHCT125 1A -> 点阵 DIN
const uint8_t PIN_CS   = 12;   // U1.IO12 -> 74AHCT125 3A -> 点阵 CS
const uint8_t PIN_SDA  = 33;   // U1.IO33 -> MPU6050 SDA
const uint8_t PIN_SCL  = 35;   // U1.IO35 -> MPU6050 SCL
const uint8_t PIN_BTN  = 4;    // U1.IO4  -> 按键 -> GND

/* ---------------- 显示 ---------------- */
const uint8_t NUM_MOD = 4;      // 4 块 8x8 = 32x8
const uint8_t W       = 32;     // 宽
const uint8_t H       = 8;      // 高
const uint8_t BRIGHT  = 3;      // 亮度 0~15，越大越亮越费电

const bool MIRROR_X      = false;   // 画面左右镜像 -> true
const bool FLIP_Y        = false;   // 画面上下颠倒 -> true
const bool REVERSE_CHAIN = false;   // 4 块模块顺序反了 -> true
const bool SELF_TEST     = false;   // true = 只显示棋盘格

/* ---------------- MPU6050 ---------------- */
const uint8_t MPU_ADDR  = 0x68;
const float   G_SIGN_X  =  1.0f;    // 左右倾斜方向反了 -> -1.0f
const float   G_SIGN_Y  =  1.0f;    // 上下倾斜方向反了 -> -1.0f
const bool    AXIS_SWAP = false;    // 倾斜方向转了 90 度 -> true

/* ---------------- 沙子 ---------------- */
const uint16_t MAX_GRAINS = 110;    // 最多多少粒沙（共 256 格）
const uint16_t REFILL     = 62;     // 复位时底部预铺多少粒
const uint8_t  EMIT_EVERY = 4;      // 每 N 帧落一粒

/* ==================== 全局状态 ==================== */
uint8_t  fb[NUM_MOD][8];            // fb[模块][列] 的 8 个 bit 是 8 行
uint8_t  sand[W][H];                // 0=空 1=沙
uint16_t sandCount = 0;

int8_t   dirX = 0, dirY = 1;        // 重力方向
float    gx = 0, gy = 0;            // 平滑后的重力分量
uint32_t tLast = 0;
uint8_t  emitCnt = 0;
uint32_t btnLast = 0;
bool     btnPrev = true;            // 上拉，平时 HIGH

/* ==================== MAX7219 ==================== */
inline void maxWord(uint8_t reg, uint8_t val) {
  SPI.transfer(reg);
  SPI.transfer(val);
}

// 给所有模块写同一个寄存器
void maxSetAll(uint8_t reg, uint8_t val) {
  digitalWrite(PIN_CS, LOW);
  for (int8_t d = NUM_MOD - 1; d >= 0; d--) maxWord(reg, val);
  digitalWrite(PIN_CS, HIGH);
}

void maxInit() {
  pinMode(PIN_CS, OUTPUT);
  digitalWrite(PIN_CS, HIGH);
  SPI.begin(PIN_SCK, -1, PIN_MOSI, PIN_CS);      // 只发不收，MISO 不用
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));

  maxSetAll(0x0F, 0x00);        // 关自检
  maxSetAll(0x09, 0x00);        // 不译码（点阵模式）
  maxSetAll(0x0B, 0x07);        // 扫描 8 位
  maxSetAll(0x0A, BRIGHT);      // 亮度
  maxSetAll(0x0C, 0x01);        // 正常工作
}

// 整帧刷屏：寄存器 1~8 = 第 0~7 列
void maxFlush() {
  for (uint8_t col = 0; col < 8; col++) {
    digitalWrite(PIN_CS, LOW);
    for (int8_t d = NUM_MOD - 1; d >= 0; d--) maxWord(col + 1, fb[d][col]);
    digitalWrite(PIN_CS, HIGH);
  }
}

/* ==================== MPU6050 ==================== */
void mpuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

bool mpuReadAccel(int16_t &ax, int16_t &ay, int16_t &az) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)6) != 6) return false;

  uint8_t b[6];
  for (uint8_t i = 0; i < 6; i++) b[i] = Wire.read();
  ax = (int16_t)((b[0] << 8) | b[1]);
  ay = (int16_t)((b[2] << 8) | b[3]);
  az = (int16_t)((b[4] << 8) | b[5]);
  return true;
}

void mpuInit() {
  Wire.begin(PIN_SDA, PIN_SCL, 400000);

  mpuWrite(0x6B, 0x80); delay(100);   // 复位
  mpuWrite(0x6B, 0x00);               // 唤醒
  mpuWrite(0x1C, 0x00);               // 加速度 ±2g
  mpuWrite(0x1A, 0x03);               // 数字低通 44Hz
  mpuWrite(0x19, 0x04);               // 采样 200Hz
}

// 读加速度并算出重力方向（带迟滞，防止临界角度来回抖）
void updateGravity() {
  int16_t ax, ay, az;
  if (!mpuReadAccel(ax, ay, az)) return;

  float nx = ax / 16384.0f;           // ±2g 量程 -> ±1
  float ny = ay / 16384.0f;
  float vx = (AXIS_SWAP ? ny : nx) * G_SIGN_X;
  float vy = (AXIS_SWAP ? nx : ny) * G_SIGN_Y;

  gx += (vx - gx) * 0.15f;            // 低通，滤掉手抖
  gy += (vy - gy) * 0.15f;

  const float K = 1.6f;               // 要超过 1.6 倍才换向
  float axAbs = fabsf(gx), ayAbs = fabsf(gy);

  if (dirY != 0) {
    if (axAbs > ayAbs * K) { dirX = (gx > 0) ? 1 : -1; dirY = 0; }
  } else {
    if (ayAbs > axAbs * K) { dirY = (gy > 0) ? 1 : -1; dirX = 0; }
  }
}

/* ==================== 沙模拟 ==================== */
inline bool inb(int x, int y) { return x >= 0 && x < W && y >= 0 && y < H; }

void addGrain(int x, int y) {
  if (inb(x, y) && !sand[x][y]) { sand[x][y] = 1; sandCount++; }
}

void resetSand() {
  memset(sand, 0, sizeof(sand));
  sandCount = 0;

  int8_t dx = dirX, dy = dirY;
  if (dx == 0 && dy == 0) dy = 1;

  for (int i = 0; i < 3 && sandCount < REFILL; i++) {
    if (dy != 0) {
      int y = (dy > 0) ? (H - 1 - i) : i;
      for (int x = 0; x < W; x++)
        if (random(100) < 70) addGrain(x, y);
    } else {
      int x = (dx > 0) ? (W - 1 - i) : i;
      for (int y = 0; y < H; y++)
        if (random(100) < 70) addGrain(x, y);
    }
  }
}

// 推进一帧：先直落，再尝试两个斜落
void stepSand() {
  if (dirY == 0) {
    /* ---- 水平重力：按列处理，从下游列往回扫 ---- */
    int8_t s = dirX;
    int x0 = (s > 0) ? (W - 1) : 0;
    int x1 = (s > 0) ? -1 : W;

    for (int x = x0; x != x1; x -= s) {
      int nx = x + s;
      if (nx < 0 || nx >= W) continue;

      int yStart = random(H);
      for (int k = 0; k < H; k++) {
        int y = (yStart + k) % H;
        if (!sand[x][y]) continue;

        if (!sand[nx][y]) { sand[nx][y] = 1; sand[x][y] = 0; continue; }

        int d = random(2) ? 1 : -1;
        if (inb(nx, y + d) && !sand[nx][y + d]) { sand[nx][y + d] = 1; sand[x][y] = 0; continue; }
        if (inb(nx, y - d) && !sand[nx][y - d]) { sand[nx][y - d] = 1; sand[x][y] = 0; continue; }
      }
    }
  } else {
    /* ---- 垂直重力：按行处理，从下游行往回扫 ---- */
    int8_t s = dirY;
    int y0 = (s > 0) ? (H - 1) : 0;
    int y1 = (s > 0) ? -1 : H;

    for (int y = y0; y != y1; y -= s) {
      int ny = y + s;
      if (ny < 0 || ny >= H) continue;

      int xStart = random(W);
      for (int k = 0; k < W; k++) {
        int x = (xStart + k) % W;
        if (!sand[x][y]) continue;

        if (!sand[x][ny]) { sand[x][ny] = 1; sand[x][y] = 0; continue; }

        int d = random(2) ? 1 : -1;
        if (inb(x + d, ny) && !sand[x + d][ny]) { sand[x + d][ny] = 1; sand[x][y] = 0; continue; }
        if (inb(x - d, ny) && !sand[x - d][ny]) { sand[x - d][ny] = 1; sand[x][y] = 0; continue; }
      }
    }
  }
}

// 从"天花板"中央落沙
void emitSand() {
  if (sandCount >= MAX_GRAINS) return;

  if (dirY != 0) {
    int y = (dirY > 0) ? 0 : (H - 1);
    int x = constrain((int)(W / 2) + (int)random(-1, 2), 0, (int)W - 1);
    addGrain(x, y);
  } else {
    int x = (dirX > 0) ? 0 : (W - 1);
    int y = constrain((int)(H / 2) + (int)random(-1, 2), 0, (int)H - 1);
    addGrain(x, y);
  }
}

/* ==================== 渲染 ==================== */
// 把 sand[][] 打成 fb[][]
void buildFrame() {
  memset(fb, 0, sizeof(fb));

  for (int y = 0; y < H; y++) {
    uint8_t bit = (uint8_t)(1u << (FLIP_Y ? (7 - y) : y));
    for (int x = 0; x < W; x++) {
      if (!sand[x][y]) continue;

      int dev = x / 8;
      if (REVERSE_CHAIN) dev = NUM_MOD - 1 - dev;
      int c = x % 8;
      if (MIRROR_X) c = 7 - c;

      fb[dev][c] |= bit;
    }
  }
}

void showChecker() {
  memset(fb, 0, sizeof(fb));

  for (int y = 0; y < H; y++) {
    uint8_t bit = (uint8_t)(1u << (FLIP_Y ? (7 - y) : y));
    for (int x = 0; x < W; x++) {
      if (!((x + y) & 1)) continue;

      int dev = x / 8;
      if (REVERSE_CHAIN) dev = NUM_MOD - 1 - dev;
      int c = x % 8;
      if (MIRROR_X) c = 7 - c;

      fb[dev][c] |= bit;
    }
  }
}

/* ==================== 按键 ==================== */
void handleButton() {
  bool now = digitalRead(PIN_BTN);
  if (!now && btnPrev && (millis() - btnLast > 250)) {
    btnLast = millis();
    resetSand();
  }
  btnPrev = now;
}

/* ==================== setup / loop ==================== */
void setup() {
  Serial.begin(115200);
  delay(300);

  randomSeed(esp_random());
  pinMode(PIN_BTN, INPUT_PULLUP);

  maxInit();
  mpuInit();
  resetSand();

  Serial.println("SandLight ready");
}

void loop() {
  if (millis() - tLast < 33) return;      // 约 30fps
  tLast = millis();

  if (SELF_TEST) {
    showChecker();
    maxFlush();
    return;
  }

  updateGravity();
  stepSand();

  if (++emitCnt >= EMIT_EVERY) { emitCnt = 0; emitSand(); }

  buildFrame();
  maxFlush();
  handleButton();
}
