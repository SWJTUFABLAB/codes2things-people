/*
 * 桌面伴侣 v1 —— 本地版（不联网）
 *
 * 画面：顶部时间 / 中间表情脸 / 底部温湿度
 * 硬件：S2 Mini + 1.54" ST7789 240x240
 *   DHT11  DATA -> GPIO4
 *   PIR    OUT  -> GPIO5
 *
 * 行为：
 *   - 有人靠近（PIR 高电平）-> 表情变“惊喜”，6 秒内保持
 *   - 60 秒没人 -> 睡觉（闭眼 + Z）
 *   - 平时随机眨眼
 *   - 温湿度每 2 秒读一次（DHT11 最短间隔 1 秒）
 *   - 没联网，时间从 12:00 起走，顶部标 NO NTP
 */
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

#define PIN_DHT 4
#define PIN_PIR 5

// ---------- 颜色 ----------
uint16_t C_BG, C_LINE, C_SKIN, C_EDGE, C_PUPIL, C_BLUSH, C_MOUTH, C_DIM, C_ACC, C_ACC2;

// ---------- 状态 ----------
enum FaceState { FACE_IDLE, FACE_PRESENT, FACE_SLEEP };
FaceState faceState = FACE_IDLE;

bool blinkOn = false;
unsigned long blinkEnd = 0, lastBlink = 0, nextBlinkGap = 3000;
unsigned long lastMotion = 0;
unsigned long lastClockMs = 0, lastDhtMs = 0;

int baseHour = 12, baseMin = 0;
int hh = 12, mm = 0;

uint8_t gTemp = 0, gHum = 0;
bool dhtOk = false, dhtEverOk = false;
unsigned long lastDhtTry = 0;

#define PRESENT_HOLD 6000UL
#define SLEEP_AFTER 60000UL

// ---------- DHT11 精简驱动 ----------
static bool waitLevel(uint8_t pin, uint8_t level, uint16_t timeoutUs) {
  uint32_t start = micros();
  while (digitalRead(pin) != level) {
    if ((uint32_t)(micros() - start) > timeoutUs) return false;
  }
  return true;
}

bool readDHT11(uint8_t pin, uint8_t &humidity, uint8_t &temperature) {
  uint8_t data[5] = {0, 0, 0, 0, 0};

  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
  delay(20);                      // 主机拉低 >= 18ms
  digitalWrite(pin, HIGH);
  delayMicroseconds(30);
  pinMode(pin, INPUT_PULLUP);

  // DHT 应答：低 80us -> 高 80us -> 低 80us
  if (!waitLevel(pin, LOW, 200)) return false;
  if (!waitLevel(pin, HIGH, 200)) return false;
  if (!waitLevel(pin, LOW, 200)) return false;

  for (int i = 0; i < 40; i++) {
    if (!waitLevel(pin, HIGH, 200)) return false;   // 50us 低电平结束
    uint32_t t0 = micros();
    if (!waitLevel(pin, LOW, 200)) return false;    // 数据高电平结束
    uint32_t dur = micros() - t0;

    data[i >> 3] <<= 1;
    if (dur > 40) data[i >> 3] |= 1;                // >40us 判为 1
  }

  if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4]) return false;

  humidity = data[0];
  temperature = data[2];
  return true;
}

// ---------- 界面 ----------
void drawStatic() {
  tft.fillScreen(C_BG);
  tft.drawFastHLine(14, 58, 212, C_LINE);
  tft.drawFastHLine(14, 180, 212, C_LINE);

  tft.setTextDatum(TR_DATUM);
  tft.setTextFont(1);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString("NO NTP", 226, 16);
  tft.drawString("S2 MINI", 226, 28);

  tft.setTextDatum(TC_DATUM);
  tft.drawString("温度", 68, 222);
  tft.drawString("湿度", 172, 222);
}

void drawClock() {
  char buf[8];
  snprintf(buf, sizeof(buf), "%02d:%02d", hh, mm);
  tft.fillRect(10, 6, 160, 50, C_BG);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(6);
  tft.setTextColor(TFT_WHITE, C_BG);
  tft.drawString(buf, 12, 4);
}

void drawClimate() {
  tft.fillRect(20, 186, 200, 34, C_BG);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(4);

  if (dhtOk) {
    char t[8], h[8];
    snprintf(t, sizeof(t), "%d", gTemp);
    snprintf(h, sizeof(h), "%d", gHum);
    tft.setTextColor(C_ACC, C_BG);
    tft.drawString(t, 58, 204);
    tft.setTextColor(C_ACC2, C_BG);
    tft.drawString(h, 162, 204);
    tft.setTextFont(2);
    tft.setTextColor(C_DIM, C_BG);
    tft.drawString("C", 84, 208);
    tft.drawString("%", 188, 208);
  } else {
    tft.setTextColor(C_DIM, C_BG);
    tft.drawString("--", 68, 204);
    tft.drawString("--", 172, 204);
  }
}

void drawFace(FaceState st, bool blink) {
  int cx = 120, cy = 118, r = 52;

  tft.fillRect(50, 62, 140, 114, C_BG);

  tft.fillCircle(cx, cy, r, C_SKIN);
  tft.drawCircle(cx, cy, r, C_EDGE);

  int eyeY = cy - 10;
  int ex1 = cx - 19, ex2 = cx + 19;

  if (st == FACE_SLEEP || blink) {
    // 闭眼：一条粗线
    tft.fillRect(ex1 - 11, eyeY - 2, 22, 4, C_PUPIL);
    tft.fillRect(ex2 - 11, eyeY - 2, 22, 4, C_PUPIL);
  } else {
    int er = (st == FACE_PRESENT) ? 14 : 12;
    tft.fillEllipse(ex1, eyeY, er, er + 2, TFT_WHITE);
    tft.fillEllipse(ex2, eyeY, er, er + 2, TFT_WHITE);
    int pr = (st == FACE_PRESENT) ? 7 : 5;
    tft.fillCircle(ex1, eyeY, pr, C_PUPIL);
    tft.fillCircle(ex2, eyeY, pr, C_PUPIL);
    // 高光
    tft.fillCircle(ex1 - 2, eyeY - 3, 2, TFT_WHITE);
    tft.fillCircle(ex2 - 2, eyeY - 3, 2, TFT_WHITE);
  }

  // 腮红
  int blushA = (st == FACE_PRESENT) ? 200 : 140;
  tft.fillEllipse(cx - 34, cy + 14, 9, 6, C_BLUSH);
  tft.fillEllipse(cx + 34, cy + 14, 9, 6, C_BLUSH);

  // 嘴
  if (st == FACE_SLEEP) {
    tft.fillEllipse(cx, cy + 22, 5, 4, C_MOUTH);
    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(C_DIM, C_BG);
    tft.drawString("z", 168, 74);
    tft.drawString("Z", 180, 62);
  } else if (st == FACE_PRESENT) {
    tft.drawArc(cx, cy + 16, 20, 15, 20, 160, C_MOUTH, C_SKIN);
  } else {
    tft.drawArc(cx, cy + 18, 15, 11, 25, 155, C_MOUTH, C_SKIN);
  }
}

// ---------- 时间 ----------
void tickClock(unsigned long now) {
  unsigned long total = now / 1000UL;
  int m = baseMin + (int)((total / 60) % 60);
  int h = baseHour + (int)((total / 3600) % 24) + m / 60;
  m %= 60;
  h %= 24;
  if (h != hh || m != mm) {
    hh = h;
    mm = m;
    drawClock();
  }
}

void setup() {
  Serial.begin(115200);
  delay(800);
  Serial.println("\n==== Desktop Companion v1 (local) ====");

  C_BG     = tft.color565(10, 16, 28);
  C_LINE   = tft.color565(38, 56, 86);
  C_SKIN   = tft.color565(250, 214, 165);
  C_EDGE   = tft.color565(255, 236, 205);
  C_PUPIL  = tft.color565(38, 38, 50);
  C_BLUSH  = tft.color565(255, 172, 172);
  C_MOUTH  = tft.color565(150, 84, 64);
  C_DIM    = tft.color565(110, 126, 152);
  C_ACC    = tft.color565(255, 186, 112);
  C_ACC2   = tft.color565(110, 196, 255);

  pinMode(PIN_PIR, INPUT_PULLDOWN);

  tft.init();
  tft.setRotation(1);

  drawStatic();
  drawClock();
  drawClimate();
  drawFace(FACE_IDLE, false);

  lastMotion = millis();
  lastBlink = millis();
  nextBlinkGap = random(2500, 6000);
}

void loop() {
  unsigned long now = millis();

  // --- 人体感应 ---
  if (digitalRead(PIN_PIR) == HIGH) lastMotion = now;

  FaceState ns = FACE_IDLE;
  if (now - lastMotion > SLEEP_AFTER)      ns = FACE_SLEEP;
  else if (now - lastMotion < PRESENT_HOLD) ns = FACE_PRESENT;

  if (ns != faceState) {
    faceState = ns;
    blinkOn = false;
    drawFace(faceState, false);
    Serial.printf("[state] %d\n", (int)faceState);
  }

  // --- 眨眼 ---
  if (faceState != FACE_SLEEP) {
    if (blinkOn && now >= blinkEnd) {
      blinkOn = false;
      drawFace(faceState, false);
    } else if (!blinkOn && (now - lastBlink) > nextBlinkGap) {
      blinkOn = true;
      blinkEnd = now + 130;
      lastBlink = now;
      nextBlinkGap = random(2500, 6500);
      drawFace(faceState, true);
    }
  } else if (blinkOn) {
    blinkOn = false;
    drawFace(FACE_SLEEP, false);
  }

  // --- 时钟 ---
  if (now - lastClockMs >= 500) {
    lastClockMs = now;
    tickClock(now);
  }

  // --- 温湿度 ---
  if (now - lastDhtMs >= 2000) {
    lastDhtMs = now;
    uint8_t t, h;
    bool ok = readDHT11(PIN_DHT, h, t);
    if (ok) {
      bool changed = (!dhtOk) || (t != gTemp) || (h != gHum);
      dhtOk = true;
      gTemp = t;
      gHum = h;
      if (changed) {
        drawClimate();
        Serial.printf("[dht] %uC %u%%\n", t, h);
      }
      dhtEverOk = true;
    } else {
      if (dhtOk || (now - lastDhtTry > 10000)) {
        dhtOk = false;
        drawClimate();
        Serial.println("[dht] read fail");
      }
      lastDhtTry = now;
    }
  }

  delay(10);
}
