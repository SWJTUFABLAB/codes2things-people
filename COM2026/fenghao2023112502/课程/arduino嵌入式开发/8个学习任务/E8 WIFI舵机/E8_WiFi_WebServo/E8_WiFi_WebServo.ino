/*
 * 实验 E8：WiFi 网页远程控制舵机 (WiFi HTTP Server + Servo)
 * 课程：《从代码到实物》—— Arduino 嵌入式开发
 * 适配开发板：Wemos Lolin S2 Mini (ESP32-S2)
 *
 * 【硬件接线】
 * - SG90 橙色信号线 -> GPIO 16
 * - SG90 红色电源线 -> VBUS (5V) 或 3.3V
 * - SG90 棕色接地线 -> GND
 * - 内置状态指示灯  -> GPIO 15（每次收到网页指令闪烁反馈）
 *
 * 【前置依赖】
 * - 需在库管理器安装 ESP32Servo，并修改下方 2.4GHz WiFi 账号密码
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ======= 请修改为你的 2.4GHz WiFi 名称与密码 =======
const char* WIFI_SSID = "Your_WiFi_SSID";
const char* WIFI_PASS = "Your_WiFi_Password";

constexpr int SERVO_PIN = 16;
constexpr int LED_PIN = 15;

WebServer server(80);
Servo myServo;

int currentAngle = 90;
bool sweepEnabled = false;
int sweepStep = 2;
unsigned long lastSweepMs = 0;

void applyServoAngle(int angle) {
  currentAngle = constrain(angle, 0, 180);
  myServo.write(currentAngle);
  // 板载灯短闪提示收到指令
  digitalWrite(LED_PIN, HIGH);
  delay(20);
  digitalWrite(LED_PIN, LOW);
}

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="zh-CN">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>ESP32-S2 WiFi 舵机控制台</title>
  <style>
    *{box-sizing:border-box}
    body{margin:0;min-height:100vh;display:flex;align-items:center;justify-content:center;background:#0b1220;color:#e2e8f0;font-family:system-ui,sans-serif;padding:16px}
    .panel{background:#111c33;border:1px solid #263656;border-radius:18px;padding:28px;max-width:390px;width:100%;box-shadow:0 16px 40px rgba(0,0,0,.4)}
    h1{margin:0 0 6px;font-size:1.25rem;color:#38bdf8}
    .sub{font-size:.82rem;color:#94a3b8;margin-bottom:22px}
    .dial{font-size:3rem;font-weight:800;text-align:center;color:#f8fafc;margin:8px 0 14px;font-variant-numeric:tabular-nums}
    input[type=range]{width:100%;accent-color:#38bdf8;height:8px;cursor:pointer}
    .presets{display:grid;grid-template-columns:repeat(5,1fr);gap:8px;margin-top:18px}
    button{background:#1e293b;color:#f8fafc;border:1px solid #334155;border-radius:10px;padding:10px 0;font-weight:700;cursor:pointer;transition:.15s}
    button:hover{background:#0284c7;border-color:#38bdf8}
    .sweep{width:100%;margin-top:14px;padding:12px;background:#0f766e;border-color:#14b8a6}
    .sweep.active{background:#dc2626;border-color:#f87171}
    .status{margin-top:14px;font-size:.8rem;color:#94a3b8;text-align:center}
  </style>
</head>
<body>
  <div class="panel">
    <h1>WiFi 9g 舵机远程控制台</h1>
    <div class="sub">Wemos Lolin S2 Mini · GPIO 16 · 50Hz PWM</div>
    <div class="dial"><span id="val">90</span>&deg;</div>
    <input id="slider" type="range" min="0" max="180" value="90">
    <div class="presets">
      <button onclick="setDeg(0)">0&deg;</button>
      <button onclick="setDeg(45)">45&deg;</button>
      <button onclick="setDeg(90)">90&deg;</button>
      <button onclick="setDeg(135)">135&deg;</button>
      <button onclick="setDeg(180)">180&deg;</button>
    </div>
    <button id="sweepBtn" class="sweep" onclick="toggleSweep()">开启自动往复扫描</button>
    <div id="status" class="status">就绪：拖动滑块或点击预设角度</div>
  </div>
  <script>
    const slider = document.getElementById('slider');
    const val = document.getElementById('val');
    const status = document.getElementById('status');
    const sweepBtn = document.getElementById('sweepBtn');
    let timer = null, sweeping = false;

    function sendAngle(deg) {
      fetch('/servo?angle=' + deg)
        .then(r => r.text())
        .then(txt => { status.textContent = txt; })
        .catch(() => { status.textContent = '通信失败，请检查 WiFi 连接'; });
    }
    function setDeg(deg) {
      sweeping = false; updateSweepUI();
      slider.value = deg; val.textContent = deg;
      sendAngle(deg);
    }
    slider.addEventListener('input', () => {
      val.textContent = slider.value;
      clearTimeout(timer);
      timer = setTimeout(() => sendAngle(slider.value), 60);
    });
    function updateSweepUI() {
      sweepBtn.classList.toggle('active', sweeping);
      sweepBtn.textContent = sweeping ? '停止自动往复扫描' : '开启自动往复扫描';
    }
    function toggleSweep() {
      sweeping = !sweeping; updateSweepUI();
      fetch('/sweep?en=' + (sweeping ? 1 : 0))
        .then(r => r.text()).then(t => status.textContent = t);
    }
  </script>
</body>
</html>)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleSetServo() {
  if (!server.hasArg("angle")) {
    server.send(400, "text/plain; charset=utf-8", "缺少 angle 参数");
    return;
  }
  sweepEnabled = false;
  int deg = server.arg("angle").toInt();
  applyServoAngle(deg);
  Serial.printf("[E8 HTTP] 舵机转至 %d°\n", currentAngle);
  server.send(200, "text/plain; charset=utf-8", "已定位至 " + String(currentAngle) + "°");
}

void handleSweep() {
  sweepEnabled = (server.hasArg("en") && server.arg("en") == "1");
  Serial.printf("[E8 HTTP] 自动扫描 -> %s\n", sweepEnabled ? "ON" : "OFF");
  server.send(200, "text/plain; charset=utf-8",
              sweepEnabled ? "自动往复扫描运行中..." : "已停止自动扫描");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  ESP32PWM::allocateTimer(0);
  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2400);
  myServo.write(currentAngle);

  Serial.print("[E8] 正在连接 WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi 连接成功!");
  Serial.print("请用手机/电脑打开舵机控制面板: http://");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/servo", handleSetServo);
  server.on("/sweep", handleSweep);
  server.begin();
}

void loop() {
  server.handleClient();

  // 非阻塞自动扫描，确保扫描期间网页仍能随时响应停止命令
  if (sweepEnabled && millis() - lastSweepMs >= 25) {
    lastSweepMs = millis();
    currentAngle += sweepStep;
    if (currentAngle >= 180) { currentAngle = 180; sweepStep = -2; }
    if (currentAngle <= 0)   { currentAngle = 0;   sweepStep = 2;  }
    myServo.write(currentAngle);
  }
}
