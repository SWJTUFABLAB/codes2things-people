// ============================================================
//  SPIN-01 多模式旋转玩物  —— 主程序
//  ------------------------------------------------------------
//  硬件: ESP32-S2 Mini + DRV8825 + NEMA17(42) + 12V/2.5A
//  外设: 仅一块驱动板。无屏幕、无传感器、无编码器。
//  交互: 板载 BOOT 键 / 手机浏览器 / USB 串口
//
//  接线(ESP32-S2 Mini -> DRV8825):
//    GPIO3  -> STEP      GPIO6  -> M0 (H)
//    GPIO2  -> DIR       GPIO7  -> M1 (H)
//    GPIO9  -> EN        GPIO8  -> M2 (H)
//    GPIO4  -> SLP (H)   3V3    -> SLP/RST/M0/M1/M2
//    GPIO5  -> RST (H)   GND    -> GND
//  12V 只进 VMOT，S2 由 USB 供电；两组电源必须共地。
//  Vref 调到 0.50V ≈ 1.0A（Vref = I / (5 x 0.1)）。
//
//  串口命令(115200):
//    mode 0..5 | mode roulette | go | stop | estop | zero
//    bpm 90 | amp 30 | per 10 | spd 9000 | angle 180 | status
// ============================================================
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>

#include "config.h"
#include "motion.h"
#include "patterns.h"
#include "webui.h"

WebServer server(80);

// ---------------- 状态 JSON ----------------
String stateJson() {
  char buf[260];
  snprintf(buf, sizeof(buf),
           "{\"m\":%u,\"a\":%.1f,\"v\":%.0f,\"p\":%ld,\"busy\":%d,\"en\":%d,"
           "\"landed\":%d,\"bpm\":%.0f,\"amp\":%.0f,\"per\":%.0f,\"spd\":%.0f,"
           "\"up\":%lu}",
           (unsigned)patterns::current(),
           motion::angleDeg(),
           motion::velocity(),
           (long)motion::position(),
           motion::busy() ? 1 : 0,
           motion::enabled() ? 1 : 0,
           (int)patterns::landed(),
           patterns::getParam("bpm"),
           patterns::getParam("amp"),
           patterns::getParam("per"),
           patterns::getParam("spd"),
           (unsigned long)(millis() / 1000UL));
  return String(buf);
}

// ---------------- 统一命令入口（网页/串口共用） ----------------
String applyCmd(const String& k0, String v) {
  String k = k0;
  k.trim(); k.toLowerCase();
  v.trim();

  if (k == "mode") {
    int8_t m = -1;
    if (v.length() && isDigit(v[0])) {
      m = (int8_t)v.toInt();
    } else {
      for (uint8_t i = 0; i < MODE_COUNT; i++)
        if (v.equals(patterns::name(i))) m = i;
    }
    if (m < 0 || m >= MODE_COUNT) return "{\"ok\":0,\"e\":\"mode\"}";
    patterns::select(m);
    return "{\"ok\":1}";
  }

  if (k == "go")    { patterns::trigger();   return "{\"ok\":1}"; }
  if (k == "stop")  { patterns::stopAll();   return "{\"ok\":1}"; }
  if (k == "estop") { patterns::stopAll(); motion::hardStop(); return "{\"ok\":1}"; }
  if (k == "zero")  { motion::zero();        return "{\"ok\":1}"; }
  if (k == "en")    { motion::enable(v.toInt() != 0); return "{\"ok\":1}"; }
  if (k == "status") return stateJson();

  if (k == "bpm" || k == "amp" || k == "per" || k == "spd" || k == "angle") {
    patterns::setParam(k.c_str(), v.toFloat());
    return "{\"ok\":1}";
  }
  return "{\"ok\":0,\"e\":\"cmd\"}";
}

String applyLine(String line) {
  line.trim();
  if (!line.length()) return "";
  int sp = line.indexOf(' ');
  String k = (sp < 0) ? line : line.substring(0, sp);
  String v = (sp < 0) ? String("") : line.substring(sp + 1);
  k.toLowerCase();
  return applyCmd(k, v);
}

// ---------------- 串口 ----------------
void pollSerial() {
  static char buf[96];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      buf[n] = 0;
      String r = applyLine(String(buf));
      if (r.length()) Serial.println(r);
      n = 0;
    } else if (n < sizeof(buf) - 1) {
      buf[n++] = c;
    }
  }
}

// ---------------- BOOT 键 ----------------
void handleButton() {
  static bool down = false;
  static uint32_t tDown = 0;
  bool now = (digitalRead(PIN_BTN) == LOW);

  if (now && !down) {
    down = true;
    tDown = millis();
  } else if (!now && down) {
    down = false;
    uint32_t held = millis() - tDown;
    if (held > 1200) {
      patterns::stopAll();
      motion::hardStop();
      Serial.println("ESTOP");
    } else if (held > 40) {
      patterns::next();
      Serial.print("MODE ");
      Serial.println(patterns::name(patterns::current()));
    }
  }
}

// ---------------- 节拍提示（可选 LED） ----------------
void handleBeat() {
#if defined(PIN_LED) && (PIN_LED >= 0)
  static uint32_t offAt = 0;
  if (patterns::takeBeat()) {
    digitalWrite(PIN_LED, HIGH);
    offAt = millis() + 45;
  }
  if (offAt && millis() > offAt) {
    digitalWrite(PIN_LED, LOW);
    offAt = 0;
  }
#else
  patterns::takeBeat();          // 未接灯也要清掉事件
#endif
}

// ---------------- 网页 ----------------
void setupWeb() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  server.on("/api/state", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", stateJson());
  });

  server.on("/api/set", HTTP_GET, []() {
    applyCmd(server.arg("k"), server.arg("v"));
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", "{\"ok\":1}");
  });

  server.onNotFound([]() {
    server.send(404, "text/plain", "not found");
  });

  server.begin();
}

void setup() {
  Serial.begin(115200);
  delay(120);

  pinMode(PIN_BTN, INPUT_PULLUP);

  motion::begin();
  patterns::begin();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  MDNS.begin(MDNS_NAME);

  setupWeb();

  Serial.println();
  Serial.printf("%s %s\n", FW_NAME, FW_VERSION);
  Serial.printf("AP  %s / %s\n", AP_SSID, AP_PASS);
  Serial.printf("URL http://%s  (http://%s.local)\n",
                WiFi.softAPIP().toString().c_str(), MDNS_NAME);
  Serial.println("cmd: mode go stop estop zero bpm amp per spd angle status");
}

void loop() {
  server.handleClient();
  pollSerial();
  handleButton();
  handleBeat();

  static uint32_t last = 0;
  uint32_t now = millis();
  if (now - last >= 10) {
    last = now;
    patterns::update();
  }

  // 静止一段时间后自动断使能：保持电流是 DRV8825 过热和耗电的主因。
  // 下一次运动会在 moveTo/setVelocity 里自动重新使能。
  static uint32_t idleSince = 0;
  if (motion::busy() || !motion::enabled()) {
    idleSince = now;
  } else if (now - idleSince > IDLE_OFF_MS) {
    motion::enable(false);
    idleSince = now;
  }
}
