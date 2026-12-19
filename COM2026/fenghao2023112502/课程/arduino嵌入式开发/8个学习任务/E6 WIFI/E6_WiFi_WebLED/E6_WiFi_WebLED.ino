/*
 * 实验 E6：WiFi 无线通信 —— 网页远程控制 LED (WiFi Web Server)
 * 课程：《从代码到实物》—— Arduino 嵌入式开发
 * 适配开发板：Wemos Lolin S2 Mini (ESP32-S2)
 *
 * 【使用说明】
 * 1. 修改下方的 WIFI_SSID 和 WIFI_PASS 为你的 2.4GHz WiFi（ESP32 不支持 5GHz WiFi）
 * 2. 烧录后打开串口监视器（115200），等待打印出设备局域网 IP 地址
 * 3. 在同一局域网下的手机或电脑浏览器中访问：
 *    - http://<设备IP>/   -> 打开可视化开关控制网页
 *    - http://<设备IP>/H  -> 直接点亮 LED（兼容任务书 SimpleWiFiServer 接口）
 *    - http://<设备IP>/L  -> 直接熄灭 LED
 */

#include <WiFi.h>
#include <WebServer.h>

// ======= 请修改为你的 2.4GHz WiFi 名称与密码 =======
const char* WIFI_SSID = "Your_WiFi_SSID";
const char* WIFI_PASS = "Your_WiFi_Password";

constexpr int LED_PIN = 15; // Lolin S2 Mini 内置 LED（若按示例外接可用 GPIO 5）

WebServer server(80);
bool ledOn = false;

String buildWebPage() {
  String statusText = ledOn ? "已开启 (ON)" : "已关闭 (OFF)";
  String statusColor = ledOn ? "#10b981" : "#64748b";
  String html = R"rawliteral(<!DOCTYPE html>
<html lang="zh-CN">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>ESP32-S2 WiFi 控灯</title>
  <style>
    body{font-family:system-ui,sans-serif;background:#0f172a;color:#f8fafc;display:flex;justify-content:center;align-items:center;min-height:100vh;margin:0}
    .card{background:#1e293b;padding:28px 32px;border-radius:16px;text-align:center;box-shadow:0 12px 32px rgba(0,0,0,.35);max-width:340px;width:90%}
    h1{font-size:1.3rem;margin:0 0 8px}
    .badge{display:inline-block;padding:6px 14px;border-radius:999px;font-weight:700;margin:14px 0 22px;background:)rawliteral" + statusColor + R"rawliteral(;color:#fff}
    .btns{display:flex;gap:12px;justify-content:center}
    a.btn{flex:1;padding:12px 0;border-radius:10px;text-decoration:none;font-weight:700;color:#fff}
    .on{background:#0284c7}.off{background:#475569}
    p.meta{font-size:.78rem;color:#94a3b8;margin-top:18px}
  </style>
</head>
<body>
  <div class="card">
    <h1>ESP32-S2 无线控灯终端</h1>
    <div class="badge">)rawliteral" + statusText + R"rawliteral(</div>
    <div class="btns">
      <a class="btn on" href="/H">点亮 LED (/H)</a>
      <a class="btn off" href="/L">熄灭 LED (/L)</a>
    </div>
    <p class="meta">Board: Wemos Lolin S2 Mini · GPIO 15</p>
  </div>
</body>
</html>)rawliteral";
  return html;
}

void setLedState(bool state) {
  ledOn = state;
  digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
  Serial.print("[WiFi HTTP] LED 切换为 -> ");
  Serial.println(ledOn ? "ON (/H)" : "OFF (/L)");
}

void handleRoot() {
  server.send(200, "text/html; charset=utf-8", buildWebPage());
}

void handleLedOn() {
  setLedState(true);
  server.send(200, "text/html; charset=utf-8", buildWebPage());
}

void handleLedOff() {
  setLedState(false);
  server.send(200, "text/html; charset=utf-8", buildWebPage());
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.println();
  Serial.print("[E6] 正在连接 WiFi: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    retry++;
    if (retry % 20 == 0) {
      Serial.println("\n仍在等待连接，请确认热点为 2.4GHz 且密码正确...");
    }
  }

  Serial.println("\nWiFi 连接成功!");
  Serial.print("请打开浏览器访问: http://");
  Serial.println(WiFi.localIP());
  Serial.print("直接开灯链接: http://");
  Serial.print(WiFi.localIP());
  Serial.println("/H");
  Serial.print("直接关灯链接: http://");
  Serial.print(WiFi.localIP());
  Serial.println("/L");

  // 注册 HTTP 路由
  server.on("/", handleRoot);
  server.on("/H", handleLedOn);
  server.on("/L", handleLedOff);
  server.begin();
  Serial.println("HTTP WebServer 已在 80 端口启动。");
}

void loop() {
  server.handleClient();
}
