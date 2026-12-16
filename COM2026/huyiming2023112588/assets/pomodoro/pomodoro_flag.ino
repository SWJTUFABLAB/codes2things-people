/*
 * 番茄专注旗 Pomodoro Focus Flag  —— 期末创客项目
 * 主控: ESP32-S2 Mini (LOLIN S2 MINI)
 *
 * 功能(对应项目方案 v1):
 *  1. 网页设置时长 1-600 分钟 + 25/45/60/90/120 快捷按钮
 *  2. 开始专注: 舵机立旗(0->90), 蓝灯常亮, 网页倒计时
 *  3. 专注结束: 放旗, 红灯呼吸, 进入 5 分钟休息
 *  4. 休息结束: 回待机, 番茄数 +1 (红灯快闪 10 秒表示完成)
 *  5. 按键/停止: 专注中取消; 休息中跳过; 待机时开始
 *  6. 每小时强制休息: 总时长 >60 分钟时每累计 60 分钟插 5 分钟休息
 *  7. 光敏提示: 环境光过暗时网页显示"建议开灯"
 *  8. 演示模式: 10 秒专注 + 10 秒休息 + 10 秒完成, 约 30 秒跑完
 *
 * 引脚(与《接线指南.html》一致):
 *  舵机信号 GPIO5   红LED GPIO11   蓝LED GPIO12
 *  按键 GPIO7(INPUT_PULLUP)   光敏 GPIO1(ADC)   板载LED GPIO15
 *
 * ★ 烧录前先改下面的 WIFI_SSID / WIFI_PASS, 必须是 2.4G WiFi(可用手机热点)
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

// ============ 需要你修改 ============
const char* WIFI_SSID = "你的WiFi名称";   // <-- 改成 2.4G WiFi 名称
const char* WIFI_PASS = "你的WiFi密码";   // <-- 改成密码

// ============ 引脚 ============
#define PIN_SERVO   5
#define PIN_RED     11
#define PIN_BLUE    12
#define PIN_BUTTON  7
#define PIN_LDR     1
#define PIN_BUILTIN 15

// ============ 舵机参数(50Hz / 12bit) ============
#define SERVO_FREQ   50
#define SERVO_RES    12
#define DUTY_CLOSE   102   // 0°
#define DUTY_OPEN    307   // 90°

// ============ 兼容 ESP32 Arduino core 2.x / 3.x 的 LEDC API ============
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  #define LEDC_V3 1
#endif
static void ledcInit(uint8_t pin, uint8_t ch, uint32_t freq, uint8_t res) {
#ifdef LEDC_V3
  ledcAttach(pin, freq, res);
#else
  ledcSetup(ch, freq, res);
  ledcAttachPin(pin, ch);
#endif
}
static void ledcOut(uint8_t pin, uint8_t ch, uint32_t duty) {
#ifdef LEDC_V3
  ledcWrite(pin, duty);
#else
  ledcWrite(ch, duty);
#endif
}

WebServer server(80);

// ============ 状态机 ============
enum St { ST_IDLE, ST_FOCUS, ST_BREAK, ST_DONE };
St state = ST_IDLE;

unsigned long lastSecMs = 0;        // 1 秒 tick
unsigned long lastBtnMs = 0;        // 按键防抖

int pomodoroCount = 0;              // 已完成番茄数
int durationSec   = 25 * 60;        // 本次设定总专注秒数
int remainFocusSec = 0;             // 还剩多少专注秒数(跨段累计)
int segRemainSec   = 0;             // 当前专注段剩余秒数
int breakRemainSec = 0;             // 休息剩余秒数
int doneRemainSec  = 0;             // 完成快闪剩余秒数
bool finalBreak    = false;         // 本次休息后是否进入"完成"(否则继续下一段专注)
bool demoMode      = false;

const int SEG_MAX   = 3600;         // 一个专注段最长 60 分钟
const int BREAK_SEC = 300;          // 休息 5 分钟
const int DONE_SEC  = 10;           // 完成快闪 10 秒

int lightValue = 0;                 // 光敏读数
const int DARK_THRESHOLD = 2000;    // 低于此值视为"过暗"(读数越小越暗)

// ============ 底层动作 ============
void servoAngle(int deg) {
  // 0°->102, 90°->307 线性映射
  int duty = DUTY_CLOSE + (int)((deg / 90.0) * (DUTY_OPEN - DUTY_CLOSE));
  ledcOut(PIN_SERVO, 0, duty);
}
void flagUp()   { servoAngle(90); }
void flagDown() { servoAngle(0); }

void redWrite(int duty)  { ledcOut(PIN_RED, 1, duty); }   // 0-255
void blueWrite(bool on)  { digitalWrite(PIN_BLUE, on ? HIGH : LOW); }

// ============ 状态切换 ============
void enterIdle() {
  state = ST_IDLE;
  flagDown();
  blueWrite(LOW);
  redWrite(0);
  demoMode = false;
  segRemainSec = 0;
  breakRemainSec = 0;
  doneRemainSec = 0;
}
void enterFocus() {
  state = ST_FOCUS;
  flagUp();
  redWrite(0);
  blueWrite(HIGH);                       // 蓝灯常亮
  segRemainSec = min(remainFocusSec, SEG_MAX);
}
void enterBreak(bool isFinal) {
  state = ST_BREAK;
  finalBreak = isFinal;
  flagDown();
  blueWrite(LOW);
  breakRemainSec = demoMode ? 10 : BREAK_SEC;   // 演示模式休息缩短为 10 秒
}
void enterDone() {
  state = ST_DONE;
  flagDown();
  blueWrite(LOW);
  pomodoroCount++;
  doneRemainSec = DONE_SEC;
}
void startFocus(int minutes) {
  if (minutes < 1) minutes = 1;
  if (minutes > 600) minutes = 600;
  durationSec = minutes * 60;
  remainFocusSec = durationSec;
  demoMode = false;
  enterFocus();
}
void startDemo() {
  demoMode = true;
  durationSec = 10;
  remainFocusSec = 10;                    // 10 秒专注
  enterFocus();
}

// 待机/专注/休息/完成 时按键该做什么
void onButton() {
  if (state == ST_IDLE) {
    startFocus(durationSec / 60 ? durationSec / 60 : 25);   // 用上次设定开始
  } else if (state == ST_FOCUS) {
    enterIdle();                                            // 专注中取消
  } else if (state == ST_BREAK) {
    // 休息中跳过
    if (finalBreak) enterDone();
    else enterFocus();
  } else if (state == ST_DONE) {
    enterIdle();
  }
}

// ============ 每秒计时 ============
void tick1s() {
  if (state == ST_FOCUS) {
    segRemainSec--;
    remainFocusSec--;
    if (segRemainSec <= 0) {
      // 本段专注结束: 还有剩余专注时间 -> 中间休息; 否则 -> 最终休息
      enterBreak(remainFocusSec <= 0);
    }
  } else if (state == ST_BREAK) {
    breakRemainSec--;
    if (breakRemainSec <= 0) {
      if (finalBreak) enterDone();
      else enterFocus();                 // 继续下一段专注
    }
  } else if (state == ST_DONE) {
    doneRemainSec--;
    if (doneRemainSec <= 0) enterIdle();
  }
}

// ============ 灯光动画(每帧非阻塞) ============
void updateLeds() {
  unsigned long t = millis();
  if (state == ST_IDLE) {
    // 蓝灯慢闪: 亮 800ms / 灭 800ms
    blueWrite((t % 1600) < 800);
    redWrite(0);
  } else if (state == ST_FOCUS) {
    blueWrite(HIGH);
    redWrite(0);
  } else if (state == ST_BREAK) {
    // 红灯呼吸: 0..255..0 三角波, 周期约 2 秒
    int phase = (t / 8) % 512;
    int duty = (phase < 256) ? phase : (511 - phase);
    redWrite(duty);
    blueWrite(LOW);
  } else if (state == ST_DONE) {
    // 红灯快闪: 200ms 周期
    redWrite(((t / 200) % 2) ? 255 : 0);
    blueWrite(LOW);
  }
  // 板载灯: 待机心跳, 其余常灭
  digitalWrite(PIN_BUILTIN, (state == ST_IDLE && (t % 1000) < 100) ? HIGH : LOW);
}

// ============ 网页 ============
const char* stateName() {
  switch (state) {
    case ST_IDLE:  return "待机";
    case ST_FOCUS: return "专注中";
    case ST_BREAK: return "休息中";
    case ST_DONE:  return "完成";
  }
  return "";
}
int displaySec() {
  if (state == ST_FOCUS) return segRemainSec;
  if (state == ST_BREAK) return breakRemainSec;
  if (state == ST_DONE)  return doneRemainSec;
  return 0;
}
String mmss(int sec) {
  if (sec < 0) sec = 0;
  char buf[16];
  snprintf(buf, sizeof(buf), "%02d:%02d", sec / 60, sec % 60);
  return String(buf);
}

// 供网页每秒 JS 拉取状态
void handleStatus() {
  String cd = (state == ST_IDLE) ? "--:--" : mmss(displaySec());
  String json = "{";
  json += "\"state\":\"" + String(stateName()) + "\",";
  json += "\"cd\":\"" + cd + "\",";
  json += "\"pomodoro\":" + String(pomodoroCount) + ",";
  json += "\"light\":" + String(lightValue) + ",";
  json += "\"dark\":" + String(lightValue < DARK_THRESHOLD ? "true" : "false");
  json += "}";
  server.send(200, "application/json", json);
}

void handleRoot() {
  // 解析命令
  if (server.hasArg("cmd")) {
    String cmd = server.arg("cmd");
    if (cmd == "start") {
      int m = server.hasArg("m") ? server.arg("m").toInt() : 25;
      startFocus(m);
    } else if (cmd == "stop") {
      enterIdle();
    } else if (cmd == "demo") {
      startDemo();
    }
    // 执行后重定向回首页, 避免刷新重复提交
    server.sendHeader("Location", "/");
    server.send(303);
    return;
  }

  String cd = (state == ST_IDLE) ? "--:--" : mmss(displaySec());
  String darkTip = (lightValue < DARK_THRESHOLD)
                 ? "<span style='color:#b45309'>环境光较暗, 建议开灯</span>"
                 : "<span style='color:#059669'>光线充足</span>";

  String html = "<!DOCTYPE html><html lang='zh-CN'><head><meta charset='utf-8'>";
  html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<title>番茄专注旗</title><style>";
  html += "body{font-family:-apple-system,'Microsoft YaHei',sans-serif;background:#f6f8fb;color:#1f2430;margin:0;padding:24px;text-align:center}";
  html += ".card{max-width:520px;margin:0 auto;background:#fff;border:1px solid #d8dde5;border-radius:16px;padding:28px;box-shadow:0 4px 20px rgba(0,0,0,.05)}";
  html += "h1{font-size:22px;margin:0 0 4px}.badge{display:inline-block;padding:4px 14px;border-radius:999px;background:#eff6ff;color:#2563eb;font-size:14px;margin:8px 0}";
  html += "#cd{font-size:76px;font-weight:700;letter-spacing:2px;margin:14px 0;font-variant-numeric:tabular-nums}";
  html += ".row{margin:14px 0}.btn,button{display:inline-block;border:none;border-radius:10px;padding:10px 16px;margin:4px;font-size:15px;cursor:pointer;text-decoration:none;background:#2563eb;color:#fff}";
  html += ".btn.gray{background:#eef1f6;color:#1f2430}.btn.green{background:#059669}.btn.orange{background:#d97706}";
  html += "input[type=number]{width:90px;padding:9px;border:1px solid #d8dde5;border-radius:8px;font-size:16px}";
  html += ".info{color:#5b6472;font-size:14px;margin-top:18px;line-height:1.9}";
  html += "</style></head><body><div class='card'>";
  html += "<h1>🍅 番茄专注旗</h1>";
  html += "<div class='badge' id='badge'>" + String(stateName()) + "</div>";
  html += "<div id='cd'>" + cd + "</div>";
  html += "<div class='row'>";
  html += "<a class='btn gray' href='/?cmd=start&m=25'>25</a>";
  html += "<a class='btn gray' href='/?cmd=start&m=45'>45</a>";
  html += "<a class='btn gray' href='/?cmd=start&m=60'>60</a>";
  html += "<a class='btn gray' href='/?cmd=start&m=90'>90</a>";
  html += "<a class='btn gray' href='/?cmd=start&m=120'>120</a> 分钟";
  html += "</div>";
  html += "<div class='row'><form action='/' method='get' style='display:inline'>";
  html += "<input type='hidden' name='cmd' value='start'>";
  html += "<input type='number' name='m' min='1' max='600' value='25'> 分钟 ";
  html += "<button type='submit'>开始专注</button></form></div>";
  html += "<div class='row'>";
  html += "<a class='btn orange' href='/?cmd=demo'>演示模式(30秒)</a>";
  html += "<a class='btn gray' href='/?cmd=stop'>停止</a>";
  html += "</div>";
  html += "<div class='info'>";
  html += "已完成番茄数:<b id='pomo'>" + String(pomodoroCount) + "</b><br>";
  html += "环境光数值:<b id='light'>" + String(lightValue) + "</b> · <span id='dark'>" + darkTip + "</span><br>";
  html += "超过 60 分钟将每小时自动休息 5 分钟";
  html += "</div></div>";
  html += "<script>";
  html += "function upd(){fetch('/status').then(r=>r.json()).then(d=>{";
  html += "document.getElementById('badge').innerText=d.state;";
  html += "document.getElementById('cd').innerText=d.cd;";
  html += "document.getElementById('pomo').innerText=d.pomodoro;";
  html += "document.getElementById('light').innerText=d.light;";
  html += "document.getElementById('dark').innerHTML=d.dark?\"<span style='color:#b45309'>环境光较暗, 建议开灯</span>\":\"<span style='color:#059669'>光线充足</span>\";";
  html += "}).catch(e=>{});} setInterval(upd,1000);";
  html += "</script></body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(PIN_BLUE, OUTPUT);
  pinMode(PIN_BUILTIN, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  // LEDC: 舵机通道0(50Hz/12bit), 红灯通道1(1000Hz/8bit 用于呼吸)
  ledcInit(PIN_SERVO, 0, SERVO_FREQ, SERVO_RES);
  ledcInit(PIN_RED,   1, 1000, 8);

  flagDown();                          // 上电旗放下
  redWrite(0);
  blueWrite(LOW);

  // WiFi (仅 2.4G)
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting WiFi");
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 30) {
    delay(300);
    Serial.print(".");
    tries++;
  }
  if (WiFi.isConnected()) {
    Serial.println();
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());     // 浏览器打开这个 IP
  } else {
    Serial.println("\nWiFi 连接失败: 检查 SSID/密码, 必须是 2.4G(可用手机热点)");
  }

  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.begin();
  Serial.println("HTTP server started");

  enterIdle();
  lastSecMs = millis();
}

void loop() {
  server.handleClient();

  // 光敏采样
  lightValue = analogRead(PIN_LDR);

  // 按键(下降沿 + 200ms 防抖)
  unsigned long now = millis();
  if (digitalRead(PIN_BUTTON) == LOW && (now - lastBtnMs) > 200) {
    lastBtnMs = now;
    onButton();
    while (digitalRead(PIN_BUTTON) == LOW) delay(10);   // 等松开
  }

  // 1 秒计时
  if (now - lastSecMs >= 1000) {
    lastSecMs += 1000;
    tick1s();
  }

  // 灯光动画
  updateLeds();
}
