/*
 * 桌面伴侣 · A 信息卡版
 *
 * 布局：
 *   顶部 4px 强调色条（按时间变色）
 *   大号数字时钟（7 段字体）
 *   日期/状态行（当前未联网，显示“未对时”）
 *   分隔线
 *   底部：室温 / 湿度 双栏
 *
 * 硬件：
 *   DHT11 DATA -> GPIO4
 *   PIR   OUT  -> GPIO5
 */
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

#define PIN_DHT 4
#define PIN_PIR 6
#define PIN_BL  5     // 背光 BLK 接在 GPIO5，高电平点亮

uint16_t C_BG, C_LINE, C_TEXT, C_DIM, C_TEMP, C_HUM, C_OK, C_ACC;

int hh = 12, mm = 0;
int baseHour = 12;

uint8_t gT = 0, gH = 0;
bool dhtOk = false;
unsigned long lastClockMs = 0, lastDhtMs = 0, lastMotionMs = 0;
bool present = false;

// ---------------- DHT11 ----------------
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
  delay(20);
  digitalWrite(pin, HIGH);
  delayMicroseconds(30);
  pinMode(pin, INPUT_PULLUP);

  if (!waitLevel(pin, LOW, 200)) return false;
  if (!waitLevel(pin, HIGH, 200)) return false;
  if (!waitLevel(pin, LOW, 200)) return false;

  for (int i = 0; i < 40; i++) {
    if (!waitLevel(pin, HIGH, 200)) return false;
    uint32_t t0 = micros();
    if (!waitLevel(pin, LOW, 200)) return false;
    uint32_t dur = micros() - t0;
    data[i >> 3] <<= 1;
    if (dur > 40) data[i >> 3] |= 1;
  }

  if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4]) return false;

  humidity = data[0];
  temperature = data[2];
  return true;
}

// ---------------- 绘制 ----------------
uint16_t accentForHour(int h) {
  if (h >= 6 && h < 10)  return tft.color565(255, 160, 70);   // 晨
  if (h >= 10 && h < 17) return tft.color565(70, 150, 255);   // 昼
  if (h >= 17 && h < 21) return tft.color565(180, 110, 255);  // 暮
  return tft.color565(60, 90, 200);                           // 夜
}

void drawStatic() {
  tft.fillScreen(C_BG);
  tft.fillRect(0, 0, 240, 4, C_ACC);

  tft.drawFastHLine(18, 108, 204, C_LINE);

  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(1);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString("室温", 70, 196);
  tft.drawString("湿度", 170, 196);
  tft.drawString("S2 MINI", 120, 228);
}

void drawTime() {
  char buf[8];
  snprintf(buf, sizeof(buf), "%02d:%02d", hh, mm);
  tft.fillRect(20, 12, 200, 56, C_BG);
  tft.setTextDatum(TC_DATUM);
  tft.setTextFont(7);
  tft.setTextColor(C_TEXT, C_BG);
  tft.drawString(buf, 120, 12);
}

void drawStatusLine() {
  tft.fillRect(20, 72, 200, 26, C_BG);
  tft.setTextDatum(TC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString("未对时", 120, 74);

  // 在线状态点（此版恒为灰）
  tft.fillCircle(216, 84, 4, C_LINE);
}

void drawClimate() {
  tft.fillRect(16, 118, 208, 70, C_BG);

  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(6);

  if (dhtOk) {
    char t[8], h[8];
    snprintf(t, sizeof(t), "%d", gT);
    snprintf(h, sizeof(h), "%d", gH);

    tft.setTextColor(C_TEMP, C_BG);
    tft.drawString(t, 62, 146);
    tft.setTextColor(C_HUM, C_BG);
    tft.drawString(h, 162, 146);

    tft.setTextFont(2);
    tft.setTextColor(C_DIM, C_BG);
    tft.drawString("C", 92, 156);
    tft.drawString("%", 192, 156);
  } else {
    tft.setTextColor(C_LINE, C_BG);
    tft.drawString("--", 70, 146);
    tft.drawString("--", 170, 146);
  }
}

// ---------------- 时间 ----------------
void tickClock(unsigned long now) {
  unsigned long totalSec = now / 1000UL;
  int minute = (int)((totalSec / 60) % 60);
  int hour = baseHour + (int)((totalSec / 3600) % 24) + minute / 60;
  minute %= 60;
  hour %= 24;

  if (hour != hh || minute != mm) {
    hh = hour;
    mm = minute;
    drawTime();
    uint16_t a = accentForHour(hh);
    if (a != C_ACC) {
      C_ACC = a;
      tft.fillRect(0, 0, 240, 4, C_ACC);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(600);
  Serial.println("\n==== Desk Companion: Info Card ====");

  C_BG   = tft.color565(10, 16, 28);
  C_LINE = tft.color565(40, 58, 88);
  C_TEXT = tft.color565(246, 249, 255);
  C_DIM  = tft.color565(110, 126, 152);
  C_TEMP = tft.color565(255, 186, 112);
  C_HUM  = tft.color565(110, 196, 255);
  C_OK   = tft.color565(90, 220, 140);
  C_ACC  = accentForHour(12);

  pinMode(PIN_PIR, INPUT_PULLDOWN);
  pinMode(PIN_BL, OUTPUT);
  digitalWrite(PIN_BL, HIGH);   // 背光常亮

  tft.init();
  tft.setRotation(1);

  drawStatic();
  drawTime();
  drawStatusLine();
  drawClimate();

  lastMotionMs = millis();
}

void loop() {
  unsigned long now = millis();

  // 人体感应
  bool p = (digitalRead(PIN_PIR) == HIGH);
  if (p) lastMotionMs = now;
  if (p != present) {
    present = p;
    tft.fillCircle(216, 84, 4, present ? C_OK : C_LINE);
    Serial.printf("[pir] %s\n", present ? "present" : "away");
  }

  // 时钟
  if (now - lastClockMs >= 500) {
    lastClockMs = now;
    tickClock(now);
  }

  // 温湿度
  if (now - lastDhtMs >= 2000) {
    lastDhtMs = now;
    uint8_t t, h;
    bool ok = readDHT11(PIN_DHT, h, t);
    if (ok) {
      bool changed = (!dhtOk) || (t != gT) || (h != gH);
      dhtOk = true;
      gT = t;
      gH = h;
      if (changed) {
        drawClimate();
        Serial.printf("[dht] %uC %u%%\n", t, h);
      }
    } else if (dhtOk) {
      dhtOk = false;
      drawClimate();
      Serial.println("[dht] fail");
    }
  }

  // 状态心跳（每 5 秒，便于串口确认传感器）
  static unsigned long lastBeat = 0;
  if (now - lastBeat >= 5000) {
    lastBeat = now;
    Serial.printf("[beat] dht=%s T=%u H=%u pir=%d\n",
                  dhtOk ? "ok" : "fail", gT, gH, digitalRead(PIN_PIR));
  }

  delay(10);
}
