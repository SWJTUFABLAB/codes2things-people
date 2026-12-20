/*
  S2 Mini · WiFi 远程控制板载 LED

  两种用法：
  1) 默认（不用改代码）：板子自己开热点
       WiFi 名: S2Mini-LED
       密码   : 12345678
       浏览器打开 http://192.168.4.1
  2) 接入你家/教室的路由器（手机和板子在同一 WiFi 下）：
       把下面 STA_SSID / STA_PASS 填上再烧录，
       串口会打印分配到的 IP，用手机访问 http://那个IP

  控制：开灯 / 关灯 / 亮度滑块（PWM 0~100%）
*/

#include <WiFi.h>
#include <WebServer.h>

#define LED       15          // 板载 LED
#define AP_SSID   "S2Mini-LED"
#define AP_PASS   "12345678"

// 想连路由器就填这两行；留空则只用热点模式
#define STA_SSID  ""
#define STA_PASS  ""

WebServer server(80);
int duty = 0;                 // 0~100

const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>S2 Mini LED</title>
<style>
body{font-family:system-ui,-apple-system,"Microsoft YaHei";background:#111;color:#eee;text-align:center;margin:0;padding:24px}
h1{font-size:20px;font-weight:600;margin-bottom:4px}
.card{background:#1c1c1e;border-radius:16px;padding:22px;max-width:420px;margin:18px auto}
button{font-size:18px;padding:14px 24px;margin:6px;border:0;border-radius:12px;background:#2c2c2e;color:#fff;cursor:pointer}
button.on{background:#0a84ff}
input[type=range]{width:100%;height:34px;accent-color:#0a84ff}
#v{font-size:38px;font-weight:700;color:#0a84ff;margin:8px}
small{color:#8e8e93}
</style></head><body>
<h1>S2 Mini LED 控制器</h1>
<div class="card">
  <div id="v">0%</div>
  <input id="s" type="range" min="0" max="100" value="0" oninput="setB(this.value)">
  <div>
    <button class="on" onclick="setB(100)">开灯</button>
    <button onclick="setB(0)">关灯</button>
  </div>
  <p><small>拖动滑块调亮度（PWM）</small></p>
</div>
<script>
function setB(p){
  document.getElementById('v').textContent=p+'%';
  document.getElementById('s').value=p;
  fetch('/bright?val='+p);
}
fetch('/status').then(r=>r.json()).then(j=>{
  document.getElementById('v').textContent=j.bright+'%';
  document.getElementById('s').value=j.bright;
});
</script></body></html>
)HTML";

void applyBright(int p) {
  if (p < 0) p = 0;
  if (p > 100) p = 100;
  duty = p;
  ledcWrite(LED, map(p, 0, 100, 0, 255));
  Serial.printf("bright = %d%%\n", p);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  ledcAttach(LED, 5000, 8);
  applyBright(0);

  Serial.println();
  Serial.println("=== S2 Mini WiFi LED ===");

  WiFi.mode(WIFI_AP_STA);

  int n = WiFi.scanNetworks();
  Serial.printf("wifi scan: %d networks\n", n);

  bool joined = false;
  if (strlen(STA_SSID) > 0) {
    Serial.printf("connecting to \"%s\" ", STA_SSID);
    WiFi.begin(STA_SSID, STA_PASS);
    for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) {
      delay(500);
      Serial.print(".");
    }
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
    Serial.print("   ->  http://");
    Serial.println(WiFi.softAPIP());
  }

  server.on("/", []() {
    server.send_P(200, "text/html", PAGE);
  });
  server.on("/status", []() {
    String j = "{\"bright\":" + String(duty) + "}";
    server.send(200, "application/json", j);
  });
  server.on("/bright", []() {
    if (server.hasArg("val")) applyBright(server.arg("val").toInt());
    server.send(200, "text/plain", "ok");
  });
  server.onNotFound([]() {
    server.send(404, "text/plain", "not found");
  });
  server.begin();
  Serial.println("http server on port 80, ready");
}

void loop() {
  server.handleClient();
}