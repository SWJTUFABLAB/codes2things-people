#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ================= 引脚与硬件定义 =================
const int PAN_PIN  = 18;  // 水平舵机 (GPIO 18)
const int TILT_PIN = 16;  // 垂直舵机 (GPIO 16)

Servo panServo, tiltServo;
WebServer server(80);

// 角度状态与平滑步进配置
int curPan = 90, curTilt = 90;
int tarPan = 90, tarTilt = 90;
const unsigned long stepDelay = 25; // 每度延时(ms)，数值越大转速越慢越稳
unsigned long lastPanTime = 0, lastTiltTime = 0;

// ================= 轻量 Web 控制界面 =================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 云台控制</title>
  <style>
    body { font-family: sans-serif; background: #f1f5f9; display: flex; justify-content: center; padding: 20px; }
    .box { background: white; width: 100%; max-width: 380px; padding: 24px; border-radius: 16px; box-shadow: 0 4px 12px rgba(0,0,0,0.08); text-align: center; }
    h2 { margin: 0 0 16px; color: #1e293b; font-size: 20px; }
    .item { margin: 18px 0; text-align: left; }
    .row { display: flex; justify-content: space-between; font-weight: bold; margin-bottom: 6px; }
    input[type=range] { width: 100%; height: 8px; }
    .btns { display: flex; gap: 8px; margin-top: 20px; }
    button { flex: 1; padding: 10px; border: none; border-radius: 8px; background: #2563eb; color: white; font-weight: bold; cursor: pointer; }
    button:active { background: #1d4ed8; }
  </style>
</head>
<body>
  <div class="box">
    <h2>🎮 ESP32-S2 智能云台</h2>
    <div class="item">
      <div class="row"><span>水平 (Pan)</span><span id="pv">90°</span></div>
      <input type="range" min="0" max="180" value="90" id="ps" oninput="setAngle('pan', this.value)" onchange="setAngle('pan', this.value, true)">
    </div>
    <div class="item">
      <div class="row"><span>垂直 (Tilt)</span><span id="tv">90°</span></div>
      <input type="range" min="30" max="150" value="90" id="ts" oninput="setAngle('tilt', this.value)" onchange="setAngle('tilt', this.value, true)">
    </div>
    <div class="btns">
      <button onclick="reset(90, 90)">居中复位 (90°)</button>
      <button onclick="reset(45, 90)">向左看</button>
      <button onclick="reset(135, 90)">向右看</button>
    </div>
  </div>
  <script>
    const lastSent = { pan: 0, tilt: 0 };
    function setAngle(axis, val, force = false) {
      document.getElementById(axis === 'pan' ? 'pv' : 'tv').innerText = val + '°';
      const now = Date.now();
      if (force || now - lastSent[axis] >= 50) {
        lastSent[axis] = now;
        fetch('/set?' + axis + '=' + val);
      }
    }
    function reset(p, t) {
      document.getElementById('ps').value = p;
      document.getElementById('ts').value = t;
      document.getElementById('pv').innerText = p + '°';
      document.getElementById('tv').innerText = t + '°';
      fetch('/set?pan=' + p + '&tilt=' + t);
    }
  </script>
</body>
</html>
)rawliteral";

// ================= 路由处理 =================
void handleRoot() { server.send(200, "text/html", index_html); }

void handleSet() {
  if (server.hasArg("pan"))  tarPan  = constrain(server.arg("pan").toInt(), 0, 180);
  if (server.hasArg("tilt")) tarTilt = constrain(server.arg("tilt").toInt(), 30, 150);
  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);

  // 初始化舵机 (50Hz, 500~2500us 脉宽)
  panServo.setPeriodHertz(50);
  tiltServo.setPeriodHertz(50);
  panServo.attach(PAN_PIN, 500, 2500);
  tiltServo.attach(TILT_PIN, 500, 2500);

  // 初始归中
  panServo.write(curPan);
  tiltServo.write(curTilt);

  // 开启 Wi-Fi AP 热点模式
  WiFi.softAP("ESP32_PanTilt", "12345678");
  Serial.print("Web 控制台地址: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.begin();
}

void loop() {
  server.handleClient();
  unsigned long now = millis();

  // 水平轴平滑移动（仅在未到位时更新舵机）
  if (curPan != tarPan && now - lastPanTime >= stepDelay) {
    lastPanTime = now;
    curPan += (curPan < tarPan) ? 1 : -1;
    panServo.write(curPan);
  }

  // 垂直轴平滑移动（仅在未到位时更新舵机）
  if (curTilt != tarTilt && now - lastTiltTime >= stepDelay) {
    lastTiltTime = now;
    curTilt += (curTilt < tarTilt) ? 1 : -1;
    tiltServo.write(curTilt);
  }
}
