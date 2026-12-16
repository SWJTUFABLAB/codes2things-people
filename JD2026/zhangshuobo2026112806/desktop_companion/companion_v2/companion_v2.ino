/*
 * 桌面伴侣 v2 —— 信息卡 + 手机配网 + NTP 对时
 *
 * 配网流程：
 *   1. 开机先从 NVS 读 WiFi，连上就走正常流程
 *   2. 连不上（或没保存过）-> 开热点 "DeskMate"，手机连上后浏览器打开 192.168.4.1
 *   3. 网页里选 WiFi、填密码，保存后自动重启
 *
 * 硬件：
 *   DHT11 DATA -> GPIO4
 *   PIR   OUT  -> GPIO6
 *   背光  BLK  -> GPIO5（高电平点亮）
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
int lastHh = -1, lastMm = -1, lastDay = -1;
unsigned long lastClockMs = 0, lastDhtMs = 0, lastMotionMs = 0, lastBeat = 0;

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

  // 读取时序对中断敏感，关中断保护（约 5ms）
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

// ---------------- 界面 ----------------
uint16_t accentForHour(int h) {
  if (h >= 6 && h < 10)  return tft.color565(255, 160, 70);
  if (h >= 10 && h < 17) return tft.color565(70, 150, 255);
  if (h >= 17 && h < 21) return tft.color565(180, 110, 255);
  return tft.color565(60, 90, 200);
}

void drawStatic() {
  tft.fillScreen(C_BG);
  tft.fillRect(0, 0, 240, 4, C_ACC);
  tft.drawFastHLine(18, 108, 204, C_LINE);

  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(1);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString("ROOM", 70, 196);
  tft.drawString("HUMID", 170, 196);
  tft.drawString("S2 MINI", 120, 228);
}

void drawTime(bool haveTime) {
  char buf[8];
  if (haveTime) snprintf(buf, sizeof(buf), "%02d:%02d", lastHh, lastMm);
  else          snprintf(buf, sizeof(buf), "--:--");

  tft.fillRect(20, 12, 200, 56, C_BG);
  tft.setTextDatum(TC_DATUM);
  tft.setTextFont(7);
  tft.setTextColor(C_TEXT, C_BG);
  tft.drawString(buf, 120, 12);
}

void drawDateLine(const char *dateStr, const char *status, bool online) {
  tft.fillRect(14, 72, 212, 26, C_BG);

  tft.setTextDatum(TC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(C_DIM, C_BG);
  tft.drawString(dateStr, 120, 76);

  tft.setTextDatum(TR_DATUM);
  tft.setTextFont(1);
  tft.setTextColor(online ? C_OK : C_ERR, C_BG);
  tft.drawString(status, 224, 82);

  // PIR 指示点
  tft.fillCircle(18, 84, 4, present ? C_OK : C_LINE);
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

  String page = "<!DOCTYPE html><html><head><meta charset='utf-8'>"
                "<meta name='viewport' content='width=device-width,initial-scale=1'></head>"
                "<body style='font-family:sans-serif;background:#0b1220;color:#e8eefc;padding:30px'>"
                "<h3>已保存</h3><p>设备正在重启并连接 WiFi，请稍候…</p></body></html>";
  server.send(200, "text/html; charset=utf-8", page);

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

  drawPortalScreen();
  Serial.printf("[ap] ssid=DeskMate ip=%s\n", ip.toString().c_str());
}

// ---------------- 时间 ----------------
const char *WEEK[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

void updateClock() {
  struct tm t;
  if (!getLocalTime(&t, 10)) return;

  timeOk = true;
  int hh = t.tm_hour, mm = t.tm_min;
  int day = t.tm_mday;

  if (hh != lastHh || mm != lastMm) {
    lastHh = hh;
    lastMm = mm;
    drawTime(true);
    uint16_t a = accentForHour(hh);
    if (a != C_ACC) {
      C_ACC = a;
      tft.fillRect(0, 0, 240, 4, C_ACC);
    }
  }

  if (day != lastDay) {
    lastDay = day;
    char buf[24];
    snprintf(buf, sizeof(buf), "%02d/%02d %s", t.tm_mon + 1, t.tm_mday, WEEK[t.tm_wday]);
    drawDateLine(buf, wifiOk ? "ONLINE" : "OFFLINE", wifiOk);
  }
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println("\n==== DeskMate v2 ====");

  pinMode(PIN_BL, OUTPUT);
  digitalWrite(PIN_BL, HIGH);
  pinMode(PIN_PIR, INPUT_PULLDOWN);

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

  // 读已保存的 WiFi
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
    }

    if (WiFi.status() == WL_CONNECTED) {
      wifiOk = true;
      Serial.printf("[wifi] connected ip=%s\n", WiFi.localIP().toString().c_str());
      WiFi.setSleep(false);            // 减少延迟抖动，DHT 时序更稳
      configTime(8 * 3600, 0, "ntp.aliyun.com", "ntp.tencent.com", "pool.ntp.org");

      drawStatic();
      drawTime(false);
      drawDateLine("SYNCING", "SYNC", true);
      drawClimate();
    } else {
      Serial.println("[wifi] connect failed -> portal");
      startPortal();
    }
  }

  lastMotionMs = millis();
}

void loop() {
  if (provMode) {
    dnsServer.processNextRequest();
    server.handleClient();
    return;
  }

  unsigned long now = millis();

  // 时间
  if (now - lastClockMs >= 500) {
    lastClockMs = now;
    updateClock();
  }

  // PIR
  bool p = (digitalRead(PIN_PIR) == HIGH);
  if (p) lastMotionMs = now;
  if (p != present) {
    present = p;
    tft.fillCircle(18, 84, 4, present ? C_OK : C_LINE);
    Serial.printf("[pir] %s\n", present ? "present" : "away");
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
      if (changed) drawClimate();
    } else {
      if (dhtFail < 255) dhtFail++;
      if (dhtFail >= 5 && dhtOk) {   // 连续失败 5 次才认定掉线
        dhtOk = false;
        drawClimate();
      }
    }
  }

  // 心跳
  if (now - lastBeat >= 5000) {
    lastBeat = now;
    Serial.printf("[beat] wifi=%d time=%d dht=%s T=%u H=%u pir=%d\n",
                  wifiOk, timeOk, dhtOk ? "ok" : "fail", gT, gH, digitalRead(PIN_PIR));
  }

  delay(10);
}
