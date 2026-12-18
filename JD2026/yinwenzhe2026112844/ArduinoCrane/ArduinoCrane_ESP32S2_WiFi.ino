/*
 * ArduinoCrane - ESP32-S2 Mini + WiFi 手机网页遥控版
 *
 * 工作方式：
 *   - ESP32-S2 Mini 建立一个本地 WiFi 热点（默认 SSID: ArduinoCrane-S2）
 *   - 手机连接该热点，浏览器打开 http://192.168.4.1
 *   - 网页上的两个滑杆分别控制“底座”和“吊臂”的目标角度
 *   - 程序仍按原来的速度斜坡缓慢转动，避免货物摆动
 *
 * 依赖库：ESP32Servo（Arduino IDE 库管理器安装）
 * 开发板：LOLIN S2 Mini
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ------------------------- WiFi 热点配置 -------------------------
// 密码至少 8 位，建议改成你自己记得住的密码。
const char* AP_SSID     = "ArduinoCrane-S2";
const char* AP_PASSWORD = "12345678";

// ------------------------- 引脚定义 -------------------------
#define PIN_LED          21   // 外接 LED（经 220~330Ω 电阻接 GND）
#define PIN_SERVO_BASE   17   // 底座舵机信号线（橙/黄）
#define PIN_SERVO_LIFT   18   // 吊臂舵机信号线（橙/黄）

// ------------------------- 参数定义 -------------------------
// SG90 的物理行程约 0~180°。这里先给完整行程；
// 如果机械结构在两端顶住或发出嗡嗡声，再把 0/180 改小（例如 5/175）。
const uint8_t  SERVO_MIN_ANGLE  = 0;
const uint8_t  SERVO_MAX_ANGLE  = 180;
const uint8_t  SERVO_CENTER     = 90;
const uint8_t  LIFT_STEP        = 2;    // 吊臂每 40ms 转动的角度
const uint16_t LOOP_INTERVAL_MS = 40;   // 运动控制更新周期

// 网页与 ESP32 的“心跳”超时时间。手机锁屏、离开页面或 WiFi 断开后，
// 超过这个时间没有收到网页请求，就自动把目标位置设为当前位置（停止）。
const uint16_t CONTROL_TIMEOUT_MS = 600;

// 如果某个轴的实际转向与网页方向相反，把对应的值改成 true 即可。
const bool INVERT_BASE = false;
const bool INVERT_LIFT = false;

Servo servoBase;
Servo servoLift;
WebServer server(80);

uint8_t actBase = SERVO_CENTER;
uint8_t actLift = SERVO_CENTER;
uint8_t targetBase = SERVO_CENTER;
uint8_t targetLift = SERVO_CENTER;

uint8_t toLed = 0;
bool baseRun = false;
bool liftRun = false;
uint32_t lastLoopMs = 0;
uint32_t lastContactMs = 0;

// ------------------------- 网页内容 -------------------------
const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>ESP32-S2 起重机遥控</title>
<style>
  :root{
    --bg:#0a1120; --card:#121d31; --card2:#17263e; --line:#263a58;
    --text:#eaf2ff; --muted:#8fa4c6; --blue:#4da3ff; --green:#4ade80;
    --red:#ff5d6c; --redDark:#cf2c40;
  }
  *{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
  html,body{margin:0;min-height:100%}
  body{
    font-family:-apple-system,BlinkMacSystemFont,"Segoe UI","PingFang SC","Microsoft YaHei",sans-serif;
    color:var(--text);
    background:radial-gradient(1000px 500px at 50% -15%,#1b335b 0%,var(--bg) 62%);
    padding:18px 16px 26px;
    padding:max(18px,env(safe-area-inset-top)) 16px max(26px,env(safe-area-inset-bottom));
  }
  .wrap{max-width:520px;margin:0 auto}
  header{display:flex;align-items:flex-start;justify-content:space-between;gap:12px;margin-bottom:16px}
  h1{font-size:21px;line-height:1.25;margin:0;letter-spacing:.2px}
  .sub{font-size:12px;color:var(--muted);margin-top:5px}
  .pill{
    display:flex;align-items:center;gap:7px;flex:none;margin-top:2px;
    padding:7px 10px;border-radius:999px;background:#0d182a;border:1px solid var(--line);
    font-size:12px;color:var(--muted);white-space:nowrap
  }
  .dot{width:8px;height:8px;border-radius:50%;background:var(--green);box-shadow:0 0 10px var(--green)}
  .dot.off{background:var(--red);box-shadow:0 0 10px var(--red)}
  .card{
    background:linear-gradient(180deg,var(--card2),var(--card));
    border:1px solid var(--line);border-radius:20px;padding:16px 16px 12px;
    margin-top:14px;box-shadow:0 12px 30px rgba(0,0,0,.22)
  }
  .head{display:flex;justify-content:space-between;align-items:baseline;gap:12px;margin-bottom:2px}
  .name{font-size:16px;font-weight:700}
  .angle{font-size:30px;font-weight:800;line-height:1;color:var(--blue);font-variant-numeric:tabular-nums}
  .angle small{font-size:14px;color:var(--muted);font-weight:600;margin-left:2px}
  .now{font-size:12px;color:var(--muted);margin:3px 0 0}
  input[type=range]{
    -webkit-appearance:none;appearance:none;width:100%;height:60px;margin:8px 0 0;
    background:transparent;touch-action:pan-y;cursor:pointer
  }
  input[type=range]:focus{outline:none}
  input[type=range]::-webkit-slider-runnable-track{
    height:16px;border-radius:999px;border:1px solid rgba(255,255,255,.16);
    background:linear-gradient(90deg,#215fbd 0%,#4da3ff 100%)
  }
  input[type=range]::-webkit-slider-thumb{
    -webkit-appearance:none;appearance:none;width:44px;height:44px;margin-top:-15px;
    border-radius:50%;background:#fff;border:5px solid var(--blue);
    box-shadow:0 5px 16px rgba(0,0,0,.5)
  }
  input[type=range]::-moz-range-track{
    height:16px;border-radius:999px;border:1px solid rgba(255,255,255,.16);
    background:linear-gradient(90deg,#215fbd 0%,#4da3ff 100%)
  }
  input[type=range]::-moz-range-thumb{
    width:34px;height:34px;border-radius:50%;background:#fff;border:5px solid var(--blue);
    box-shadow:0 5px 16px rgba(0,0,0,.5)
  }
  .ends{display:flex;justify-content:space-between;font-size:11px;color:var(--muted);padding:0 3px}
  .actions{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-top:16px}
  button{
    height:62px;border:0;border-radius:18px;color:#fff;font-size:17px;font-weight:800;
    font-family:inherit;cursor:pointer;transition:transform .08s ease,filter .15s ease
  }
  button:active{transform:scale(.97);filter:brightness(.9)}
  #centerBtn{background:linear-gradient(180deg,#3b78ee,#2558c4)}
  #stopBtn{background:linear-gradient(180deg,#ff6473,var(--redDark))}
  .note{
    margin-top:14px;padding:12px 14px;border-radius:14px;border:1px solid rgba(255,93,108,.3);
    background:rgba(255,93,108,.07);color:#ffc7ce;font-size:12px;line-height:1.6
  }
  .foot{text-align:center;color:var(--muted);font-size:11px;margin-top:14px;line-height:1.7}
  @media (max-height:600px){
    body{padding-top:10px}
    .card{padding-top:11px;padding-bottom:8px;margin-top:10px}
    input[type=range]{height:50px}
  }
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div>
      <h1>ESP32-S2 起重机遥控</h1>
      <div class="sub">拖动滑杆控制角度 · 松手自动保持</div>
    </div>
    <div class="pill"><span id="dot" class="dot"></span><span id="statusText">连接中</span></div>
  </header>

  <section class="card">
    <div class="head">
      <div class="name">底座回转</div>
      <div class="angle"><span id="baseVal">90</span><small>°</small></div>
    </div>
    <div class="now">当前：<span id="baseNow">90</span>°</div>
    <input id="base" type="range" min="0" max="180" step="1" value="90" aria-label="底座角度">
    <div class="ends"><span>0°</span><span>180°</span></div>
  </section>

  <section class="card">
    <div class="head">
      <div class="name">吊臂俯仰</div>
      <div class="angle"><span id="liftVal">90</span><small>°</small></div>
    </div>
    <div class="now">当前：<span id="liftNow">90</span>°</div>
    <input id="lift" type="range" min="0" max="180" step="1" value="90" aria-label="吊臂角度">
    <div class="ends"><span>0°</span><span>180°</span></div>
  </section>

  <div class="actions">
    <button id="centerBtn" type="button">回中 90°</button>
    <button id="stopBtn" type="button">立即停止</button>
  </div>

  <div class="note">
    安全提示：手机离开此页面、锁屏或 WiFi 断开后，舵机会在约 0.6 秒内自动停止。
    请仍在视野内操作，并保留一个方便断电的舵机电源开关。
  </div>
  <div class="foot">ESP32-S2 本地热点：192.168.4.1<br>无需互联网，手机直接连接即可</div>
</div>

<script>
(function () {
  const baseEl = document.getElementById('base');
  const liftEl = document.getElementById('lift');
  const baseVal = document.getElementById('baseVal');
  const liftVal = document.getElementById('liftVal');
  const baseNow = document.getElementById('baseNow');
  const liftNow = document.getElementById('liftNow');
  const dot = document.getElementById('dot');
  const statusText = document.getElementById('statusText');

  let lastInput = 0;
  let sendTimer = null;
  let polling = false;

  function setOnline(ok) {
    dot.classList.toggle('off', !ok);
    statusText.textContent = ok ? '已连接' : '连接中断';
  }

  function refreshLabels() {
    baseVal.textContent = baseEl.value;
    liftVal.textContent = liftEl.value;
  }

  function showStatus(s) {
    if (Date.now() - lastInput > 350) {
      baseEl.value = s.targetBase;
      liftEl.value = s.targetLift;
      refreshLabels();
    }
    baseNow.textContent = s.base;
    liftNow.textContent = s.lift;
  }

  async function sendTarget() {
    try {
      const r = await fetch('/api/set?base=' + baseEl.value + '&lift=' + liftEl.value, {cache: 'no-store'});
      if (!r.ok) throw new Error('set failed');
      const s = await r.json();
      setOnline(true);
      showStatus(s);
    } catch (e) {
      setOnline(false);
    }
  }

  function scheduleSend() {
    lastInput = Date.now();
    refreshLabels();
    clearTimeout(sendTimer);
    sendTimer = setTimeout(sendTarget, 40);
  }

  baseEl.addEventListener('input', scheduleSend);
  liftEl.addEventListener('input', scheduleSend);

  async function postStop() {
    try {
      const r = await fetch('/api/stop', {cache: 'no-store'});
      if (!r.ok) throw new Error('stop failed');
      const s = await r.json();
      setOnline(true);
      lastInput = Date.now() - 1000;
      showStatus(s);
    } catch (e) {
      setOnline(false);
    }
  }

  async function postCenter() {
    try {
      const r = await fetch('/api/center', {cache: 'no-store'});
      if (!r.ok) throw new Error('center failed');
      const s = await r.json();
      setOnline(true);
      lastInput = Date.now() - 1000;
      showStatus(s);
    } catch (e) {
      setOnline(false);
    }
  }

  document.getElementById('stopBtn').addEventListener('click', postStop);
  document.getElementById('centerBtn').addEventListener('click', postCenter);

  async function poll() {
    if (polling) return;
    polling = true;
    try {
      const r = await fetch('/api/status', {cache: 'no-store'});
      if (!r.ok) throw new Error('status failed');
      const s = await r.json();
      setOnline(true);
      showStatus(s);
    } catch (e) {
      setOnline(false);
    } finally {
      polling = false;
    }
  }

  function beaconStop() {
    try {
      if (navigator.sendBeacon) {
        navigator.sendBeacon('/api/stop');
      } else {
        fetch('/api/stop', {cache: 'no-store', keepalive: true});
      }
    } catch (e) {}
  }

  document.addEventListener('visibilitychange', function () {
    if (document.hidden) beaconStop();
  });
  window.addEventListener('pagehide', beaconStop);

  poll();
  setInterval(poll, 200);
})();
</script>
</body>
</html>
)HTML";

// ------------------------- 辅助函数 -------------------------
uint8_t logicalToServo(uint8_t angle, bool invert)
{
  if (invert) {
    return (uint8_t)(SERVO_MIN_ANGLE + SERVO_MAX_ANGLE - angle);
  }
  return angle;
}

String statusJson()
{
  String j = "{";
  j += "\"base\":" + String((int)actBase);
  j += ",\"lift\":" + String((int)actLift);
  j += ",\"targetBase\":" + String((int)targetBase);
  j += ",\"targetLift\":" + String((int)targetLift);
  j += ",\"moving\":";
  j += (baseRun || liftRun) ? "true" : "false";
  j += "}";
  return j;
}

void sendJson()
{
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", statusJson());
}

// ------------------------- HTTP 处理函数 -------------------------
void handleRoot()
{
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleSet()
{
  if (server.hasArg("base")) {
    long v = server.arg("base").toInt();
    targetBase = (uint8_t)constrain(v, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
  }
  if (server.hasArg("lift")) {
    long v = server.arg("lift").toInt();
    targetLift = (uint8_t)constrain(v, SERVO_MIN_ANGLE, SERVO_MAX_ANGLE);
  }
  lastContactMs = millis();
  sendJson();
}

void handleStatus()
{
  lastContactMs = millis();
  sendJson();
}

void handleCenter()
{
  targetBase = SERVO_CENTER;
  targetLift = SERVO_CENTER;
  lastContactMs = millis();
  sendJson();
}

void handleStop()
{
  targetBase = actBase;
  targetLift = actLift;
  lastContactMs = millis();
  sendJson();
}

// ------------------------- 初始化 -------------------------
void setup()
{
  Serial.begin(115200);

  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  servoBase.setPeriodHertz(50);
  servoLift.setPeriodHertz(50);
  servoBase.attach(PIN_SERVO_BASE, 500, 2400);
  servoLift.attach(PIN_SERVO_LIFT, 500, 2400);
  servoBase.write(SERVO_CENTER);
  servoLift.write(SERVO_CENTER);

  // 建立手机可直接连接的本地热点
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  WiFi.softAP(AP_SSID, AP_PASSWORD);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/set", HTTP_GET, handleSet);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/center", HTTP_GET, handleCenter);
  // 用 HTTP_ANY 是为了让手机页面关闭时 sendBeacon 发出的 POST 也能被接收。
  server.on("/api/stop", HTTP_ANY, handleStop);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204); });
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });

  server.begin();
  lastContactMs = millis();

  Serial.println();
  Serial.println("ArduinoCrane WiFi remote ready");
  Serial.print("AP SSID: ");
  Serial.println(AP_SSID);
  Serial.print("Open: http://");
  Serial.println(WiFi.softAPIP());
}

// ------------------------- 主循环 -------------------------
void loop()
{
  server.handleClient();

  uint32_t now = millis();

  // 网页心跳超时：冻结目标，防止 WiFi 断开后舵机继续朝旧目标运动。
  if (now - lastContactMs > CONTROL_TIMEOUT_MS) {
    targetBase = actBase;
    targetLift = actLift;
  }

  if (now - lastLoopMs < LOOP_INTERVAL_MS) {
    return;
  }
  lastLoopMs = now;

  // ------------------------- 指示灯 -------------------------
  if (toLed > 0) {
    toLed--;
  }
  if (toLed > 0 && toLed < 5) {
    digitalWrite(PIN_LED, HIGH);
  } else {
    digitalWrite(PIN_LED, LOW);
  }

  if (baseRun || liftRun) {
    if (toLed == 0 || toLed > 10) {
      toLed = 10;
    }
  } else if (toLed == 0) {
    toLed = 40;
  }

  // ------------------------- 底座 -------------------------
  if (actBase < targetBase) {
    actBase++;
    baseRun = true;
  } else if (actBase > targetBase) {
    actBase--;
    baseRun = true;
  } else {
    baseRun = false;
  }

  uint8_t outBase = (actBase >= 88 && actBase <= 92) ? SERVO_CENTER : actBase;
  servoBase.write(logicalToServo(outBase, INVERT_BASE));

  // ------------------------- 吊臂 -------------------------
  if (actLift < targetLift) {
    // 最后一步直接对齐目标，避免 +2 时越过目标产生抖动。
    actLift = (targetLift - actLift > LIFT_STEP) ? actLift + LIFT_STEP : targetLift;
    liftRun = true;
  } else if (actLift > targetLift) {
    actLift = (actLift - targetLift > LIFT_STEP) ? actLift - LIFT_STEP : targetLift;
    liftRun = true;
  } else {
    liftRun = false;
  }

  uint8_t outLift = (actLift >= 88 && actLift <= 92) ? SERVO_CENTER : actLift;
  servoLift.write(logicalToServo(outLift, INVERT_LIFT));
}
