#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <RTClib.h>
#include <DHT.h>
#include <time.h>

// ====== 请填写自己的 Wi-Fi（不要提交到 git）======
const char* WIFI_SSID = "你的WiFi名";
const char* WIFI_PASS = "你的密码";
// ================================================

const char* CITY = "成都";

// 成都经纬度；timezone=Asia/Shanghai
const char* API_URL =
  "https://api.open-meteo.com/v1/forecast?latitude=30.5728&longitude=104.0668"
  "&current=temperature_2m,relative_humidity_2m,weather_code&timezone=Asia%2FShanghai";

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
RTC_DS3231 rtc;
DHT dhtIn(4, DHT11);

float inT = NAN, inH = NAN;      // 室内（DHT11）
float outT = NAN, outH = NAN;    // 室外（网络）
int   outCode = -1;              // 天气现象代码
unsigned long lastDHT = 0, lastWeather = 0;

// WMO 天气代码 -> 中文
const char* wmoText(int c) {
  if (c < 0)                return "--";
  if (c == 0)               return "晴";
  if (c == 1)               return "少云";
  if (c == 2)               return "多云";
  if (c == 3)               return "阴";
  if (c == 45 || c == 48)   return "雾";
  if (c >= 51 && c <= 57)   return "毛毛雨";
  if (c >= 61 && c <= 65)   return "雨";
  if (c == 66 || c == 67)   return "冻雨";
  if (c >= 71 && c <= 77)   return "雪";
  if (c >= 80 && c <= 82)   return "阵雨";
  if (c == 85 || c == 86)   return "阵雪";
  if (c >= 95)              return "雷雨";
  return "未知";
}

// 联网后用 NTP 校准 DS3231
void syncTime() {
  configTime(8 * 3600, 0, "ntp.aliyun.com", "cn.pool.ntp.org");
  struct tm t;
  if (getLocalTime(&t, 8000)) {
    rtc.adjust(DateTime(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                        t.tm_hour, t.tm_min, t.tm_sec));
    Serial.println("NTP ok");
  }
}

// 请求 open-meteo 天气
void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();               // 跳过证书校验，简化课设实现
  HTTPClient http;
  if (!http.begin(client, API_URL)) return;
  http.setTimeout(8000);

  int code = http.GET();
  if (code != 200) {
    Serial.printf("http %d\n", code);
    http.end();
    return;
  }
  String payload = http.getString();
  http.end();

  JsonDocument doc;
  if (deserializeJson(doc, payload)) {
    Serial.println("json fail");
    return;
  }
  JsonObject cur = doc["current"];
  outT    = cur["temperature_2m"]       | NAN;
  outH    = cur["relative_humidity_2m"] | NAN;
  outCode = cur["weather_code"]         | -1;
  Serial.printf("成都 %.1fC %.0f%% %s\n", outT, outH, wmoText(outCode));
}

// 刷新屏幕
void draw() {
  DateTime now = rtc.now();
  char buf[48];
  u8g2.clearBuffer();

  // ---------- 黄区 0-15：城市 + 天气 + 日期 ----------
  u8g2.setFont(u8g2_font_wqy12_t_gb2312);
  snprintf(buf, sizeof(buf), "%s %s", CITY, wmoText(outCode));
  u8g2.drawUTF8(0, 12, buf);

  snprintf(buf, sizeof(buf), "%d-%02d", now.month(), now.day());
  u8g2.drawUTF8(128 - u8g2.getUTF8Width(buf), 12, buf);

  u8g2.drawHLine(0, 16, 128);

  // ---------- 蓝区 16-63：时间 + 室内外温湿度 ----------
  u8g2.setFont(u8g2_font_logisoso20_tn);
  snprintf(buf, sizeof(buf), "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
  u8g2.drawStr((128 - u8g2.getStrWidth(buf)) / 2, 36, buf);

  u8g2.setFont(u8g2_font_wqy12_t_gb2312);
  if (isnan(inT)) snprintf(buf, sizeof(buf), "室内 --");
  else            snprintf(buf, sizeof(buf), "室内 %.0f℃ %.0f%%", inT, inH);
  u8g2.drawUTF8(0, 48, buf);

  if (isnan(outT)) snprintf(buf, sizeof(buf), "室外 --");
  else             snprintf(buf, sizeof(buf), "室外 %.0f℃ %.0f%%", outT, outH);
  u8g2.drawUTF8(0, 60, buf);

  u8g2.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  delay(800);

  Wire.begin(21, 22);
  u8g2.begin();
  dhtIn.begin();

  if (!rtc.begin()) Serial.println("RTC fail");
  else if (rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    Serial.println("rtc init");
  }

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) delay(500);

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("ip "); Serial.println(WiFi.localIP());
    syncTime();
    fetchWeather();
    lastWeather = millis();
  }
}

void loop() {
  if (millis() - lastDHT > 2000) {       // DHT11 至少 1s 间隔，取 2s
    lastDHT = millis();
    float t = dhtIn.readTemperature();
    float h = dhtIn.readHumidity();
    if (!isnan(t)) { inT = t; inH = h; }
  }

  if (millis() - lastWeather > 600000UL) {  // 10 分钟更新一次天气
    lastWeather = millis();
    fetchWeather();
  }

  draw();
  delay(500);
}
