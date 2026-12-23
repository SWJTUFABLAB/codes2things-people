/*
 * ESP32-S2 Mini 环境监测站 + Web 页面
 * 模块：DHT11(3脚, 蓝色外壳) / 0.96寸 OLED(SSD1306, I2C) / ESP32-S2 Mini (LOLIN/Wemos S2 Mini)
 *
 * 接线（全部一对一杜邦线，无汇流条、无 RGB、零焊接）：
 *   DHT11(3脚, 蓝壳) VCC -> GPIO17 (由代码输出 3.3V 供电，电流 <3mA)
 *                      DATA -> GPIO18 (模块自带上拉电阻，无需外接电阻)
 *                      GND -> GND (左内排)
 *   丝印顺序：VCC / DATA / GND（已确认）
 *   OLED   VDD -> 3V3 (专用电源脚)，GND -> GND (左外排)
 *          SCL -> GPIO4，SDA -> GPIO6
 *
 *   为什么 DHT11 用 GPIO17 供电：S2 Mini 只有一个 3V3，为遵守“不分叉”约束，
 *   OLED 用真 3V3，DHT11 由 GPIO 输出 3.3V（电流极小，安全）。
 *   杜邦线尽量短（<20cm）；若 DHT11 偶发 NaN，换带底板模块或缩短线。
 *   DHT11 只能读整数、测温 0~50C、湿度 20~90%；采样间隔至少 2 秒。
 *
 * 依赖库（Arduino IDE 库管理器安装）：
 *   DHT sensor library (Adafruit)
 *   Adafruit Unified Sensor
 *   Adafruit GFX Library
 *   Adafruit SSD1306
 * 开发板：ESP32S2 Dev Module（或 LOLIN S2 Mini）
 *   USB CDC On Boot: Enabled（否则 Serial 监视器无输出）
 *   Upload Speed: 921600
 */

#include <WiFi.h>
#include <WebServer.h>
#include "DHT.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------- Wi-Fi ----------
// 提交到仓库的版本使用占位符；本地烧录时替换为自己的热点名称和密码。
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

// ---------- DHT11 ----------
#define DHT_VDD_PIN 17   // 用 GPIO 给 DHT11 供电 3.3V
#define DHTPIN 18        // DATA
#define DHTTYPE DHT11    // 蓝色外壳 3 脚模块是 DHT11，不是 DHT22
DHT dht(DHTPIN, DHTTYPE);

// ---------- OLED（软件 I2C，用安全脚 4/6）----------
#define OLED_SDA 6
#define OLED_SCL 4
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
TwoWire i2cOLED(0);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &i2cOLED, -1);

// ---------- Web 服务 ----------
WebServer server(80);

// ---------- 全局状态 ----------
float temperature = NAN;
float humidity = NAN;
String ipStr = "0.0.0.0";
String stateStr = "init";
unsigned long lastSensorMs = 0;

// ---------- 根据温湿度决定舒适度 ----------
void updateState() {
  if (isnan(temperature) || isnan(humidity)) {
    stateStr = "sensor_error";
    return;
  }
  if (temperature >= 30 || humidity >= 75) {
    stateStr = "alert";
  } else if (temperature >= 26 || humidity <= 35) {
    stateStr = "warning";
  } else {
    stateStr = "comfort";
  }
}

// ---------- OLED 显示 ----------
void refreshOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print("ENV MONITOR S2");

  display.setCursor(0, 16);
  display.print("T:");
  display.print(isnan(temperature) ? "--.-" : String(temperature, 1));
  display.print("C  H:");
  display.print(isnan(humidity) ? "--.-" : String(humidity, 1));
  display.print("%");

  display.setCursor(0, 32);
  display.print("IP: ");
  display.print(ipStr);

  display.setCursor(0, 48);
  display.print("STA: ");
  display.print(stateStr);

  display.display();
}

// ---------- Web 页面 ----------
const char* INDEX_HTML = R"rawliteral(
<!DOCTYPE html>
<html lang="zh">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>环境哨兵 · 实时监测</title>
<style>
:root{--ac:#00e5c0;--ac2:#00b8ff;--gl:rgba(0,229,192,.16);--bg1:#060a12;--bg2:#0c1422;--sp:3s;--txt:#eaf2ff;--mut:#8b9bb4}
body[data-s="warning"]{--ac:#ffb020;--ac2:#ff7a45;--gl:rgba(255,176,32,.2);--sp:1.5s}
body[data-s="alert"]{--ac:#ff3b5c;--ac2:#ff6a3d;--gl:rgba(255,59,92,.26);--sp:.6s}
body[data-s="sensor_error"]{--ac:#a855f7;--ac2:#6366f1;--gl:rgba(168,85,247,.2);--sp:2s}
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;background:radial-gradient(ellipse 80% 50% at 50% -10%,var(--gl),transparent 70%),linear-gradient(165deg,var(--bg1),var(--bg2));color:var(--txt);min-height:100vh;display:flex;align-items:center;justify-content:center;padding:16px;transition:background .8s}
.wrap{width:100%;max-width:460px}
.hd{display:flex;align-items:center;justify-content:space-between;margin-bottom:18px}
.ttl{font-size:12px;letter-spacing:3px;color:var(--mut)}
.badge{display:flex;align-items:center;gap:8px;padding:7px 14px;border-radius:20px;background:rgba(255,255,255,.04);border:1px solid var(--ac);font-size:12px;color:var(--ac);box-shadow:0 0 18px var(--gl)}
.dot{width:8px;height:8px;border-radius:50%;background:var(--ac);box-shadow:0 0 10px var(--ac);animation:pulse var(--sp) infinite}
@keyframes pulse{0%,100%{opacity:1;transform:scale(1)}50%{opacity:.35;transform:scale(.6)}}
.card{position:relative;background:rgba(255,255,255,.035);border:1px solid rgba(255,255,255,.08);border-radius:24px;padding:26px;backdrop-filter:blur(14px);overflow:hidden}
.card:before{content:"";position:absolute;top:0;left:0;right:0;height:2px;background:linear-gradient(90deg,transparent,var(--ac),transparent);box-shadow:0 0 20px var(--ac)}
.dials{display:flex;gap:14px;justify-content:center;margin:6px 0 22px}
.dial{flex:1;text-align:center}
.ring{position:relative;width:124px;height:124px;margin:0 auto}
.ring svg{transform:rotate(-90deg)}
.ring circle{fill:none;stroke-width:7;stroke-linecap:round}
.bg{stroke:rgba(255,255,255,.07)}
.fg{stroke:var(--ac);stroke-dasharray:295;stroke-dashoffset:295;transition:stroke-dashoffset 1s ease,stroke .6s;filter:drop-shadow(0 0 6px var(--ac))}
.val{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center}
.num{font-size:32px;font-weight:600;color:var(--txt);text-shadow:0 0 20px var(--gl)}
.unit{font-size:11px;color:var(--mut);margin-top:2px}
.lab{font-size:11px;color:var(--mut);letter-spacing:2px;margin-top:8px}
.comfort{margin:20px 0}
.cbar{height:8px;background:rgba(255,255,255,.08);border-radius:4px;position:relative}
.cfill{height:100%;border-radius:4px;background:linear-gradient(90deg,var(--ac2),var(--ac));transition:width .8s;box-shadow:0 0 12px var(--gl)}
.zone{position:absolute;top:-4px;width:2px;height:16px;background:rgba(255,255,255,.3)}
.cmeta{display:flex;justify-content:space-between;font-size:11px;color:var(--mut);margin-top:8px}
.msg{text-align:center;font-size:13px;color:var(--ac);margin:18px 0 4px;min-height:20px;letter-spacing:.5px}
.wave{height:36px;margin-top:14px;width:100%}
.wave path{fill:none;stroke:var(--ac);stroke-width:1.5;stroke-dasharray:9 7;animation:flow 2s linear infinite;opacity:.6}
@keyframes flow{to{stroke-dashoffset:-32}}
.ft{display:flex;justify-content:space-between;font-size:11px;color:var(--mut);margin-top:18px;padding-top:14px;border-top:1px solid rgba(255,255,255,.06)}
@keyframes scan{0%{transform:translateY(-100%)}100%{transform:translateY(100%)}}
body[data-s="alert"] .card:after{content:"";position:absolute;inset:0;background:linear-gradient(transparent,rgba(255,59,92,.1),transparent);animation:scan 1.6s linear infinite;pointer-events:none}
</style>
</head>
<body data-s="comfort">
<div class="wrap">
  <div class="hd"><div class="ttl">ENV SENTINEL · LIVE</div><div class="badge"><span class="dot"></span><span id="st">舒适</span></div></div>
  <div class="card">
    <div class="dials">
      <div class="dial"><div class="ring"><svg viewBox="0 0 100 100"><circle class="bg" cx="50" cy="50" r="47"/><circle class="fg" id="rt" cx="50" cy="50" r="47"/></svg><div class="val"><span class="num" id="t">--</span><span class="unit">°C</span></div></div><div class="lab">温度</div></div>
      <div class="dial"><div class="ring"><svg viewBox="0 0 100 100"><circle class="bg" cx="50" cy="50" r="47"/><circle class="fg" id="rh" cx="50" cy="50" r="47"/></svg><div class="val"><span class="num" id="h">--</span><span class="unit">%</span></div></div><div class="lab">湿度</div></div>
    </div>
    <div class="comfort"><div class="cbar"><div class="cfill" id="cf" style="width:50%"></div><div class="zone" style="left:35%"></div><div class="zone" style="left:75%"></div></div><div class="cmeta"><span>干燥</span><span>舒适区 35–75%</span><span>潮湿</span></div></div>
    <div class="msg" id="msg">环境舒适，一切正常</div>
    <svg class="wave" viewBox="0 0 400 40" preserveAspectRatio="none"><path d="M0 20 Q 25 5 50 20 T 100 20 T 150 20 T 200 20 T 250 20 T 300 20 T 350 20 T 400 20"/></svg>
    <div class="ft"><span id="ip">--</span><span id="tm">--:--:--</span></div>
  </div>
</div>
<script>
var C={comfort:['舒适','环境舒适，一切正常'],warning:['注意','偏热或偏干，请注意调节'],alert:['警报','高温高湿，请立即处理'],sensor_error:['离线','传感器读取失败，检查接线']};
function desc(s,t,h){
  if(s==='sensor_error')return '传感器读取失败，检查接线';
  if(s==='alert'){if(t>=30&&h>=75)return '高温高湿双重警报！';if(t>=30)return '温度过高，请降温';return '湿度过高，请除湿';}
  if(s==='warning'){if(t>=26&&h<=35)return '偏热偏干，注意补水通风';if(t>=26)return '温度偏高，注意通风';if(h<=35)return '空气干燥，注意加湿';return '环境略有偏差';}
  return '环境舒适，一切正常';
}
function set(s,t,h){
  document.body.dataset.s=s;
  document.getElementById('st').textContent=C[s][0];
  document.getElementById('msg').textContent=desc(s,t,h);
  if(t!==null&&!isNaN(t)){document.getElementById('t').textContent=t.toFixed(1);document.getElementById('rt').style.strokeDashoffset=295-295*Math.min(1,Math.max(0,(t+10)/60));}
  else{document.getElementById('t').textContent='--';document.getElementById('rt').style.strokeDashoffset=295;}
  if(h!==null&&!isNaN(h)){document.getElementById('h').textContent=h.toFixed(1);document.getElementById('rh').style.strokeDashoffset=295-295*Math.min(1,Math.max(0,h/100));document.getElementById('cf').style.width=Math.min(100,Math.max(0,h))+'%';}
  else{document.getElementById('h').textContent='--';document.getElementById('rh').style.strokeDashoffset=295;document.getElementById('cf').style.width='0%';}
}
function refresh(){
  fetch('/sensor').then(r=>r.json()).then(d=>{
    set(d.state,d.temperature,d.humidity);
    document.getElementById('ip').textContent=d.ip;
    document.getElementById('tm').textContent=new Date().toLocaleTimeString();
  }).catch(()=>{});
}
setInterval(refresh,1500);refresh();
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

void handleSensor() {
  String t = isnan(temperature) ? "null" : String(temperature, 1);
  String h = isnan(humidity) ? "null" : String(humidity, 1);
  String json = "{\"temperature\":" + t + ",\"humidity\":" + h +
                ",\"state\":\"" + stateStr + "\",\"ip\":\"" + ipStr + "\"}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  delay(100);

  // DHT11 供电：GPIO17 输出 3.3V，先上电再等传感器稳定（DHT11 上电需等 1 秒以上）
  pinMode(DHT_VDD_PIN, OUTPUT);
  digitalWrite(DHT_VDD_PIN, HIGH);
  delay(2000);
  dht.begin();

  // OLED：软件 I2C
  i2cOLED.begin(OLED_SDA, OLED_SCL, 400000);
  // 第4参数 false：不让 SSD1306 库重复调用 i2cOLED.begin()，否则会覆盖 GPIO4/6 导致黑屏
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C, false, false)) {
    Serial.println("OLED 未找到，请检查接线和地址");
  } else {
    display.clearDisplay();
    display.display();
  }

  // Wi-Fi：先尝试连热点，失败则自己开 AP 兜底（手机直接连板子）
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("连接 Wi-Fi");
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry++ < 40) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    ipStr = WiFi.localIP().toString();
    Serial.print("IP: ");
    Serial.println(ipStr);
  } else {
    Serial.println("Wi-Fi 连接失败，启用 AP 兜底模式");
    WiFi.mode(WIFI_AP);
    WiFi.softAP("S2-Monitor", "12345678");
    ipStr = WiFi.softAPIP().toString();
    Serial.print("请连热点 S2-Monitor（密码 12345678），浏览器访问 ");
    Serial.println(ipStr);
  }

  // Web 路由
  server.on("/", handleRoot);
  server.on("/sensor", handleSensor);
  server.begin();
  Serial.println("Web 服务已启动");
}

void loop() {
  server.handleClient();

  if (millis() - lastSensorMs > 2000) {
    lastSensorMs = millis();
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    // DHT11 物理范围：温度 0~50C，湿度 20~90%。超范围视为无效，保留上一次有效值
    bool tOK = !isnan(t) && t >= 0.0f && t <= 50.0f;
    bool hOK = !isnan(h) && h >= 20.0f && h <= 90.0f;
    if (tOK) temperature = t;
    if (hOK) humidity = h;
    if (!tOK || !hOK) {
      Serial.printf("读数越界已忽略 raw T=%.1f H=%.1f\n", t, h);
    }
    updateState();
    refreshOLED();
    Serial.printf("T=%.1fC H=%.1f%% STA=%s\n", temperature, humidity, stateStr.c_str());
  }
}
