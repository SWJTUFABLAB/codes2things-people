/*
 * 桌面伴侣 v3 —— 信息卡 + 配网 + 对时 + 自动亮度/换页
 *
 * 状态机：
 *   ACTIVE : PIR 有人       -> 背光 100%，显示 时间+日期+温湿度
 *   IDLE   : 无人 10 秒     -> 背光 45%，只显示 时间+日期
 *   SLEEP  : 无人 5 分钟    -> 背光 12%，只显示 时间+日期
 *
 * 硬件：
 *   屏幕 35/36/34/38/37，背光 BLK -> GPIO5 (PWM)
 *   DHT11 DATA -> GPIO4，PIR OUT -> GPIO6
 */
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <FS.h>
using namespace fs;
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <time.h>

TFT_eSPI tft = TFT_eSPI();

#define PIN_DHT 4
#define PIN_PIR 6
#define PIN_BL  5

#define BRI_ACTIVE 255
#define BRI_IDLE   115
#define BRI_SLEEP  30
#define IDLE_AFTER 10000UL
#define SLEEP_AFTER 300000UL

WebServer server(80);
DNSServer dnsServer;
Preferences prefs;

bool provMode = false;
bool wifiOk = false;
bool timeOk = false;
String wifiSsid, wifiPass;

uint16_t C_BG, C_LINE, C_TEXT, C_DIM, C_TEMP, C_HUM, C_OK, C_ERR, C_ACC;

uint8_t gT = 0, gH = 0;
bool dhtOk = false;
uint8_t dhtFail = 0;
bool present = false;

// 天气
float outTemp = 0;
int outCode = -1;
bool weatherOk = false;
unsigned long lastWeatherMs = 0;
#define WEATHER_LAT 30.75f
#define WEATHER_LON 103.97f
#define WEATHER_PERIOD (30UL * 60UL * 1000UL)

int lastHh = -1, lastMm = -1, lastDay = -1;
unsigned long lastClockMs = 0, lastDhtMs = 0, lastMotionMs = 0, lastBeat = 0, lastFadeMs = 0;

// 0 = 时钟页, 1 = 信息页
uint8_t curScreen = 1;
uint8_t mode = 0;            // 0 ACTIVE, 1 IDLE, 2 SLEEP
int curBri = BRI_ACTIVE;
int targetBri = BRI_ACTIVE;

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

  noInterrupts();
  bool ok = true;
  if (!waitLevel(pin, LOW, 200)) ok = false;
  else if (!waitLevel(pin, HIGH, 200)) ok = false;
  else if (!waitLevel(pin, LOW, 200)) ok = false;
  else {
    for (int i = 0; i < 40; i++) {
      if (!waitLevel(pin, HIGH, 200)) { ok = false; break; }
      uint32_t t0 = micros();
      if (!waitLevel(pin, LOW, 200)) { ok = false; break; }
      uint32_t dur = micros() - t0;
      data[i >> 3] <<= 1;
      if (dur > 40) data[i >> 3] |= 1;
    }
  }
  interrupts();

  if (!ok) return false;
  if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4]) return false;

  humidity = data[0];
  temperature = data[2];
  return true;
}

// ---------------- 背光 ----------------
void setBriTarget(int v) {
  targetBri = v;
}

void fadeBacklight() {
  unsigned long now = millis();
  if (now - lastFadeMs < 25) return;
  lastFadeMs = now;

  if (curBri < targetBri)      curBri = min(targetBri, curBri + 6);
  else if (curBri > targetBri) curBri = max(targetBri, curBri - 3);

  ledcWrite(PIN_BL, curBri);
}

// ---------------- 界面 ----------------
uint16_t accentForHour(int h) {
  if (h >= 6 && h < 10)  return tft.color565(255, 160, 70);
  if (h >= 10 && h < 17) return tft.color565(70, 150, 255);
  if (h >= 17 && h < 21) return tft.color565(180, 110, 255);
  return tft.color565(60, 90, 200);
}

void formatDate(char *out, size_t n) {
  if (!timeOk) { snprintf(out, n, "SYNCING"); return; }
  struct tm t;
  if (!getLocalTime(&t, 10)) { snprintf(out, n, "SYNCING"); return; }
  const char *wd = "SUN MON TUE WED THU FRI SAT" + (t.tm_wday * 4);
  snprintf(out, n, "%02d/%02d %c%c%c", t.tm_mon + 1, t.tm_mday, wd[0], wd[1], wd[2]);
}

const char *weatherText(int c) {
  if (c == 0) return "CLEAR";
  if (c == 1 || c == 2) return "PARTLY";
  if (c == 3) return "CLOUDY";
  if (c == 45 || c == 48) return "FOG";
  if (c >= 51 && c <= 57) return "DRIZZLE";
  if (c >= 61 && c <= 67) return "RAIN";
  if (c >= 71 && c <= 77) return "SNOW";
  if (c >= 80 && c <= 82) return "SHOWERS";
  if (c == 85 || c == 86) return "SNOW";
  if (c >= 95) return "STORM";
  return "--";
}

bool fetchWeather() {
  WiFiClient client;
  if (!client.connect("api.open-meteo.com", 80)) {
    Serial.println("[weather] connect fail");
    return false;
  }
  String path = "/v1/forecast?latitude=";
  path += String(WEATHER_LAT, 2);
  path += "&longitude=";
  path += String(WEATHER_LON, 2);
  path += "&current=temperature_2m,weather_code";

  client.print("GET " + path + " HTTP/1.1\r\n");
  client.print("Host: api.open-meteo.com\r\n");
  client.print("Connection: close\r\n\r\n");

  unsigned long t0 = millis();
  while (!client.available() && millis() - t0 < 6000) delay(10);
  if (!client.available()) { client.stop(); Serial.println("[weather] no response"); return false; }

  String body;
  body.reserve(2048);
  t0 = millis();
  while (millis() - t0 < 6000) {
    while (client.available()) body += (char)client.read();
    if (!client.connected() && !client.available()) break;
    delay(5);
  }
  client.stop();

  if (body.length() < 60) {
    Serial.printf("[weather] short body len=%u: %s\n", body.length(), body.c_str());
    return false;
  }

  int cur = body.indexOf("\"current\":");
  if (cur < 0) {
    Serial.printf("[weather] no current block, head: %s\n", body.substring(0, 120).c_str());
    return false;
  }
  int i = body.indexOf("\"temperature_2m\":", cur);
  int j = body.indexOf("\"weather_code\":", cur);
  if (i < 0 || j < 0) { Serial.println("[weather] parse fail"); return false; }

  outTemp = atof(body.c_str() + i + 17);
  outCode = atoi(body.c_str() + j + 15);
  weatherOk = true;
  Serial.printf("[weather] %.1fC code=%d\n", outTemp, outCode);
  return true;
}

void drawClockScreen() {
  tft.fillScreen(C_BG);
  tft.fillRect(0, 0, 240, 4, C_ACC);

  char buf[8];
  if (timeOk) snprintf(buf, sizeof(buf), "%02d:%02d", lastHh, lastMm);
  else        snprintf(buf, sizeof(buf), "--:--");

  tft.setTextDatum(TC_DATUM);
  tft.setTextFont(7);
  tft.setTextColor(C_TEXT, C_BG);
  tft.drawString(buf, 120, 62);

  char dateBuf[24];
  formatDate(dateBuf, sizeof(dateBuf));
  tft.setTextFont(2);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString(dateBuf, 120, 132);

  // 天气
  char wbuf[28];
  if (weatherOk) {
    int t = (int)(outTemp + (outTemp >= 0 ? 0.5f : -0.5f));
    snprintf(wbuf, sizeof(wbuf), "%dC %s", t, weatherText(outCode));
  } else {
    snprintf(wbuf, sizeof(wbuf), "--C");
  }
  tft.setTextDatum(TC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(C_TEMP, C_BG);
  tft.drawString(wbuf, 120, 158);

  tft.setTextFont(1);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString(wifiOk ? "ONLINE" : "OFFLINE", 120, 184);
  tft.drawString("S2 MINI", 120, 228);

  tft.fillCircle(120, 204, 3, present ? C_OK : C_LINE);
}

void drawInfoScreen() {
  tft.fillScreen(C_BG);
  tft.fillRect(0, 0, 240, 4, C_ACC);
  tft.drawFastHLine(18, 108, 204, C_LINE);

  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(1);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString("ROOM", 70, 196);
  tft.drawString("HUMID", 170, 196);
  tft.drawString("S2 MINI", 120, 228);

  char buf[8];
  if (timeOk) snprintf(buf, sizeof(buf), "%02d:%02d", lastHh, lastMm);
  else        snprintf(buf, sizeof(buf), "--:--");
  tft.setTextDatum(TC_DATUM);
  tft.setTextFont(7);
  tft.setTextColor(C_TEXT, C_BG);
  tft.drawString(buf, 120, 12);

  char dateBuf[24];
  formatDate(dateBuf, sizeof(dateBuf));
  tft.setTextDatum(TC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString(dateBuf, 120, 76);

  tft.setTextDatum(TR_DATUM);
  tft.setTextFont(1);
  tft.setTextColor(wifiOk ? C_OK : C_ERR, C_BG);
  tft.drawString(wifiOk ? "ONLINE" : "OFFLINE", 224, 82);
  tft.fillCircle(18, 84, 4, present ? C_OK : C_LINE);

  // 温湿度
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

void drawScreen() {
  if (curScreen == 0) drawClockScreen();
  else                drawInfoScreen();
}

void drawPortalScreen() {
  tft.fillScreen(C_BG);
  tft.fillRect(0, 0, 240, 4, tft.color565(255, 170, 60));

  tft.setTextDatum(TC_DATUM);
  tft.setTextFont(4);
  tft.setTextColor(C_TEXT, C_BG);
  tft.drawString("SETUP MODE", 120, 26);

  tft.setTextFont(2);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString("1. Join WiFi:", 120, 76);
  tft.setTextFont(4);
  tft.setTextColor(C_OK, C_BG);
  tft.drawString("DeskMate", 120, 96);

  tft.setTextFont(2);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString("2. Open browser:", 120, 136);
  tft.setTextFont(4);
  tft.setTextColor(C_HUM, C_BG);
  tft.drawString("192.168.4.1", 120, 156);

  tft.setTextFont(1);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString("3. choose network, enter password", 120, 196);
  tft.drawString("S2 MINI", 120, 228);
}

// ---------------- 配网 ----------------
String htmlEscape(const String &s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '&') o += "&amp;";
    else if (c == '"') o += "&quot;";
    else o += c;
  }
  return o;
}

void handleRoot() {
  int n = WiFi.scanNetworks();
  String opts;
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i);
    opts += "<option value=\"" + htmlEscape(s) + "\">" + htmlEscape(s);
    if (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) opts += " (open)";
    opts += "</option>";
  }
  if (n == 0) opts = "<option value=\"\">(no network found)</option>";

  String page = R"HTML(<!DOCTYPE html><html><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>DeskMate Setup</title>
<style>
body{font-family:system-ui,Arial,sans-serif;background:#0b1220;color:#e8eefc;margin:0;padding:24px}
h2{margin:0 0 6px;font-size:20px}p{color:#8fa3c8;font-size:13px;margin:0 0 18px}
label{display:block;font-size:13px;color:#9fb3d6;margin:14px 0 6px}
input,select{width:100%;box-sizing:border-box;padding:12px;border-radius:10px;border:1px solid #2b3f63;background:#111c31;color:#e8eefc;font-size:15px}
button{margin-top:22px;width:100%;padding:14px;border:0;border-radius:10px;background:#2f7cf6;color:#fff;font-size:16px}
.tip{margin-top:14px;font-size:12px;color:#6b7fa3}
</style></head><body>
<h2>DeskMate 配网</h2><p>选择要连接的 WiFi，输入密码后保存</p>
<form method="POST" action="/save">
<label>WiFi 名称</label>
<select name="s">)HTML" + opts + R"HTML(</select>
<label>密码</label>
<input name="p" type="password" placeholder="留空表示开放网络">
<button type="submit">保存并重启</button>
</form><div class="tip">保存后设备会重启并尝试连接，界面会显示 ONLINE</div>
</body></html>)HTML";

  server.send(200, "text/html; charset=utf-8", page);
}

void handleSave() {
  String s = server.arg("s");
  String p = server.arg("p");

  prefs.begin("wifi", false);
  prefs.putString("ssid", s);
  prefs.putString("pass", p);
  prefs.end();

  server.send(200, "text/html; charset=utf-8",
              "<!DOCTYPE html><html><head><meta charset='utf-8'>"
              "<meta name='viewport' content='width=device-width,initial-scale=1'></head>"
              "<body style='font-family:sans-serif;background:#0b1220;color:#e8eefc;padding:30px'>"
              "<h3>已保存</h3><p>设备正在重启并连接 WiFi，请稍候…</p></body></html>");

  delay(1200);
  ESP.restart();
}

void startPortal() {
  provMode = true;
  WiFi.mode(WIFI_AP);
  WiFi.softAP("DeskMate");
  IPAddress ip = WiFi.softAPIP();

  dnsServer.start(53, "*", ip);
  server.on("/", handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.onNotFound([]() {
    server.sendHeader("Location", "http://192.168.4.1/", true);
    server.send(302, "text/plain", "");
  });
  server.begin();

  setBriTarget(BRI_ACTIVE);
  drawPortalScreen();
  Serial.printf("[ap] ssid=DeskMate ip=%s\n", ip.toString().c_str());
}

// ---------------- 时间 ----------------
void updateClock() {
  struct tm t;
  if (!getLocalTime(&t, 10)) return;

  timeOk = true;
  if (t.tm_hour != lastHh || t.tm_min != lastMm || t.tm_mday != lastDay) {
    lastHh = t.tm_hour;
    lastMm = t.tm_min;
    lastDay = t.tm_mday;

    uint16_t a = accentForHour(lastHh);
    bool accChanged = (a != C_ACC);
    if (accChanged) C_ACC = a;

    drawScreen();
  }
}

// ---------------- 状态机 ----------------
void enterMode(uint8_t m) {
  if (mode == m) return;
  mode = m;

  if (m == 0) {                 // ACTIVE
    curScreen = 1;
    setBriTarget(BRI_ACTIVE);
  } else if (m == 1) {          // IDLE
    curScreen = 0;
    setBriTarget(BRI_IDLE);
  } else {                      // SLEEP
    curScreen = 0;
    setBriTarget(BRI_SLEEP);
  }
  drawScreen();
  Serial.printf("[mode] %u\n", m);
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println("\n==== DeskMate v3 ====");

  pinMode(PIN_PIR, INPUT_PULLDOWN);

  ledcAttach(PIN_BL, 5000, 8);
  ledcWrite(PIN_BL, BRI_ACTIVE);

  tft.init();
  tft.setRotation(1);

  C_BG   = tft.color565(10, 16, 28);
  C_LINE = tft.color565(40, 58, 88);
  C_TEXT = tft.color565(246, 249, 255);
  C_DIM  = tft.color565(120, 138, 168);
  C_TEMP = tft.color565(255, 186, 112);
  C_HUM  = tft.color565(110, 196, 255);
  C_OK   = tft.color565(90, 220, 140);
  C_ERR  = tft.color565(255, 120, 120);
  C_ACC  = accentForHour(12);

  prefs.begin("wifi", true);
  wifiSsid = prefs.getString("ssid", "");
  wifiPass = prefs.getString("pass", "");
  prefs.end();

  if (wifiSsid.length() == 0) {
    Serial.println("[wifi] no credentials -> portal");
    startPortal();
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());

    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 12000) {
      delay(200);
      fadeBacklight();
    }

    if (WiFi.status() == WL_CONNECTED) {
      wifiOk = true;
      Serial.printf("[wifi] connected ip=%s\n", WiFi.localIP().toString().c_str());
      WiFi.setSleep(false);
      configTime(8 * 3600, 0, "ntp.aliyun.com", "ntp.tencent.com", "pool.ntp.org");

      fetchWeather();
      lastWeatherMs = millis();

      drawScreen();
    } else {
      Serial.println("[wifi] connect failed -> portal");
      startPortal();
    }
  }

  lastMotionMs = millis();
}

void loop() {
  fadeBacklight();

  if (provMode) {
    dnsServer.processNextRequest();
    server.handleClient();
    return;
  }

  unsigned long now = millis();

  // 串口调试命令：发 w 立刻拉一次天气
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'w' || c == 'W') {
      bool ok = fetchWeather();
      Serial.printf("[wcmd] ok=%d temp=%.1f code=%d\n", ok, outTemp, outCode);
      if (ok && curScreen == 0) drawScreen();
    }
  }

  // PIR
  bool p = (digitalRead(PIN_PIR) == HIGH);
  if (p) lastMotionMs = now;
  if (p != present) {
    present = p;
    Serial.printf("[pir] %s\n", present ? "present" : "away");
    drawScreen();
  }

  // 状态切换
  unsigned long idle = now - lastMotionMs;
  if (idle > SLEEP_AFTER)      enterMode(2);
  else if (idle > IDLE_AFTER)  enterMode(1);
  else if (present)            enterMode(0);

  // 时钟
  if (now - lastClockMs >= 500) {
    lastClockMs = now;
    updateClock();
  }

  // 天气刷新：正常 30 分钟一次，失败则每分钟重试
  unsigned long wxGap = weatherOk ? WEATHER_PERIOD : 60000UL;
  if (wifiOk && (now - lastWeatherMs >= wxGap)) {
    lastWeatherMs = now;
    if (fetchWeather() && curScreen == 0) drawScreen();
  }

  // 温湿度
  if (now - lastDhtMs >= 2000) {
    lastDhtMs = now;
    uint8_t t, h;
    if (readDHT11(PIN_DHT, h, t)) {
      dhtFail = 0;
      bool changed = (!dhtOk) || (t != gT) || (h != gH);
      dhtOk = true;
      gT = t;
      gH = h;
      if (changed && curScreen == 1) drawScreen();
    } else {
      if (dhtFail < 255) dhtFail++;
      if (dhtFail >= 5 && dhtOk) {
        dhtOk = false;
        if (curScreen == 1) drawScreen();
      }
    }
  }

  // 心跳
  if (now - lastBeat >= 5000) {
    lastBeat = now;
    Serial.printf("[beat] mode=%u wifi=%d time=%d dht=%s T=%u H=%u pir=%d bri=%d wx=%s %.1f/%d\n",
                  mode, wifiOk, timeOk, dhtOk ? "ok" : "fail", gT, gH,
                  digitalRead(PIN_PIR), curBri,
                  weatherOk ? "ok" : "no", outTemp, outCode);
  }

  delay(10);
}
