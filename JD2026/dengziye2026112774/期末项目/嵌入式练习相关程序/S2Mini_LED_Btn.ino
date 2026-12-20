/*
  S2 Mini 板载 LED + 按键交互版

  - 板载 LED：GPIO15（单色，PWM 调亮度）
  - 板载按键 "0"：GPIO0，按下为 LOW（板上有上拉，这里再开内部上拉）
  - 按一下 0 键 -> 切到下一种效果，串口同步打印；切换时 LED 快闪两下作为"收到"提示
  - 所有效果都是非阻塞的（用 millis 计算相位），所以随时按都能立刻响应
*/
#ifndef LED_BUILTIN
#define LED_BUILTIN 15
#endif

const int LED = LED_BUILTIN;   // GPIO15
const int BTN = 0;             // 板载 "0" 键 = GPIO0
const int FREQ = 5000;
const int BITS = 8;

// ---------------- 各种效果：输入已运行时间 t，返回亮度 0~255 ----------------
uint8_t fxBreath(uint32_t t) {
  float ph = (t % 2000UL) / 2000.0f * 6.2831853f;
  return (uint8_t)((sin(ph) * 0.5f + 0.5f) * 255);
}

uint8_t fxHeartbeat(uint32_t t) {
  uint32_t p = t % 1100UL;
  if (p < 70)  return 255;
  if (p < 160) return 40;
  if (p < 230) return 255;
  return 0;
}

// SOS: ... --- ...   （单位 150ms，字母间隔 3 单位，词间隔 7 单位）
uint8_t fxSOS(uint32_t t) {
  static const uint16_t seg[][2] = {   // {亮, 灭} 毫秒
    {150, 150}, {150, 150}, {150, 450},
    {450, 150}, {450, 150}, {450, 450},
    {150, 150}, {150, 150}, {150, 1050},
  };
  uint32_t period = 0;
  for (int i = 0; i < 9; i++) period += seg[i][0] + seg[i][1];
  uint32_t p = t % period;
  for (int i = 0; i < 9; i++) {
    if (p < seg[i][0]) return 255;
    p -= seg[i][0];
    if (p < seg[i][1]) return 0;
    p -= seg[i][1];
  }
  return 0;
}

uint8_t fxStrobe(uint32_t t) {
  uint32_t p = t % 1200UL;
  if (p < 600) return ((p % 100) < 25) ? 255 : 0;   // 6 次 25ms 快闪
  return 0;
}

uint8_t fxFade(uint32_t t) {
  uint32_t p = t % 2000UL;
  return (p < 1000) ? (uint8_t)(p * 255 / 1000) : (uint8_t)((2000 - p) * 255 / 1000);
}

uint8_t fxCandle(uint32_t t) {
  uint32_t n = t / 60;                       // 每 60ms 换一次亮度
  uint32_t h = n * 2654435761u;              // 简单散列当随机数
  return (uint8_t)(30 + ((h >> 24) % 226));
}

struct Fx { const char *name; uint8_t (*fn)(uint32_t); };

Fx effects[] = {
  { "1/6 breath",         fxBreath    },
  { "2/6 heartbeat",      fxHeartbeat },
  { "3/6 SOS morse",      fxSOS       },
  { "4/6 strobe",         fxStrobe    },
  { "5/6 fade",           fxFade      },
  { "6/6 candle flicker", fxCandle    },
};
const int FX_COUNT = sizeof(effects) / sizeof(effects[0]);

int idx = 0;
uint32_t effectStart = 0;     // 当前效果开始时间
bool btnLast = HIGH;
uint32_t btnChangeAt = 0;

void nextEffect() {
  idx = (idx + 1) % FX_COUNT;
  effectStart = millis();     // 重新计时（切换时会先走 400ms 的"双闪确认"）
  Serial.print("-> ");
  Serial.print(effects[idx].name);
  Serial.println("  (press 0 to switch)");
}

void pollButton() {
  bool s = digitalRead(BTN);
  uint32_t now = millis();
  if (s != btnLast && (now - btnChangeAt) > 40) {   // 40ms 消抖
    btnChangeAt = now;
    btnLast = s;
    if (s == LOW) nextEffect();
  }
}

void setup() {
  Serial.begin(115200);
  delay(800);
  ledcAttach(LED, FREQ, BITS);
  pinMode(BTN, INPUT_PULLUP);
  idx = 0;
  effectStart = millis();

  Serial.println();
  Serial.println("=== S2 Mini LED + button ===");
  Serial.print("LED=GPIO"); Serial.print(LED);
  Serial.print("   BTN=GPIO"); Serial.println(BTN);
  Serial.println("press the '0' button to switch effect");
  Serial.print("-> ");
  Serial.println(effects[idx].name);
}

void loop() {
  pollButton();

  uint32_t since = millis() - effectStart;

  if (since < 400) {
    // 切换确认：快闪两下
    uint8_t v = (since < 80 || (since > 160 && since < 240)) ? 255 : 0;
    ledcWrite(LED, v);
  } else {
    ledcWrite(LED, effects[idx].fn(since - 400));
  }

  // 每 10 秒报一次状态，方便确认程序还活着 / 当前是哪种效果
  static uint32_t lastBeat = 0;
  if (millis() - lastBeat > 10000UL) {
    lastBeat = millis();
    Serial.print("[alive] ");
    Serial.println(effects[idx].name);
  }

  delay(8);
}