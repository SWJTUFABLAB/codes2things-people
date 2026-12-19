#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ================= 1. 引脚定义 =================
const int PAN_PIN    = 18;  // 水平舵机 (GPIO 18)
const int TILT_PIN   = 16;  // 垂直舵机 (GPIO 16)

const int LDR_TOP    = 1;   // 光敏 - 上 (GPIO 1)
const int LDR_BOTTOM = 2;   // 光敏 - 下 (GPIO 2)
const int LDR_LEFT   = 3;   // 光敏 - 左 (GPIO 3)
const int LDR_RIGHT  = 4;   // 光敏 - 右 (GPIO 4)

const int ALERT_LED  = 12;  // 低亮度提醒 LED (GPIO 12)

// ================= 2. 调参区 =================
// 方向校准：若发现向日葵背着光转，将对应的 1 改为 -1
const int PAN_DIR  = 1;
const int TILT_DIR = 1;

// 1kΩ 分压适配阈值（可按串口实测微调）
const int DARK_THRESHOLD = 150;  // 平均亮度低于此值时亮灯并暂停追光
const int DIFF_THRESHOLD = 35;   // 亮度差大于此值才转动，防止原地抖动

// 平滑步进与角度限位
const unsigned long STEP_DELAY     = 25;
const unsigned long SENSE_INTERVAL = 80;
const int PAN_MIN  = 0,  PAN_MAX  = 180;
const int TILT_MIN = 30, TILT_MAX = 150;

// ================= 3. 全局状态 =================
Servo panServo, tiltServo;
WebServer server(80);

int curPan = 90, curTilt = 90;
int tarPan = 90, tarTilt = 90;
unsigned long lastPanTime = 0, lastTiltTime = 0, lastSenseTime = 0, lastLogTime = 0;

bool autoMode = true;
bool isDark   = false;
int valTop = 0, valBottom = 0, valLeft = 0, valRight = 0, valAvg = 0;

// ================= 4. 手机 Web 控制台 =================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 智能追光向日葵</title>
  <style>
    body { font-family: -apple-system, sans-serif; background: #f1f5f9; display: flex; justify-content: center; padding: 16px; margin: 0; }
    .box { background: #fff; width: 100%; max-width: 400px; padding: 22px; border-radius: 16px; box-shadow: 0 4px 14px rgba(0,0,0,0.08); }
    h2 { margin: 0 0 14px; text-align: center; color: #0f172a; font-size: 20px; }
    .alert { display: none; background: #fee2e2; color: #b91c1c; border: 1px solid #fca5a5; padding: 10px; border-radius: 10px; text-align: center; font-weight: bold; margin-bottom: 14px; }
    .alert.show { display: block; }
    .grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 8px; background: #f8fafc; padding: 12px; border-radius: 10px; margin-bottom: 14px; font-size: 13px; color: #334155; }
    .grid b { color: #0f172a; }
    .mode-bar { display: flex; gap: 8px; margin-bottom: 16px; }
    .mode-bar button { flex: 1; padding: 10px; border: 2px solid #cbd5e1; border-radius: 10px; background: #fff; font-weight: bold; cursor: pointer; color: #475569; }
    .mode-bar button.active { background: #2563eb; border-color: #2563eb; color: #fff; }
    .item { margin: 14px 0; }
    .row { display: flex; justify-content: space-between; font-weight: bold; font-size: 14px; margin-bottom: 6px; }
    input[type=range] { width: 100%; }
    .btns { display: flex; gap: 8px; margin-top: 14px; }
    .btns button { flex: 1; padding: 10px; border: none; border-radius: 8px; background: #0f766e; color: #fff; font-weight: bold; cursor: pointer; }
  </style>
</head>
<body>
  <div class="box">
    <h2>ESP32-S2 智能追光向日葵</h2>
    <div id="darkAlert" class="alert">环境光线过暗，已点亮提醒 LED，请及时补光</div>

    <div class="grid">
      <div>上(Top): <b id="vT">0</b></div>
      <div>下(Bottom): <b id="vB">0</b></div>
      <div>左(Left): <b id="vL">0</b></div>
      <div>右(Right): <b id="vR">0</b></div>
      <div>平均亮度: <b id="vAvg">0</b></div>
      <div>当前模式: <b id="vMode">自动追光</b></div>
    </div>

    <div class="mode-bar">
      <button id="btnAuto" class="active" onclick="setMode(1)">自动追光</button>
      <button id="btnMan" onclick="setMode(0)">手动遥控</button>
    </div>

    <div class="item">
      <div class="row"><span>水平角度 (Pan)</span><span id="pv">90°</span></div>
      <input type="range" min="0" max="180" value="90" id="ps" oninput="setAngle('pan', this.value)" onchange="setAngle('pan', this.value, true)">
    </div>
    <div class="item">
      <div class="row"><span>垂直角度 (Tilt)</span><span id="tv">90°</span></div>
      <input type="range" min="30" max="150" value="90" id="ts" oninput="setAngle('tilt', this.value)" onchange="setAngle('tilt', this.value, true)">
    </div>
    <div class="btns">
      <button onclick="resetPose(90, 90)">居中复位 (90°)</button>
    </div>
  </div>

  <script>
    const lastSent = { pan: 0, tilt: 0 };
    function setMode(m) {
      fetch('/mode?auto=' + m).then(refresh);
    }
    function setAngle(axis, val, force = false) {
      document.getElementById(axis === 'pan' ? 'pv' : 'tv').innerText = val + '°';
      const now = Date.now();
      if (force || now - lastSent[axis] >= 50) {
        lastSent[axis] = now;
        fetch('/set?' + axis + '=' + val);
      }
    }
    function resetPose(p, t) {
      document.getElementById('ps').value = p;
      document.getElementById('ts').value = t;
      document.getElementById('pv').innerText = p + '°';
      document.getElementById('tv').innerText = t + '°';
      fetch('/set?pan=' + p + '&tilt=' + t);
    }
    function refresh() {
      fetch('/status').then(r => r.json()).then(d => {
        document.getElementById('vT').innerText = d.top;
        document.getElementById('vB').innerText = d.bottom;
        document.getElementById('vL').innerText = d.left;
        document.getElementById('vR').innerText = d.right;
        document.getElementById('vAvg').innerText = d.avg;
        document.getElementById('vMode').innerText = d.auto ? '自动追光' : '手动遥控';
        document.getElementById('btnAuto').className = d.auto ? 'active' : '';
        document.getElementById('btnMan').className = d.auto ? '' : 'active';
        document.getElementById('darkAlert').className = d.dark ? 'alert show' : 'alert';
        if (d.auto) {
          document.getElementById('ps').value = d.pan;
          document.getElementById('ts').value = d.tilt;
          document.getElementById('pv').innerText = d.pan + '°';
          document.getElementById('tv').innerText = d.tilt + '°';
        }
      }).catch(() => {});
    }
    setInterval(refresh, 500);
    refresh();
  </script>
</body>
</html>
)rawliteral";

// ================= 5. 工具与路由 =================
int readSmooth(int pin) {
  long sum = 0;
  for (int i = 0; i < 6; i++) {
    sum += analogRead(pin);
  }
  return sum / 6;
}

void handleRoot() { server.send(200, "text/html", index_html); }

void handleSet() {
  autoMode = false;
  if (server.hasArg("pan"))  tarPan  = constrain(server.arg("pan").toInt(), PAN_MIN, PAN_MAX);
  if (server.hasArg("tilt")) tarTilt = constrain(server.arg("tilt").toInt(), TILT_MIN, TILT_MAX);
  server.send(200, "text/plain", "OK");
}

void handleMode() {
  if (server.hasArg("auto")) {
    autoMode = (server.arg("auto").toInt() == 1);
  }
  server.send(200, "text/plain", "OK");
}

void handleStatus() {
  String json = "{";
  json += "\"top\":"    + String(valTop) + ",";
  json += "\"bottom\":" + String(valBottom) + ",";
  json += "\"left\":"   + String(valLeft) + ",";
  json += "\"right\":"  + String(valRight) + ",";
  json += "\"avg\":"    + String(valAvg) + ",";
  json += "\"pan\":"    + String(curPan) + ",";
  json += "\"tilt\":"   + String(curTilt) + ",";
  json += "\"auto\":"   + String(autoMode ? "true" : "false") + ",";
  json += "\"dark\":"   + String(isDark ? "true" : "false");
  json += "}";
  server.send(200, "application/json", json);
}

// ================= 6. 初始化与主循环 =================
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  pinMode(ALERT_LED, OUTPUT);
  digitalWrite(ALERT_LED, LOW);

  panServo.setPeriodHertz(50);
  tiltServo.setPeriodHertz(50);
  panServo.attach(PAN_PIN, 500, 2500);
  tiltServo.attach(TILT_PIN, 500, 2500);
  panServo.write(curPan);
  tiltServo.write(curTilt);

  WiFi.softAP("ESP32_Sunflower", "12345678");
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/mode", handleMode);
  server.on("/status", handleStatus);
  server.begin();

  Serial.println("=== ESP32-S2 智能追光向日葵已启动 ===");
  Serial.print("Web 地址: http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
  unsigned long now = millis();

  if (now - lastSenseTime >= SENSE_INTERVAL) {
    lastSenseTime = now;

    valTop    = readSmooth(LDR_TOP);
    valBottom = readSmooth(LDR_BOTTOM);
    valLeft   = readSmooth(LDR_LEFT);
    valRight  = readSmooth(LDR_RIGHT);
    valAvg    = (valTop + valBottom + valLeft + valRight) / 4;

    isDark = (valAvg < DARK_THRESHOLD);
    digitalWrite(ALERT_LED, isDark ? HIGH : LOW);

    if (autoMode && !isDark) {
      int diffLR = valLeft - valRight;
      int diffTB = valTop - valBottom;

      if (diffLR > DIFF_THRESHOLD) {
        tarPan = constrain(tarPan + 2 * PAN_DIR, PAN_MIN, PAN_MAX);
      } else if (diffLR < -DIFF_THRESHOLD) {
        tarPan = constrain(tarPan - 2 * PAN_DIR, PAN_MIN, PAN_MAX);
      }

      if (diffTB > DIFF_THRESHOLD) {
        tarTilt = constrain(tarTilt + 2 * TILT_DIR, TILT_MIN, TILT_MAX);
      } else if (diffTB < -DIFF_THRESHOLD) {
        tarTilt = constrain(tarTilt - 2 * TILT_DIR, TILT_MIN, TILT_MAX);
      }
    }
  }

  if (curPan != tarPan && now - lastPanTime >= STEP_DELAY) {
    lastPanTime = now;
    curPan += (curPan < tarPan) ? 1 : -1;
    panServo.write(curPan);
  }
  if (curTilt != tarTilt && now - lastTiltTime >= STEP_DELAY) {
    lastTiltTime = now;
    curTilt += (curTilt < tarTilt) ? 1 : -1;
    tiltServo.write(curTilt);
  }

  if (now - lastLogTime >= 500) {
    lastLogTime = now;
    Serial.printf("上:%4d 下:%4d 左:%4d 右:%4d | 平均:%4d | Pan:%3d Tilt:%3d | %s\n",
                  valTop, valBottom, valLeft, valRight, valAvg,
                  curPan, curTilt, isDark ? "【光线过暗-LED亮】" : "正常");
  }
}
