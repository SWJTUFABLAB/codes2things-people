#include <Arduino.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <time.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "esp_wifi.h"

const char* ssid     = "Xiaomi 14 Pro";
const char* password = "11111111";

// 默认倒计时目标与标题（可通过网页/蓝牙修改并保存）
int TARGET_YEAR = 2027;
int TARGET_MON  = 1;
int TARGET_DAY  = 20;
String TARGET_TITLE = "期末倒计时";

String MAJOR = "集成电路科学与工程";
String NAME  = "代博鑫";
String SID   = "2026112802";

String CUSTOM_L1 = "欢迎使用";
String CUSTOM_L2 = "ESP32-C3";
String CUSTOM_L3 = "手机网页可改字";
String CUSTOM_L4 = "按BOOT切换模式";

String CITY_CODE = "101010100";
String CITY_NAME = "北京";

#define OLED_SDA 8
#define OLED_SCL 7
#define BTN_PIN  9

U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(
  U8G2_R0, /* clock=*/ OLED_SCL, /* data=*/ OLED_SDA, /* reset=*/ U8X8_PIN_NONE
);

WebServer server(80);
Preferences prefs;

#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

BLEServer* pServer = nullptr;
BLECharacteristic* pTxCharacteristic = nullptr;
bool bleConnected = false;

bool screenOn = true;
int mode = 0; // 0时钟桌宠 1骰子抽签 2胸牌 3番茄钟 4自定义 5IP 6天气 7倒计时
int mood = 0;
bool blink = false;
bool lastBtnState = HIGH;
unsigned long lastBlink = 0, lastMood = 0, lastBtn = 0;
int dice = 1, fortuneIdx = 0;
long pomoRemain = 25 * 60;
unsigned long lastPomoTick = 0;

unsigned long btnPressStart = 0;
bool btnLongTriggered = false;

String weatherCity = "北京";
String weatherType = "--";
String weatherTemp = "--";
String weatherHum  = "--";
bool weatherUpdated = false;
unsigned long lastWeatherTime = 0;

const char* weekCN[] = {"日","一","二","三","四","五","六"};
const char* fortunes[] = {
  "大吉 代码零报错",
  "中吉 实验一次过",
  "小吉 准点下课",
  "吉 信号满格",
  "平安 多喝热水"
};

void rollDice() {
  dice = random(1, 7);
  fortuneIdx = random(0, 5);
}

void enterMode(int m) {
  if (m == 1) rollDice();
  if (m == 3) { pomoRemain = 25 * 60; lastPomoTick = millis(); }
}

void setScreen(bool on) {
  screenOn = on;
  if (on) {
    u8g2.setPowerSave(0);
    setCpuFrequencyMhz(160);
    WiFi.setSleep(false);
  } else {
    u8g2.clearBuffer();
    u8g2.sendBuffer();
    u8g2.setPowerSave(1);
    setCpuFrequencyMhz(80);
    WiFi.setSleep(true);
  }
}

// 城市名映射（已删除内黄）
String cityNameToCode(String name) {
  name.trim();
  if (name == "北京") return "101010100";
  if (name == "上海") return "101020100";
  if (name == "成都") return "101270101";
  if (name == "广州") return "101280101";
  if (name == "深圳") return "101280601";
  if (name == "杭州") return "101210101";
  if (name == "武汉") return "101200101";
  if (name == "西安") return "101110101";
  if (name == "南京") return "101190101";
  if (name == "重庆") return "101040100";
  if (name == "天津") return "101030100";
  if (name == "苏州") return "101190401";
  if (name == "长沙") return "101250101";
  if (name == "郑州") return "101180101";
  if (name == "青岛") return "101120201";
  if (name == "贵阳") return "101260101";
  return "";
}

bool isAllDigits(String s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s[i])) return false;
  }
  return true;
}

void fetchWeather();

void setCityByInput(String input) {
  input.trim();
  if (input.length() == 0) return;

  if (isAllDigits(input)) {
    CITY_CODE = input;
    CITY_NAME = input;
  } else {
    String code = cityNameToCode(input);
    if (code.length() > 0) {
      CITY_CODE = code;
      CITY_NAME = input;
    } else {
      return;
    }
  }

  weatherCity = CITY_NAME;
  weatherUpdated = false;
  weatherType = "--";
  weatherTemp = "--";
  weatherHum = "--";

  prefs.putString("cityCode", CITY_CODE);
  prefs.putString("cityName", CITY_NAME);

  fetchWeather();
  mode = 6;
  setScreen(true);
}

void setTargetDate(String input) {
  input.trim();
  input.replace("/", "-");
  input.replace(".", "-");

  int p1 = input.indexOf('-');
  int p2 = (p1 > 0) ? input.indexOf('-', p1 + 1) : -1;
  if (p1 <= 0 || p2 <= 0) return;

  int y = input.substring(0, p1).toInt();
  int m = input.substring(p1 + 1, p2).toInt();
  int d = input.substring(p2 + 1).toInt();

  if (y < 2000 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return;

  TARGET_YEAR = y;
  TARGET_MON  = m;
  TARGET_DAY  = d;

  prefs.putInt("tYear", TARGET_YEAR);
  prefs.putInt("tMon", TARGET_MON);
  prefs.putInt("tDay", TARGET_DAY);

  mode = 7;
  setScreen(true);
}

void setTargetTitle(String input) {
  input.trim();
  if (input.length() == 0) return;
  TARGET_TITLE = input;
  prefs.putString("tTitle", TARGET_TITLE);
  mode = 7;
  setScreen(true);
}

void fetchWeather() {
  lastWeatherTime = millis();
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClient client;
  HTTPClient http;
  http.setTimeout(3000);
  String url = String("http://t.weather.itboy.net/api/weather/city/") + CITY_CODE;

  if (http.begin(client, url)) {
    int code = http.GET();
    if (code == HTTP_CODE_OK) {
      String payload = http.getString();
      int i;
      i = payload.indexOf("\"city\":\""); if (i >= 0) { int e = payload.indexOf("\"", i + 8); if (e > 0) weatherCity = payload.substring(i + 8, e); }
      i = payload.indexOf("\"wendu\":\""); if (i >= 0) { int e = payload.indexOf("\"", i + 9); if (e > 0) weatherTemp = payload.substring(i + 9, e); }
      i = payload.indexOf("\"shidu\":\""); if (i >= 0) { int e = payload.indexOf("\"", i + 9); if (e > 0) weatherHum = payload.substring(i + 9, e); }
      i = payload.indexOf("\"type\":\""); if (i >= 0) { int e = payload.indexOf("\"", i + 8); if (e > 0) weatherType = payload.substring(i + 8, e); }
      weatherUpdated = true;
    }
    http.end();
  }
}

long getCountdownDays() {
  struct tm t;
  if (!getLocalTime(&t)) return -9999;

  struct tm target = {0};
  target.tm_year = TARGET_YEAR - 1900;
  target.tm_mon  = TARGET_MON - 1;
  target.tm_mday = TARGET_DAY;
  target.tm_hour = 0; target.tm_min = 0; target.tm_sec = 0;
  target.tm_isdst = 0;

  return (mktime(&target) - mktime(&t)) / 86400;
}

void applyPreset(int p) {
  if (p == 1) { CUSTOM_L1="正在上课"; CUSTOM_L2="请保持安静"; CUSTOM_L3="ESP32-C3"; CUSTOM_L4="期中项目演示"; }
  else if (p == 2) { CUSTOM_L1="请勿打扰"; CUSTOM_L2="专注中..."; CUSTOM_L3="番茄钟模式"; CUSTOM_L4="稍后回复"; }
  else if (p == 3) { CUSTOM_L1="Hello World!"; CUSTOM_L2="ESP32-C3"; CUSTOM_L3="Web & BLE"; CUSTOM_L4="Connected"; }
  else if (p == 4) { CUSTOM_L1="课程结束"; CUSTOM_L2="下节课见"; CUSTOM_L3="休息一下"; CUSTOM_L4="Bye~"; }
  mode = 4;
  setScreen(true);
}

void handleBLECommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd.startsWith("M")) {
    int m = cmd.substring(1).toInt();
    if (m >= 0 && m <= 7) { mode = m; enterMode(mode); setScreen(true); }
  } else if (cmd == "OFF") {
    setScreen(false);
  } else if (cmd == "ON") {
    setScreen(true);
  } else if (cmd == "R") {
    rollDice(); mode = 1; setScreen(true);
  } else if (cmd == "W") {
    fetchWeather(); mode = 6; setScreen(true);
  } else if (cmd.startsWith("CITY:")) {
    setCityByInput(cmd.substring(5));
  } else if (cmd.startsWith("DATE:")) {
    setTargetDate(cmd.substring(5));
  } else if (cmd.startsWith("TITLE:")) {
    setTargetTitle(cmd.substring(6));
  } else if (cmd.startsWith("P")) {
    applyPreset(cmd.substring(1).toInt());
  } else if (cmd.startsWith("T")) {
    String body = cmd.substring(1);
    int i1 = body.indexOf(';');
    int i2 = (i1 > 0) ? body.indexOf(';', i1 + 1) : -1;
    int i3 = (i2 > 0) ? body.indexOf(';', i2 + 1) : -1;
    if (i1 > 0) CUSTOM_L1 = body.substring(0, i1); else CUSTOM_L1 = body;
    if (i2 > 0) CUSTOM_L2 = body.substring(i1 + 1, i2);
    if (i3 > 0) { CUSTOM_L3 = body.substring(i2 + 1, i3); CUSTOM_L4 = body.substring(i3 + 1); }
    else if (i2 > 0) { CUSTOM_L3 = body.substring(i2 + 1); CUSTOM_L4 = ""; }
    else { CUSTOM_L2=""; CUSTOM_L3=""; CUSTOM_L4=""; }
    mode = 4; setScreen(true);
  } else if (cmd.startsWith("N")) {
    NAME = cmd.substring(1); mode = 2; setScreen(true);
  } else if (cmd.startsWith("S")) {
    SID = cmd.substring(1); mode = 2; setScreen(true);
  } else if (cmd.startsWith("MAJOR:")) {
    MAJOR = cmd.substring(6); mode = 2; setScreen(true);
  }

  if (bleConnected && pTxCharacteristic) {
    pTxCharacteristic->setValue("OK");
    pTxCharacteristic->notify();
  }
}

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer*) { bleConnected = true; }
  void onDisconnect(BLEServer* s) { bleConnected = false; s->getAdvertising()->start(); }
};

class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) { handleBLECommand(String(c->getValue().c_str())); }
};

void setupBLE() {
  BLEDevice::init("ESP32-DeskPet");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService* pService = pServer->createService(SERVICE_UUID);

  pTxCharacteristic = pService->createCharacteristic(CHARACTERISTIC_UUID_TX, BLECharacteristic::PROPERTY_NOTIFY);
  pTxCharacteristic->addDescriptor(new BLE2902());

  BLECharacteristic* pRx = pService->createCharacteristic(CHARACTERISTIC_UUID_RX, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  pRx->setCallbacks(new MyCallbacks());

  pService->start();
  BLEAdvertising* pAdv = BLEDevice::getAdvertising();
  pAdv->addServiceUUID(SERVICE_UUID);
  pAdv->setScanResponse(true);
  pAdv->setMinPreferred(0x06);
  pAdv->setMinPreferred(0x12);
  BLEDevice::startAdvertising();
}

void handleRoot() {
  String html = F("<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
                  "<title>ESP32桌面助手</title><style>"
                  "body{font-family:sans-serif;background:#121826;color:#eee;margin:0;padding:16px}"
                  "h2{text-align:center;font-size:20px}.card{background:#1f2937;border-radius:12px;padding:14px;margin-bottom:14px}"
                  ".grid{display:grid;grid-template-columns:1fr 1fr;gap:10px}"
                  ".btn{display:block;text-align:center;padding:11px;border-radius:8px;background:#2563eb;color:#fff;text-decoration:none;font-size:15px}"
                  ".red{background:#dc2626}.green{background:#16a34a}.gray{background:#4b5563}"
                  "input{width:100%;padding:9px;margin:5px 0;border-radius:6px;border:1px solid #374151;background:#111827;color:#fff;box-sizing:border-box;font-size:15px}"
                  "button{width:100%;padding:11px;border-radius:8px;background:#16a34a;color:#fff;border:none;font-size:16px;margin-top:6px}"
                  "</style></head><body><h2>ESP32-C3 多功能桌面</h2>");

  html += "<div class='card'><b>电源/屏幕（当前: ";
  html += screenOn ? "亮屏" : "已关屏";
  html += "）</b><div class='grid' style='margin-top:10px'>"
          "<a class='btn red' href='/power?state=0'>关屏待机</a>"
          "<a class='btn green' href='/power?state=1'>开启屏幕</a>"
          "</div></div>";

  html += "<div class='card'><b>模式切换（当前: ";
  html += String(mode);
  html += "）</b><div class='grid' style='margin-top:10px'>"
          "<a class='btn' href='/set?mode=0'>时钟桌宠</a>"
          "<a class='btn' href='/set?mode=1'>骰子抽签</a>"
          "<a class='btn' href='/set?mode=2'>电子胸牌</a>"
          "<a class='btn' href='/set?mode=3'>番茄钟</a>"
          "<a class='btn gray' href='/set?mode=4'>自定义文字</a>"
          "<a class='btn gray' href='/set?mode=5'>IP信息</a>"
          "<a class='btn gray' href='/set?mode=6'>天气</a>"
          "<a class='btn gray' href='/set?mode=7'>倒计时</a>"
          "</div></div>";

  html += "<div class='card'><b>天气城市设置（当前: ";
  html += CITY_NAME;
  html += " / ";
  html += CITY_CODE;
  html += "）</b>"
          "<form action='/city' method='GET'>"
          "<input name='city' maxlength='20' placeholder='输入城市名如 贵阳/成都 或城市代码' value='" + CITY_NAME + "'>"
          "<button type='submit'>切换城市</button></form>"
          "<div class='grid' style='margin-top:10px'>"
          "<a class='btn gray' href='/city?city=北京'>北京</a>"
          "<a class='btn gray' href='/city?city=上海'>上海</a>"
          "<a class='btn gray' href='/city?city=成都'>成都</a>"
          "<a class='btn gray' href='/city?city=贵阳'>贵阳</a>"
          "<a class='btn gray' href='/city?city=广州'>广州</a>"
          "<a class='btn gray' href='/city?city=深圳'>深圳</a>"
          "<a class='btn gray' href='/city?city=杭州'>杭州</a>"
          "<a class='btn gray' href='/city?city=武汉'>武汉</a>"
          "</div></div>";

  char dateBuf[16];
  snprintf(dateBuf, sizeof(dateBuf), "%04d-%02d-%02d", TARGET_YEAR, TARGET_MON, TARGET_DAY);
  html += "<div class='card'><b>倒计时设置（当前: ";
  html += TARGET_TITLE;
  html += " / ";
  html += dateBuf;
  html += "）</b>"
          "<form action='/countdown' method='GET'>"
          "<input name='title' maxlength='10' placeholder='倒计时标题，如 期末倒计时' value='" + TARGET_TITLE + "'>"
          "<input name='date' maxlength='12' placeholder='输入 YYYY-MM-DD 如 2027-01-20' value='" + String(dateBuf) + "'>"
          "<button type='submit'>设置标题与日期</button></form></div>";

  html += "<div class='card'><b>骰子 / 幸运签</b>"
          "<a class='btn green' href='/roll'>随机抽一次</a></div>";

  html += "<div class='card'><b>自定义屏幕内容（模式4）</b>"
          "<form action='/custom' method='GET'>"
          "<input name='l1' maxlength='30' placeholder='第1行' value='" + CUSTOM_L1 + "'>"
          "<input name='l2' maxlength='30' placeholder='第2行' value='" + CUSTOM_L2 + "'>"
          "<input name='l3' maxlength='30' placeholder='第3行' value='" + CUSTOM_L3 + "'>"
          "<input name='l4' maxlength='30' placeholder='第4行' value='" + CUSTOM_L4 + "'>"
          "<button type='submit'>发送到屏幕</button></form>"
          "<div class='grid' style='margin-top:10px'>"
          "<a class='btn gray' href='/preset?p=1'>正在上课</a>"
          "<a class='btn gray' href='/preset?p=2'>请勿打扰</a>"
          "<a class='btn gray' href='/preset?p=3'>Hello</a>"
          "<a class='btn gray' href='/preset?p=4'>已下课</a>"
          "</div></div>";

  html += "<div class='card'><b>桌宠状态</b><div class='grid'>"
          "<a class='btn' href='/mood?val=0'>正常</a>"
          "<a class='btn' href='/mood?val=1'>开心</a>"
          "<a class='btn gray' style='grid-column:1/3' href='/mood?val=2'>睡觉</a></div></div>";

  html += "<div class='card'><b>番茄钟控制</b><div class='grid'>"
          "<a class='btn' href='/pomo?act=minus'>-5分钟</a>"
          "<a class='btn' href='/pomo?act=plus'>+5分钟</a>"
          "<a class='btn red' href='/pomo?act=reset'>重置25分</a>"
          "<a class='btn green' href='/pomo?act=pause'>暂停/继续</a></div></div>";

  html += "<div class='card'><b>修改胸牌信息（模式2）</b><form action='/info' method='GET'>"
          "<input name='major' placeholder='专业' value='" + MAJOR + "'>"
          "<input name='name' placeholder='姓名' value='" + NAME + "'>"
          "<input name='sid' placeholder='学号' value='" + SID + "'>"
          "<button type='submit'>保存胸牌</button></form></div>";
  html += "</body></html>";

  server.send(200, "text/html; charset=utf-8", html);
}

void setupWebServer() {
  server.on("/", handleRoot);

  server.on("/power", []() {
    setScreen(server.arg("state").toInt() != 0);
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.on("/roll", []() {
    rollDice(); mode = 1; setScreen(true);
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.on("/weather", []() {
    fetchWeather(); mode = 6; setScreen(true);
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.on("/city", []() {
    if (server.hasArg("city")) setCityByInput(server.arg("city"));
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.on("/countdown", []() {
    if (server.hasArg("date")) setTargetDate(server.arg("date"));
    if (server.hasArg("title")) setTargetTitle(server.arg("title"));
    mode = 7; setScreen(true);
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.on("/set", []() {
    int m = server.arg("mode").toInt();
    if (m >= 0 && m <= 7) { mode = m; enterMode(mode); setScreen(true); }
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.on("/mood", []() {
    int v = server.arg("val").toInt();
    if (v >= 0 && v <= 2) { mood = v; lastMood = millis(); }
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.on("/pomo", []() {
    String act = server.arg("act");
    if (act == "plus") pomoRemain = min(90L * 60, pomoRemain + 300);
    else if (act == "minus") pomoRemain = max(0L, pomoRemain - 300);
    else if (act == "reset") { pomoRemain = 25 * 60; lastPomoTick = millis(); }
    else if (act == "pause") lastPomoTick = millis();
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.on("/custom", []() {
    if (server.hasArg("l1")) CUSTOM_L1 = server.arg("l1");
    if (server.hasArg("l2")) CUSTOM_L2 = server.arg("l2");
    if (server.hasArg("l3")) CUSTOM_L3 = server.arg("l3");
    if (server.hasArg("l4")) CUSTOM_L4 = server.arg("l4");
    mode = 4; setScreen(true);
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.on("/preset", []() {
    applyPreset(server.arg("p").toInt());
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.on("/info", []() {
    if (server.hasArg("major")) MAJOR = server.arg("major");
    if (server.hasArg("name"))  NAME  = server.arg("name");
    if (server.hasArg("sid"))   SID   = server.arg("sid");
    mode = 2; setScreen(true);
    server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
  });

  server.begin();
}

void showBootIP() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_wqy12_t_gb2312);
  u8g2.setCursor(0, 14); u8g2.print("WiFi已连接");
  u8g2.setCursor(0, 34); u8g2.print("IP:"); u8g2.print(WiFi.localIP());
  u8g2.setCursor(0, 54); u8g2.print("15秒 / 按BOOT跳过");
  u8g2.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  randomSeed(millis());
  pinMode(BTN_PIN, INPUT_PULLUP);

  prefs.begin("desk", false);
  CITY_CODE = prefs.getString("cityCode", "101010100");
  CITY_NAME = prefs.getString("cityName", "北京");
  TARGET_YEAR = prefs.getInt("tYear", 2027);
  TARGET_MON  = prefs.getInt("tMon", 1);
  TARGET_DAY  = prefs.getInt("tDay", 20);
  TARGET_TITLE = prefs.getString("tTitle", "期末倒计时");

  u8g2.begin();
  u8g2.enableUTF8Print();

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_wqy12_t_gb2312);
  u8g2.setCursor(12, 34);
  u8g2.print("正在连接WiFi...");
  u8g2.sendBuffer();

  setupBLE();

  WiFi.mode(WIFI_STA);
  esp_wifi_set_max_tx_power(WIFI_POWER_8_5dBm);
  WiFi.begin(ssid, password);

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 20) { delay(500); retry++; }

  if (WiFi.status() == WL_CONNECTED) {
    configTime(8 * 3600, 0, "ntp.aliyun.com", "ntp.tencent.com");
    delay(1000);
    fetchWeather();
    Serial.print("Web IP: "); Serial.println(WiFi.localIP());

    unsigned long start = millis();
    showBootIP();
    while (millis() - start < 15000) {
      if (digitalRead(BTN_PIN) == LOW) { delay(300); break; }
      delay(100);
    }
  }

  setupWebServer();
}

void loop() {
  server.handleClient();

  bool curState = digitalRead(BTN_PIN);

  if (!screenOn) {
    if (lastBtnState == HIGH && curState == LOW && millis() - lastBtn > 250) {
      lastBtn = millis();
      setScreen(true);
    }
    lastBtnState = curState;
    delay(50);
    return;
  }

  if (curState == LOW && lastBtnState == HIGH) {
    btnPressStart = millis();
    btnLongTriggered = false;
  }

  if (curState == LOW && !btnLongTriggered && millis() - btnPressStart > 1200) {
    btnLongTriggered = true;
    lastBtn = millis();
    mode = (mode + 1) % 8;
    enterMode(mode);
  }

  if (curState == HIGH && lastBtnState == LOW) {
    if (!btnLongTriggered && millis() - btnPressStart > 50 && millis() - lastBtn > 250) {
      lastBtn = millis();
      if (mode == 1) {
        rollDice();
      } else {
        mode = (mode + 1) % 8;
        enterMode(mode);
      }
    }
  }
  lastBtnState = curState;

  struct tm t;
  bool hasTime = getLocalTime(&t);

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_wqy12_t_gb2312);

  if (mode == 0) {
    if (millis() - lastBlink > 3000) { lastBlink = millis(); blink = true; delay(160); blink = false; }
    if (millis() - lastMood > 12000) { lastMood = millis(); mood = random(0, 3); }

    u8g2.setCursor(0, 11);
    if (hasTime) u8g2.printf("%d月%d日 周%s", t.tm_mon + 1, t.tm_mday, weekCN[t.tm_wday]);
    else u8g2.print("时间同步中...");

    u8g2.drawCircle(22, 33, 13, U8G2_DRAW_ALL);
    u8g2.drawTriangle(12, 23, 16, 14, 20, 23);
    u8g2.drawTriangle(32, 23, 28, 14, 24, 23);
    if (blink || mood == 2) {
      u8g2.drawLine(15, 30, 19, 32); u8g2.drawLine(19, 30, 15, 32);
      u8g2.drawLine(25, 30, 29, 32); u8g2.drawLine(29, 30, 25, 32);
    } else {
      u8g2.drawDisc(17, 31, 2, U8G2_DRAW_ALL);
      u8g2.drawDisc(27, 31, 2, U8G2_DRAW_ALL);
    }
    if (mood == 1) u8g2.drawLine(16, 39, 28, 39);
    else u8g2.drawLine(17, 40, 27, 40);

    u8g2.setFont(u8g2_font_logisoso18_tn);
    u8g2.setCursor(46, 38);
    if (hasTime) u8g2.printf("%02d:%02d", t.tm_hour, t.tm_min);
    else u8g2.print("--:--");

    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(34, 62);
    if (mood == 0) u8g2.print("状态: 正常");
    else if (mood == 1) u8g2.print("状态: 开心");
    else u8g2.print("状态: 睡觉");

  } else if (mode == 1) {
    u8g2.setCursor(0, 11); u8g2.print("骰子 / 幸运签");
    u8g2.setFont(u8g2_font_logisoso24_tn);
    u8g2.setCursor(6, 42); u8g2.printf("D:%d", dice);
    u8g2.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2.setCursor(58, 30); u8g2.print(fortunes[fortuneIdx]);
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(0, 61); u8g2.print("短按BOOT抽签/长按切页");

  } else if (mode == 2) {
    u8g2.setCursor(0, 12); u8g2.print(MAJOR.c_str());
    u8g2.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2.setCursor(10, 36); u8g2.print(NAME.c_str());
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(0, 52); u8g2.printf("学号:%s", SID.c_str());

  } else if (mode == 3) {
    if (millis() - lastPomoTick >= 1000) { lastPomoTick = millis(); if (pomoRemain > 0) pomoRemain--; }
    u8g2.setCursor(28, 12); u8g2.print("番茄钟 专注");
    u8g2.setFont(u8g2_font_logisoso24_tn);
    u8g2.setCursor(14, 42);
    u8g2.printf("%02d:%02d", (int)(pomoRemain / 60), (int)(pomoRemain % 60));

  } else if (mode == 4) {
    u8g2.setCursor(0, 13); u8g2.print(CUSTOM_L1.c_str());
    u8g2.setCursor(0, 28); u8g2.print(CUSTOM_L2.c_str());
    u8g2.setCursor(0, 43); u8g2.print(CUSTOM_L3.c_str());
    u8g2.setCursor(0, 58); u8g2.print(CUSTOM_L4.c_str());

  } else if (mode == 5) {
    u8g2.setCursor(0, 12); u8g2.print("BLE: "); u8g2.print(bleConnected ? "已连接" : "待连接");
    u8g2.setCursor(0, 30); u8g2.print("WiFi:"); u8g2.print(WiFi.status() == WL_CONNECTED ? "已连" : "离线");
    u8g2.setCursor(0, 48); u8g2.print("蓝牙:ESP32-DeskPet");

  } else if (mode == 6) {
    if (WiFi.status() == WL_CONNECTED && millis() - lastWeatherTime > 900000UL) fetchWeather();

    float tChip = temperatureRead();
    char chipBuf[16];
    if (isnan(tChip) || tChip < -40 || tChip > 125) snprintf(chipBuf, sizeof(chipBuf), "--");
    else snprintf(chipBuf, sizeof(chipBuf), "%.1f度", tChip);

    u8g2.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2.setCursor(0, 16);
    u8g2.printf("%s %s", weatherCity.c_str(), weatherType.c_str());

    u8g2.setFont(u8g2_font_logisoso24_tn);
    u8g2.setCursor(8, 44);
    if (weatherUpdated) u8g2.printf("%s", weatherTemp.c_str());
    else u8g2.print("--");

    u8g2.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2.setCursor(56, 44);
    u8g2.print("度");

    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    u8g2.setCursor(0, 60);
    if (weatherUpdated) {
      u8g2.printf("湿:%s 芯片:%s", weatherHum.c_str(), chipBuf);
    } else {
      u8g2.print("网页/蓝牙切城市并刷新");
    }

  } else if (mode == 7) {
    // ===== 倒计时独立页：自定义标题 + 大号天数 =====
    long days = getCountdownDays();

    // 顶部：自定义标题居中
    u8g2.setFont(u8g2_font_wqy16_t_gb2312);
    int tw = u8g2.getUTF8Width(TARGET_TITLE.c_str());
    int tx = (128 - tw) / 2;
    if (tx < 0) tx = 0;
    u8g2.setCursor(tx, 16);
    u8g2.print(TARGET_TITLE.c_str());

    if (days == -9999) {
      u8g2.setFont(u8g2_font_wqy16_t_gb2312);
      u8g2.setCursor(10, 42);
      u8g2.print("等待WiFi对时");
    } else if (days > 0) {
      char numBuf[16];
      snprintf(numBuf, sizeof(numBuf), "%ld", days);
      u8g2.setFont(u8g2_font_logisoso24_tn);
      int w = u8g2.getUTF8Width(numBuf);
      int x = (128 - (w + 20)) / 2;
      u8g2.setCursor(x, 46);
      u8g2.print(numBuf);

      u8g2.setFont(u8g2_font_wqy16_t_gb2312);
      u8g2.setCursor(x + w + 4, 46);
      u8g2.print("天");
    } else if (days == 0) {
      u8g2.setFont(u8g2_font_wqy16_t_gb2312);
      u8g2.setCursor(28, 42);
      u8g2.print("就是今天!");
    } else {
      u8g2.setFont(u8g2_font_wqy16_t_gb2312);
      u8g2.setCursor(20, 42);
      u8g2.printf("已过%ld天", -days);
    }

    // 底部：目标日期
    u8g2.setFont(u8g2_font_wqy12_t_gb2312);
    char dateLine[32];
    snprintf(dateLine, sizeof(dateLine), "目标:%04d-%02d-%02d", TARGET_YEAR, TARGET_MON, TARGET_DAY);
    u8g2.setCursor(0, 61);
    u8g2.print(dateLine);
  }

  u8g2.sendBuffer();
  delay(50);
}
