/*
  S2 Mini 板载 LED 花样演示

  这块板的 LED 在 GPIO15 上，是「单色」LED（不是 WS2812 彩灯），
  所以花样靠 PWM 调亮度做出来：呼吸、心跳、SOS、频闪、渐亮渐灭、烛光闪烁。
  每 4.5 秒换一种，串口 115200 会打印当前是哪种。
*/
#ifndef LED_BUILTIN
#define LED_BUILTIN 15
#endif

const int LED  = LED_BUILTIN;
const int FREQ = 5000;   // PWM 频率 5kHz
const int BITS = 8;      // 8 位分辨率，占空比 0~255

void bright(uint8_t v) { ledcWrite(LED, v); }
void on()  { ledcWrite(LED, 255); }
void off() { ledcWrite(LED, 0); }

// 1) 呼吸灯：正弦调亮度
void fxBreath(uint32_t dur) {
  uint32_t t0 = millis();
  while (millis() - t0 < dur) {
    float ph = (millis() - t0) % 2000UL / 2000.0f * 6.2831853f;
    bright((uint8_t)((sin(ph) * 0.5f + 0.5f) * 255));
    delay(10);
  }
  off();
}

// 2) 心跳：两下快跳 + 停顿
void fxHeartbeat(uint32_t dur) {
  uint32_t t0 = millis();
  while (millis() - t0 < dur) {
    bright(255); delay(70);
    bright(40);  delay(90);
    bright(255); delay(70);
    bright(0);   delay(600);
  }
}

// 3) SOS 摩斯码：... --- ...
void fxSOS(uint32_t dur) {
  uint32_t t0 = millis();
  auto dot  = []() { on(); delay(150); off(); delay(150); };
  auto dash = []() { on(); delay(450); off(); delay(150); };
  while (millis() - t0 < dur) {
    dot(); dot(); dot();
    delay(300);
    dash(); dash(); dash();
    delay(300);
    dot(); dot(); dot();
    delay(900);
  }
}

// 4) 频闪：一串短闪
void fxStrobe(uint32_t dur) {
  uint32_t t0 = millis();
  while (millis() - t0 < dur) {
    for (int i = 0; i < 6; i++) { on(); delay(25); off(); delay(75); }
    delay(500);
  }
}

// 5) 渐亮渐灭：线性
void fxFade(uint32_t dur) {
  uint32_t t0 = millis();
  while (millis() - t0 < dur) {
    for (int v = 0; v <= 255; v += 3) { bright(v); delay(6); }
    for (int v = 255; v >= 0; v -= 3) { bright(v); delay(6); }
  }
  off();
}

// 6) 烛光：随机闪烁
void fxCandle(uint32_t dur) {
  uint32_t t0 = millis();
  while (millis() - t0 < dur) {
    bright((uint8_t)random(20, 256));
    delay(random(30, 90));
  }
  off();
}

struct Effect { const char *name; void (*fn)(uint32_t); };

Effect effects[] = {
  { "1/6 breath", fxBreath },
  { "2/6 heartbeat", fxHeartbeat },
  { "3/6 SOS morse", fxSOS },
  { "4/6 strobe", fxStrobe },
  { "5/6 fade", fxFade },
  { "6/6 candle flicker", fxCandle },
};
const int FX_COUNT = sizeof(effects) / sizeof(effects[0]);
const uint32_t DURATION = 4500;   // 每种持续 4.5 秒

void setup() {
  Serial.begin(115200);
  delay(800);
  ledcAttach(LED, FREQ, BITS);
  Serial.println();
  Serial.println("=== S2 Mini LED effects ===");
  Serial.print("LED pin: ");
  Serial.println(LED);
}

void loop() {
  for (int i = 0; i < FX_COUNT; i++) {
    Serial.print("effect: ");
    Serial.println(effects[i].name);
    effects[i].fn(DURATION);
    off();
  }
  Serial.println("--- one full round done, repeat ---");
}