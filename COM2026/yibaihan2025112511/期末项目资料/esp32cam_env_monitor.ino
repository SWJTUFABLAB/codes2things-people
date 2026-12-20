/*
 * ESP32-CAM-MB 环境监测 + 网络摄像头 + OLED 本地显示
 * 模块：DHT22(4脚) / 0.96寸 OLED(SSD1306, I2C) / ESP32-CAM-MB
 *
 * 接线（全部一对一杜邦线，无汇流条、无 RGB）：
 *   DHT22(4脚) 1 VDD -> 3V3，2 DATA -> GPIO13，3 NC -> 悬空，4 GND -> GND1
 *                零焊接：DHT 库 begin()/read() 自动开启 ESP32 内部上拉，DATA 无需外接电阻；
 *                杜邦线尽量短（<20cm），若偶发 NaN 再考虑外接 4.7k 上拉或换带底板模块
 *   OLED   SDA -> GPIO14，SCL -> GPIO15，VDD(VCC) -> VCC(模块 3.3V 输出)，GND -> GND2
 *   不插 SD 卡；GPIO12 保持低，GPIO15 由上拉保持高，满足启动要求
 *   注意：VCC 默认 3.3V；若实测为 5V，则 OLED 的 VCC 改接 3V3，DHT22 的 VCC 改接 VCC
 *
 * 依赖库（Arduino IDE 库管理器安装）：
 *   DHT sensor library (Adafruit)
 *   Adafruit Unified Sensor
 *   Adafruit GFX Library
 *   Adafruit SSD1306
 * 开发板：AI Thinker ESP32-CAM，上传速率 115200
 */

#include <WiFi.h>
#include <WebServer.h>
#include <esp_camera.h>
#include "DHT.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------- Wi-Fi ----------
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

// ---------- DHT22 ----------
#define DHTPIN 13
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// ---------- OLED（软件 I2C，避开摄像头占用的 21/22）----------
#define OLED_SDA 14
#define OLED_SCL 15
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
TwoWire i2cOLED(0);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &i2cOLED, -1);

// 本方案未使用 RGB 灯板：一对一杜邦线无法分叉供电，已删除 WS2812 与电平转换器

// ---------- Web 服务 ----------
WebServer server(80);

// ---------- 摄像头引脚（AI Thinker ESP32-CAM）----------
#define PWDN_GPIO_NUM  32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM   0
#define SIOD_GPIO_NUM  26
#define SIOC_GPIO_NUM  27
#define Y9_GPIO_NUM    35
#define Y8_GPIO_NUM    34
#define Y7_GPIO_NUM    39
#define Y6_GPIO_NUM    36
#define Y5_GPIO_NUM    21
#define Y4_GPIO_NUM    19
#define Y3_GPIO_NUM    18
#define Y2_GPIO_NUM     5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM  23
#define PCLK_GPIO_NUM  22

// ---------- 全局状态 ----------
float temperature = NAN;
float humidity = NAN;
String ipStr = "0.0.0.0";
String ledState = "init";
unsigned long lastSensorMs = 0;

// ---------- 摄像头初始化 ----------
bool initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 15;
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("摄像头初始化失败: 0x%x\n", err);
    return false;
  }
  sensor_t* s = esp_camera_sensor_get();
  if (s) {
    s->set_vflip(s, 1);
    s->set_hmirror(s, 1);
  }
  return true;
}

// ---------- 根据温湿度决定灯色 ----------
void updateLedState() {
  if (isnan(temperature) || isnan(humidity)) {
    ledState = "sensor_error";
    return;
  }
  if (temperature >= 30 || humidity >= 75) {
    ledState = "alert";
  } else if (temperature >= 26 || humidity <= 35) {
    ledState = "warning";
  } else {
    ledState = "comfort";
  }
}

// ---------- OLED 显示 ----------
void refreshOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print("ENV MONITOR");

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
  display.print(ledState);

  display.display();
}

// ---------- Web 页面 ----------
const char* INDEX_HTML = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>ESP32-CAM 环境监测</title>
  <style>
    body { font-family: sans-serif; margin: 24px; }
    h1 { font-size: 22px; }
    .card { border: 1px solid #ccc; border-radius: 8px; padding: 12px; max-width: 640px; }
    img { width: 100%; max-width: 640px; border-radius: 6px; }
    .v { font-size: 20px; font-weight: bold; }
  </style>
</head>
<body>
  <h1>ESP32-CAM 环境监测</h1>
  <div class="card">
    <div>温度 <span class="v" id="t">--</span> °C &nbsp; 湿度 <span class="v" id="h">--</span> %</div>
    <div>状态 <span id="s">--</span> &nbsp; IP <span id="ip">--</span></div>
  </div>
  <p><img id="cam" src="/snapshot" alt="camera"></p>
  <p><a href="/stream">打开 MJPEG 实时视频流（单独标签页）</a></p>
  <script>
    const cam = document.getElementById('cam');
    function refresh() {
      cam.src = '/snapshot?t=' + Date.now();
      fetch('/sensor').then(r => r.json()).then(d => {
        document.getElementById('t').textContent = d.temperature;
        document.getElementById('h').textContent = d.humidity;
        document.getElementById('s').textContent = d.state;
        document.getElementById('ip').textContent = d.ip;
      }).catch(() => {});
    }
    setInterval(refresh, 1500);
    refresh();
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
                ",\"state\":\"" + ledState + "\",\"ip\":\"" + ipStr + "\"}";
  server.send(200, "application/json", json);
}

void handleSnapshot() {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain", "Camera capture failed");
    return;
  }
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "image/jpeg", "");
  server.sendContent((const char*)fb->buf, fb->len);
  server.sendContent("");
  esp_camera_fb_return(fb);
}

void handleStream() {
  WiFiClient client = server.client();
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "multipart/x-mixed-replace; boundary=frame", "");
  while (client.connected()) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
      delay(50);
      continue;
    }
    char header[96];
    snprintf(header, sizeof(header),
             "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
             (unsigned int)fb->len);
    server.sendContent(header);
    server.sendContent((const char*)fb->buf, fb->len);
    server.sendContent("\r\n");
    esp_camera_fb_return(fb);
    yield();
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);

  // DHT22
  dht.begin();

  // OLED：软件 I2C
  i2cOLED.begin(OLED_SDA, OLED_SCL, 400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED 未找到，请检查接线和地址");
  } else {
    display.clearDisplay();
    display.display();
  }

  // 摄像头
  bool camOK = initCamera();
  Serial.println(camOK ? "摄像头就绪" : "摄像头不可用");

  // Wi-Fi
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
    ipStr = "no-wifi";
    Serial.println("Wi-Fi 连接失败，AP 模式未启用");
  }

  // Web 路由
  server.on("/", handleRoot);
  server.on("/sensor", handleSensor);
  server.on("/snapshot", handleSnapshot);
  server.on("/stream", handleStream);
  server.begin();
  Serial.println("Web 服务已启动");
}

void loop() {
  server.handleClient();

  unsigned long now = millis();

  if (now - lastSensorMs > 2000) {
    lastSensorMs = now;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t)) temperature = t;
    if (!isnan(h)) humidity = h;
    updateLedState();
    refreshOLED();
    Serial.printf("T=%.1fC H=%.1f%% STA=%s\n", temperature, humidity, ledState.c_str());
  }
}
