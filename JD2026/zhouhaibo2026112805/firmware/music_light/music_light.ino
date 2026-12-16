/* ============================================================
   音乐可视化氛围灯  最终版
   ESP32-S2 + WS2812B 16x16 + INMP441
   接线：LED数据=GPIO16 | I2S SCK=4 WS=6 SD=8 | 按键=GPIO0
   ============================================================ */

#include <WiFi.h>
#include <WebServer.h>
#include <FastLED.h>
#include <driver/i2s_std.h>
#include <math.h>

// ---------------- 用户配置 ----------------
#define SIM_MODE    0
#define LED_PIN     16
#define NUM_LEDS    256
#define MATRIX_W    16
#define MATRIX_H    16
#define BRIGHT_MAX  110
#define PSU_MA      2500
#define BTN_PIN     0

#define I2S_SCK     4
#define I2S_WS      6
#define I2S_SD      8
#define SAMPLE_RATE 16000
#define SAMPLES     256

#define SERPENTINE  1
#define FLIP_X      0
#define FLIP_Y      0

const char* AP_NAME = "MusicLight";
const char* AP_PASS = "12345678";

const uint8_t bandEdge[17] = {2,3,4,6,8,10,13,16,20,25,31,39,49,61,76,95,120};

// ---------------- 全局状态 ----------------
CRGB leds[NUM_LEDS];
WebServer server(80);

uint8_t mode       = 0;
uint8_t brightSet  = 80;
CRGB    fixedColor = CRGB(0, 0, 255);

float   bandLevel[16] = {0};
float   bandPeak[16]  = {1.0f};
uint8_t barH[16]      = {0};
float   capLevel[16]  = {0};

int32_t sampleBuf[SAMPLES];
i2s_chan_handle_t rx = NULL;
bool i2sReady = false;

uint16_t XY(uint8_t x, uint8_t y) {
  if (FLIP_X) x = MATRIX_W - 1 - x;
  if (FLIP_Y) y = MATRIX_H - 1 - y;
  if (SERPENTINE && (y & 1)) return y * MATRIX_W + (MATRIX_W - 1 - x);
  return y * MATRIX_W + x;
}

float goertzel(int bin, int n, float mean) {
  float coeff = 2.0f * cosf(2.0f * PI * bin / SAMPLES);
  float s0 = 0, s1 = 0, s2 = 0;
  for (int i = 0; i < n; i++) {
    s0 = (float)(sampleBuf[i] >> 14) - mean + coeff * s1 - s2;
    s2 = s1;
    s1 = s0;
  }
  float p = s1 * s1 + s2 * s2 - coeff * s1 * s2;
  return (p > 0) ? sqrtf(p) / (float)n : 0.0f;
}

void micInit() {
  i2s_chan_config_t ch = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  if (i2s_new_channel(&ch, NULL, &rx) != ESP_OK) { i2sReady = false; return; }

  i2s_std_config_t cfg = {};
  cfg.clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE);
  cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO);
  cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
  cfg.gpio_cfg.bclk = (gpio_num_t)I2S_SCK;
  cfg.gpio_cfg.ws   = (gpio_num_t)I2S_WS;
  cfg.gpio_cfg.dout = I2S_GPIO_UNUSED;
  cfg.gpio_cfg.din  = (gpio_num_t)I2S_SD;

  if (i2s_channel_init_std_mode(rx, &cfg) != ESP_OK) { i2sReady = false; return; }
  i2sReady = (i2s_channel_enable(rx) == ESP_OK);
}
void applyAGC(float* v) {
  for (int b = 0; b < 16; b++) {
    float x = v[b];
    if (x > bandPeak[b]) bandPeak[b] = x;
    else                 bandPeak[b] *= 0.999f;
    if (bandPeak[b] < 1.0f) bandPeak[b] = 1.0f;
    float h = constrain(x / bandPeak[b], 0.0f, 1.0f);
    bandLevel[b] = bandLevel[b] * 0.55f + h * 0.45f;
  }
}

void simBands() {
  static float t = 0;
  static float beat = 0;
  t += 0.05f;
  if (random(0, 100) < 3) beat = 1.0f;
  beat *= 0.88f;

  for (int b = 0; b < 16; b++) {
    float base = 0.35f + 0.30f * sinf(t * (0.7f + b * 0.09f) + b * 1.3f);
    float wob  = 0.15f * sinf(t * (1.9f + b * 0.21f) + b);
    float v = base + wob + beat * (b < 4 ? 0.55f : 0.12f);
    v *= 0.75f + 0.25f * sinf(t * 0.23f);
    v = constrain(v + random(-8, 9) / 100.0f, 0.0f, 1.0f);
    bandLevel[b] = bandLevel[b] * 0.55f + v * 0.45f;
  }
}

void sampleAudio() {
#if SIM_MODE
  simBands();
#else
  if (!i2sReady) { simBands(); return; }

  static uint32_t lastData = 0;
  size_t bytes = 0;
  i2s_channel_read(rx, sampleBuf, sizeof(sampleBuf), &bytes, pdMS_TO_TICKS(20));

  if (bytes == 0) {
    if (millis() - lastData > 2000) simBands();
    return;
  }
  lastData = millis();

  int n = bytes / 4;
  if (n > SAMPLES) n = SAMPLES;

  float mean = 0;
  for (int i = 0; i < n; i++) mean += (float)(sampleBuf[i] >> 14);
  mean /= (float)n;

  float v[16];
  for (int b = 0; b < 16; b++) {
    float mx = 0;
    for (int bin = bandEdge[b]; bin < bandEdge[b + 1]; bin++) {
      float m = goertzel(bin, n, mean);
      if (m > mx) mx = m;
    }
    v[b] = mx;
  }
  applyAGC(v);
#endif
}

void renderSpectrum() {
  FastLED.clear();
  for (uint8_t x = 0; x < MATRIX_W; x++) {
    uint8_t h = barH[x];
    if (h > MATRIX_H) h = MATRIX_H;
    for (uint8_t y = 0; y < h; y++) {
      uint8_t hue = (uint8_t)map(y, 0, MATRIX_H - 1, 96, 0);
      leds[XY(x, y)] = CHSV(hue, 255, 255);
    }
    uint8_t c = (uint8_t)capLevel[x];
    if (c > 0 && c != h) leds[XY(x, c - 1)] = CRGB(50, 50, 50);
  }
}

void renderBreath() {
  float ph = (millis() % 4000) / 4000.0f;
  float s = 0.5f - 0.5f * cosf(ph * 2.0f * PI);
  uint8_t v = (uint8_t)(25 + 230 * s);
  fill_solid(leds, NUM_LEDS, fixedColor);
  nscale8(leds, NUM_LEDS, v);
}

void renderFixed() { fill_solid(leds, NUM_LEDS, fixedColor); }
void renderOff()   { FastLED.clear(); }

void bootAnimation() {
  for (int r = 0; r < 9; r++) {
    FastLED.clear();
    for (int x = 0; x < MATRIX_W; x++)
      for (int y = 0; y < MATRIX_H; y++) {
        int dx = x - 7, dy = y - 7;
        if (abs(dx) + abs(dy) <= r) leds[XY(x, y)] = CRGB(0, 0, 30 + r * 20);
      }
    FastLED.show();
    delay(55);
  }
  FastLED.clear();
  FastLED.show();
}

void handleButton() {
  static bool last = HIGH;
  static uint32_t downMs = 0;
  bool now = digitalRead(BTN_PIN);

  if (now == last) return;
  delay(15);                          // 消抖
  now = digitalRead(BTN_PIN);
  if (now == last) return;

  if (now == LOW) {
    downMs = millis();                // 按下，记时间
  } else {
    uint32_t held = millis() - downMs;
    if (held > 600) {                 // 长按：换颜色
      static const CRGB pal[8] = {
        CRGB(0, 0, 255), CRGB(255, 0, 0), CRGB(0, 255, 0), CRGB(128, 0, 255),
        CRGB(0, 255, 255), CRGB(255, 128, 0), CRGB(255, 0, 128), CRGB(255, 255, 255)
      };
      static uint8_t ci = 0;
      ci = (ci + 1) % 8;
      fixedColor = pal[ci];
      Serial.printf("color -> %d\n", ci);
    } else {                          // 短按：切模式
      mode = (mode + 1) % 4;
      Serial.printf("mode -> %d\n", mode);
    }
  }
  last = now;
}

void debugPrint() {
  static uint32_t t = 0;
  if (millis() - t < 500) return;
  t = millis();
  Serial.printf("mode=%d br=%d i2s=%d |", mode, brightSet, i2sReady);
  for (int b = 0; b < 16; b++) Serial.printf(" %d", barH[b]);
  Serial.println();
}
const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>MusicLight</title>
<style>
body{font-family:sans-serif;background:#111;color:#eee;padding:20px;max-width:480px;margin:auto}
h2{font-weight:400}h3{color:#888;font-weight:400;margin-top:26px}
input[type=range]{width:100%}
button{background:#222;color:#eee;border:1px solid #444;border-radius:8px;padding:10px 14px;margin:4px 4px 0 0}
input[type=color]{width:100%;height:50px;border:none;background:#111}
</style></head><body>
<h2>MusicLight</h2>
<h3>亮度 <span id="bv">80</span></h3>
<input type="range" id="br" min="0" max="110" value="80" oninput="setBr(this.value)">
<h3>模式</h3>
<button onclick="setMd(0)">频谱</button>
<button onclick="setMd(1)">呼吸</button>
<button onclick="setMd(2)">固定色</button>
<button onclick="setMd(3)">熄灭</button>
<h3>颜色</h3>
<p>
<button onclick="setCl('FF0000')">红</button>
<button onclick="setCl('00FF00')">绿</button>
<button onclick="setCl('0000FF')">蓝</button>
<button onclick="setCl('8000FF')">紫</button>
<button onclick="setCl('00FFFF')">青</button>
<button onclick="setCl('FF8000')">橙</button>
<button onclick="setCl('FF0080')">粉</button>
<button onclick="setCl('FFFFFF')">白</button>
</p >
<script>
function req(q){fetch('/api?'+q).catch(e=>{});}
function setBr(v){document.getElementById('bv').textContent=v;req('br='+v);}
function setMd(m){req('md='+m);}
function setCl(c){req('cl='+c);}
</script></body></html>
)rawliteral";

void handleRoot() { server.send_P(200, "text/html", PAGE); }

void handleApi() {
  if (server.hasArg("br")) brightSet = constrain(server.arg("br").toInt(), 0, BRIGHT_MAX);
  if (server.hasArg("md")) { int m = server.arg("md").toInt(); if (m >= 0 && m <= 3) mode = m; }
  if (server.hasArg("cl")) {
    String s = server.arg("cl");
    s.replace("#", "");
    long v = strtol(s.c_str(), NULL, 16);
    fixedColor = CRGB((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
  }
  char buf[80];
  snprintf(buf, sizeof(buf), "{\"br\":%d,\"md\":%d,\"cl\":\"#%02X%02X%02X\"}",
           brightSet, mode, fixedColor.r, fixedColor.g, fixedColor.b);
  server.send(200, "application/json", buf);
}

void setup() {
  Serial.begin(115200);
  Serial.println("BOOT OK");

  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, PSU_MA);
  FastLED.setBrightness(brightSet);
  bootAnimation();

  pinMode(BTN_PIN, INPUT_PULLUP);
  micInit();
  Serial.printf("I2S=%d\n", i2sReady);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_NAME, AP_PASS);
  Serial.print("AP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/api", handleApi);
  server.begin();
}

void loop() {
  server.handleClient();
  handleButton();

  if (mode != 3) {
    sampleAudio();
    for (int b = 0; b < 16; b++) {
      barH[b] = (uint8_t)constrain((int)(bandLevel[b] * MATRIX_H + 0.5f), 0, MATRIX_H);
      if (barH[b] >= capLevel[b]) capLevel[b] = barH[b];
      else capLevel[b] -= 0.35f;
      if (capLevel[b] < 0) capLevel[b] = 0;
    }
  }

  switch (mode) {
    case 0:  renderSpectrum(); break;
    case 1:  renderBreath();   break;
    case 2:  renderFixed();    break;
    default: renderOff();      break;
  }

  FastLED.setBrightness(brightSet);
  FastLED.show();

  debugPrint();
  delay(2);
}