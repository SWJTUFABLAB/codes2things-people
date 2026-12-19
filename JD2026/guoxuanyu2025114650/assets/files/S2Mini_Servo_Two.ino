// ============================================================
//  LOLIN S2 Mini : 手机网页控制「两个舵机」同步反向动作
//
//  点一下按钮:
//     舵机1  0°  -> 90°
//     舵机2  90° -> 0°
//  再点一下: 反向回去（90°->0° / 0°->90°）
//  两个舵机同时、平滑转动，约 0.9 秒到位。
//
//  用法:
//    1. 上传后，iPhone 连 WiFi  S2Mini-Servo  密码 12345678
//    2. Safari 打开  http://192.168.4.1
//    3. 点页面上的大按钮
//
//  接线（每路舵机 3 根线）:
//    舵机1 橙/黄(信号) -> IO4     红 -> VBUS   棕/黑 -> GND
//    舵机2 橙/黄(信号) -> IO5     红 -> VBUS   棕/黑 -> GND
//  ★ 如果某个脚实际不通，把下面 SERVO1_PIN / SERVO2_PIN 改成你能转的脚
// ============================================================
#include <WiFi.h>
#include <WebServer.h>
const int SERVO1_PIN = 4;            // 舵机1 信号脚
const int SERVO2_PIN = 5;            // 舵机2 信号脚
const char* AP_SSID = "S2Mini-Servo";
const char* AP_PASS = "12345678";
const uint8_t  PWM_RES  = 14;
const uint32_t PWM_FREQ = 50;
const float    PULSE_MIN = 500.0f;
const float    PULSE_MAX = 2500.0f;
const float    PERIOD_US = 1000000.0f / PWM_FREQ;
const int STEP_DELAY_MS = 10;        // 每 10ms 走 1 度 -> 90 度约 0.9 秒
int cur1 = 0,  cur2 = 90;            // 当前角度
int tgt1 = 0,  tgt2 = 90;            // 目标角度
bool state = false;                  // false: 0/90  true: 90/0
WebServer server(80);
void writeServo(int pin, int a) {
  if (a < 0)   a = 0;
  if (a > 180) a = 180;
  float pulseUs = PULSE_MIN + (PULSE_MAX - PULSE_MIN) * (a / 180.0f);
  float dutyMax = (float)(1UL << PWM_RES) - 1.0f;
  uint32_t duty = (uint32_t)(pulseUs / PERIOD_US * dutyMax + 0.5f);
  ledcWrite(pin, duty);
}
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>S2 Mini 双舵机</title>
<style>
  body{font-family:-apple-system,sans-serif;margin:0;padding:24px;
       background:#0f1115;color:#e8e8e8;text-align:center;
       display:flex;flex-direction:column;justify-content:center;min-height:85vh}
  h1{font-size:20px;font-weight:600;margin:0 0 6px}
  .sub{color:#888;font-size:13px;margin-bottom:26px}
  .row{display:flex;gap:14px;justify-content:center;margin-bottom:22px}
  .card{flex:1;max-width:150px;background:#1a1d24;border-radius:16px;padding:16px 8px}
  .card .n{color:#888;font-size:13px}
  .card .a{font-size:40px;font-weight:700;color:#4ade80;margin-top:4px}
  button{width:82%;max-width:320px;margin:0 auto;padding:22px 0;font-size:20px;
       font-weight:700;border:none;border-radius:18px;background:#2563eb;color:#fff;
       -webkit-tap-highlight-color:transparent}
  button:active{background:#1d4ed8;transform:scale(.98)}
  .hint{color:#777;font-size:13px;margin-top:22px;line-height:1.6}
</style>
</head>
<body>
  <h1>双舵机同步反向控制</h1>
  <div class="sub" id="st">状态：舵机1 = 0°，舵机2 = 90°</div>
  <div class="row">
    <div class="card"><div class="n">舵机 1 (IO4)</div><div class="a" id="a1">0°</div></div>
    <div class="card"><div class="n">舵机 2 (IO5)</div><div class="a" id="a2">90°</div></div>
  </div>
  <button id="btn" onclick="press()">开始 → 90° / 0°</button>
  <div class="hint">按一下：舵机1 0°→90°，舵机2 90°→0°<br>再按一下：反向转回</div>
<script>
  var a1=document.getElementById('a1'), a2=document.getElementById('a2');
  var btn=document.getElementById('btn'), st=document.getElementById('st');
  var cur=0, busy=false;
  function render(v1,v2){
    a1.textContent=v1+'°'; a2.textContent=v2+'°';
    st.textContent='状态：舵机1 = '+v1+'°，舵机2 = '+v2+'°';
    var isA=(v1===90 && v2===0);
    btn.textContent = isA ? '返回 → 0° / 90°' : '开始 → 90° / 0°';
  }
  function press(){
    if(busy) return;
    busy=true;
    fetch('/toggle').then(function(r){return r.text();}).then(function(t){
      // 响应: "90,0" 或 "0,90"
      var p=t.split(',');
      render(parseInt(p[0]), parseInt(p[1]));
      busy=false;
    }).catch(function(){busy=false;});
  }
  function poll(){
    fetch('/state').then(function(r){return r.text();}).then(function(t){
      var p=t.split(',');
      render(parseInt(p[0]), parseInt(p[1]));
    }).catch(function(){});
  }
  poll();
  setInterval(poll, 800);
</script>
</body>
</html>
)rawliteral";
void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}
void handleToggle() {
  state = !state;
  tgt1 = state ? 90 : 0;
  tgt2 = state ? 0  : 90;
  Serial.print("toggle -> 舵机1="); Serial.print(tgt1);
  Serial.print(" 舵机2="); Serial.println(tgt2);
  server.send(200, "text/plain", String(tgt1) + "," + String(tgt2));
}
void handleState() {
  server.send(200, "text/plain", String(cur1) + "," + String(cur2));
}
void setup() {
  Serial.begin(115200);
  delay(1500);
  ledcAttach(SERVO1_PIN, PWM_FREQ, PWM_RES);
  ledcAttach(SERVO2_PIN, PWM_FREQ, PWM_RES);
  writeServo(SERVO1_PIN, cur1);
  writeServo(SERVO2_PIN, cur2);
  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(AP_SSID, AP_PASS);
  Serial.println();
  Serial.print("热点创建: "); Serial.println(ok ? "成功" : "失败");
  Serial.print("SSID: "); Serial.println(AP_SSID);
  Serial.print("密码: "); Serial.println(AP_PASS);
  Serial.print("浏览器打开: http://");
  Serial.println(WiFi.softAPIP());
  server.on("/", handleRoot);
  server.on("/toggle", handleToggle);
  server.on("/state", handleState);
  server.begin();
  Serial.println("HTTP 服务已启动，等待手机连接...");
}
void loop() {
  server.handleClient();
  static unsigned long lastStep = 0;
  if (millis() - lastStep >= (unsigned long)STEP_DELAY_MS) {
    lastStep = millis();
    bool moved = false;
    if (cur1 < tgt1) { cur1++; moved = true; }
    else if (cur1 > tgt1) { cur1--; moved = true; }
    if (cur2 < tgt2) { cur2++; moved = true; }
    else if (cur2 > tgt2) { cur2--; moved = true; }
    if (moved) {
      writeServo(SERVO1_PIN, cur1);
      writeServo(SERVO2_PIN, cur2);
    }
  }
}