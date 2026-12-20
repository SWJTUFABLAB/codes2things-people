/*
  S2 Mini · WiFi 控制 SG90 舵机

  接线（重要）：
    SG90 棕/黑线  ->  板子 GND
    SG90 红线     ->  5V（板子的 VBUS/5V 脚，或外部 5V；千万别接 3V3）
    SG90 橙/黄线  ->  GPIO5（信号）
    外部供电时，外部 5V 的 GND 必须和板子 GND 连在一起

  用法：
    默认开热点 S2Mini-Servo / 12345678  ->  http://192.168.4.1
    想接入路由器：填下面 STA_SSID / STA_PASS 再烧录

  控制：角度滑块 0~180°、预设角度、自动扫动
*/

#include <WiFi.h>
#include <WebServer.h>

#define SERVO_PIN   5
#define SERVO_MIN   500     // 0°   对应的脉宽 us
#define SERVO_MAX   2500    // 180° 对应的脉宽 us

#define AP_SSID   "S2Mini-Servo"
#define AP_PASS   "12345678"

// 想连路由器就填这两行；留空则只用热点模式
#define STA_SSID  ""
#define STA_PASS  ""

WebServer server(80);
int  angle = 90;
bool sweeping = false;
uint32_t lastSweep = 0;
int sweepDir = 1;

void writeAngle(int deg) {
  deg = constrain(deg, 0, 180);
  uint32_t us = SERVO_MIN + (uint32_t)(SERVO_MAX - SERVO_MIN) * deg / 180;
  uint32_t duty = (uint32_t)((uint64_t)us * 65536ULL / 20000ULL);   // 50Hz, 16bit
  ledcWrite(SERVO_PIN, duty);
  angle = deg;
}

const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>S2 Mini Servo</title>
<style>
body{font-family:system-ui,-apple-system,"Microsoft YaHei";background:#111;color:#eee;text-align:center;margin:0;padding:24px}
h1{font-size:20px;font-weight:600;margin-bottom:2px}
.card{background:#1c1c1e;border-radius:16px;padding:22px;max-width:440px;margin:18px auto}
button{font-size:16px;padding:12px 16px;margin:5px;border:0;border-radius:12px;background:#2c2c2e;color:#fff;cursor:pointer}
button.on{background:#0a84ff}
button.warn{background:#ff9f0a}
input[type=range]{width:100%;height:36px;accent-color:#0a84ff}
#v{font-size:44px;font-weight:700;color:#0a84ff}
small{color:#8e8e93}
</style></head><body>
<h1>S2 Mini 舵机控制</h1>
<div class="card">
  <div><span id="v">90</span><span style="font-size:20px">°</span></div>
  <input id="s" type="range" min="0" max="180" value="90" oninput="setDeg(this.value)">
  <div>
    <button onclick="setDeg(0)">0°</button>
    <button onclick="setDeg(45)">45°</button>
    <button onclick="setDeg(90)">90°</button>
    <button onclick="setDeg(135)">135°</button>
    <button onclick="setDeg(180)">180°</button>
  </div>
  <div>
    <button class="warn" id="sw" onclick="toggleSweep()">自动扫动</button>
  </div>
  <p><small>滑块实时控制，松手即停；点"自动扫动"来回摆</small></p>
</div>
<script>
let sweeping=false;
function setDeg(d){
  d=Math.max(0,Math.min(180,Math.round(d)));
  document.getElementById('v').textContent=d;
  document.getElementById('s').value=d;
  fetch('/set?deg='+d);
  if(sweeping){sweeping=false;document.getElementById('sw').classList.remove('on');fetch('/sweep?on=0');}
}
function toggleSweep(){
  sweeping=!sweeping;
  document.getElementById('sw').classList.toggle('on',sweeping);
  fetch('/sweep?on='+(sweeping?1:0));
}
fetch('/status').then(r=>r.json()).then(j=>{
  document.getElementById('v').textContent=j.deg;
  document.getElementById('s').value=j.deg;
});
setInterval(()=>{
  if(!sweeping)return;
  fetch('/status').then(r=>r.json()).then(j=>{
    document.getElementById('v').textContent=j.deg;
    document.getElementById('s').value=j.deg;
  });
},400);
</script></body></html>
)HTML";

void setup() {
  Serial.begin(115200);
  delay(300);

  ledcAttach(SERVO_PIN, 50, 16);      // 50Hz, 16bit
  writeAngle(90);                     // 上电回中位
  Serial.println();
  Serial.println("=== S2 Mini WiFi Servo ===");
  Serial.printf("servo on GPIO%d, pulse %d~%d us\n", SERVO_PIN, SERVO_MIN, SERVO_MAX);

  WiFi.mode(WIFI_AP_STA);

  bool joined = false;
  if (strlen(STA_SSID) > 0) {
    Serial.printf("connecting to \"%s\" ", STA_SSID);
    WiFi.begin(STA_SSID, STA_PASS);
    for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print("."); }
    Serial.println();
    joined = (WiFi.status() == WL_CONNECTED);
  }

  if (joined) {
    Serial.print("STA IP: http://");
    Serial.println(WiFi.localIP());
  } else {
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.print("AP: ");
    Serial.print(AP_SSID);
    Serial.print(" / ");
    Serial.print(AP_PASS);
    Serial.print("  ->  http://");
    Serial.println(WiFi.softAPIP());
  }

  server.on("/", []() {
    server.send_P(200, "text/html", PAGE);
  });
  server.on("/set", []() {
    if (server.hasArg("deg")) {
      sweeping = false;
      writeAngle(server.arg("deg").toInt());
      Serial.printf("angle = %d\n", angle);
    }
    server.send(200, "text/plain", String(angle));
  });
  server.on("/sweep", []() {
    sweeping = server.hasArg("on") && server.arg("on").toInt() != 0;
    Serial.printf("sweep = %d\n", sweeping);
    server.send(200, "text/plain", sweeping ? "1" : "0");
  });
  server.on("/status", []() {
    String j = "{\"deg\":" + String(angle) + ",\"sweep\":" + String(sweeping ? 1 : 0) + "}";
    server.send(200, "application/json", j);
  });
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
  server.begin();
  Serial.println("http server on port 80, ready");
}

void loop() {
  server.handleClient();

  if (sweeping && millis() - lastSweep > 20) {
    lastSweep = millis();
    static int a = 0;
    a += sweepDir * 2;
    if (a >= 180) { a = 180; sweepDir = -1; }
    if (a <= 0)   { a = 0;   sweepDir = 1; }
    writeAngle(a);
  }
}