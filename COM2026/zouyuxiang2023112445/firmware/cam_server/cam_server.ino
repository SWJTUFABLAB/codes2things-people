/*
 * cam_server —— ESP32-S3 摄像头出图（H1）+ 抓拍回传（H2 的基础）
 *
 * 接口：
 *   http://<IP>/            说明页，内嵌实时画面
 *   http://<IP>/capture     抓拍单帧 JPEG（电脑端程序从这里取图）
 *   http://<IP>/info        设备与摄像头信息
 *   http://<IP>:81/stream   MJPEG 流本体
 *
 * 为什么画面要单独走 81 端口？
 *   WebServer 是单线程的，而 MJPEG 流是一个"永远不结束"的请求。
 *   只要有浏览器连着画面，loop() 就卡在流式发送里出不来，
 *   /capture 和 /info 就再也得不到响应（表现：ping 能通、TCP 能连上，但请求超时）。
 *   把流放进独立任务 + 独立端口，看画面和抓拍才能同时进行。
 *
 * 烧录前要改两处：
 *   1. WiFi：先试 NVS 里保存的，再试 CAND_SSID 候选列表；都连不上会在串口等你发
 *      一行  wifi <名称> <密码>  自动保存并重启。必须 2.4GHz（ESP32 不支持 5G）
 *   2. Tools -> Partition Scheme 选 "16M Flash (3MB APP/9.9MB FATFS)"
 *      （默认 1.2MB APP，HTTP 服务 + 摄像头驱动可能装不下）
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "esp_camera.h"

// ==================== WiFi 配置 ====================
// 2026-10-24：热点改名后旧固件连不上，每次改名都要重烧太麻烦，改成三级回退：
//   ① NVS 里保存过的（串口 wifi 命令写入，优先）
//   ② 下面的候选列表
//   ③ 都失败 → 进入串口配置模式，发一行  wifi <名称> <密码>  即保存并重启生效
// 注意：ESP32 只支持 2.4GHz，校园网 802.1X 认证连不上
const char *CAND_SSID[] = {"YOUR_SSID_1", "YOUR_SSID_2"};   // 2026-11-24 审查：凭据不硬编码，首选 NVS（串口 wifi 配网），切勿提交真实凭据
const char *CAND_PASS[] = {"YOUR_PASS_1", "YOUR_PASS_2"};
const int CAND_COUNT = 2;

Preferences prefs;

static bool tryConnect(const char *ssid, const char *pass) {
  if (!ssid || !ssid[0]) return false;
  Serial.printf("连接 WiFi：%s ", ssid);
  WiFi.disconnect(true);   // 清掉上一次的连接状态，否则会报 sta is connecting
  delay(200);
  WiFi.begin(ssid, pass);
  WiFi.setSleep(false);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  return WiFi.status() == WL_CONNECTED;
}

// 扫描并打印周边 WiFi，连不上时用来自查：ESP32 只能连 2.4GHz（信道 1~13）
static void printScan() {
  Serial.println("扫描周边 WiFi ...");
  // 必须先断开：STA 还停在 connecting 状态时扫不出来（只会返回 0 个），
  // 会让人误判成"热点没开"。踩过一次。
  WiFi.disconnect(true);
  delay(300);
  int n = WiFi.scanNetworks();
  if (n <= 0) {
    Serial.println("  一个都没扫到 —— 检查热点是否开启、是否离得太远");
    return;
  }
  for (int i = 0; i < n; i++) {
    Serial.printf("  %-24s 信道 %2d  RSSI %3d dBm  %s\n",
                  WiFi.SSID(i).c_str(), WiFi.channel(i), WiFi.RSSI(i),
                  WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "开放" : "加密");
  }
  Serial.println("  信道 1~13 = 2.4GHz（ESP32 只能连这个）");
  Serial.println("  列表里看不到你的热点 → 它很可能是 5GHz，去手机热点设置里改成 2.4GHz");
}

// 串口配置模式：读一行 "wifi 名称 密码" 存进 NVS 后重启
static void serialConfigWiFi() {
  Serial.println("\n所有已知 WiFi 都连不上。");
  printScan();
  Serial.println("请在串口发送：wifi <名称> <密码>   （例：wifi zyx 12345678）");
  String line;
  unsigned long lastScan = millis();
  while (true) {
    // 每 25 秒重扫一次：你把热点改好或打开后，不用重启板子就能看到它出现
    if (millis() - lastScan > 25000) {
      lastScan = millis();
      printScan();
    }
    while (Serial.available()) {
      char c = Serial.read();
      if (c == '\n' || c == '\r') {
        if (line.length()) {
          line.trim();
          if (line.startsWith("wifi ")) {
            String rest = line.substring(5);
            rest.trim();
            int sp = rest.indexOf(' ');
            if (sp > 0) {
              String ssid = rest.substring(0, sp);
              String pass = rest.substring(sp + 1);
              pass.trim();
              prefs.begin("wifi", false);
              prefs.putString("ssid", ssid);
              prefs.putString("pass", pass);
              prefs.end();
              Serial.printf("已保存 SSID=%s，重启后生效\n", ssid.c_str());
              delay(500);
              ESP.restart();
            }
          }
          Serial.println("格式不对，示例：wifi zyx 12345678");
          line = "";
        }
      } else {
        line += c;
      }
    }
    delay(10);
  }
}
// ==================================================

// 摄像头引脚：由 firmware/cam_scan 实测确认为 CAMERA_MODEL_ESP32S3_EYE
#define PWDN_GPIO_NUM   -1
#define RESET_GPIO_NUM  -1
#define XCLK_GPIO_NUM   15
#define SIOD_GPIO_NUM    4
#define SIOC_GPIO_NUM    5
#define Y9_GPIO_NUM     16
#define Y8_GPIO_NUM     17
#define Y7_GPIO_NUM     18
#define Y6_GPIO_NUM     12
#define Y5_GPIO_NUM     10
#define Y4_GPIO_NUM      8
#define Y3_GPIO_NUM      9
#define Y2_GPIO_NUM     11
#define VSYNC_GPIO_NUM   6
#define HREF_GPIO_NUM    7
#define PCLK_GPIO_NUM   13

WebServer server(80);        // 控制接口：/capture、/info
WiFiServer streamServer(81); // 画面流：独立端口，跑在独立任务里

static const char *sensorName(uint16_t pid) {
  switch (pid) {
    case 0x26:   return "OV2640";
    case 0x3660: return "OV3660";
    case 0x5640: return "OV5640";
    default:     return "未知型号";
  }
}

// ---------------------- 画面流（独立任务） ----------------------
static void streamTask(void *param) {
  for (;;) {
    WiFiClient client = streamServer.available();
    if (!client) {
      vTaskDelay(1);
      continue;
    }
    client.setNoDelay(true);

    // 丢掉 HTTP 请求头（浏览器会立刻发来，等一小会儿即可）
    unsigned long t0 = millis();
    while (millis() - t0 < 300) {
      while (client.available()) client.read();
      vTaskDelay(1);
    }

    client.print("HTTP/1.1 200 OK\r\n");
    client.print("Content-Type: multipart/x-mixed-replace; boundary=frame\r\n");
    client.print("\r\n");

    while (client.connected()) {
      camera_fb_t *fb = esp_camera_fb_get();
      if (!fb) {
        vTaskDelay(10);
        continue;
      }
      size_t len = fb->len;
      client.print("--frame\r\n");
      client.print("Content-Type: image/jpeg\r\n");
      client.printf("Content-Length: %u\r\n\r\n", (unsigned)len);
      size_t written = client.write(fb->buf, len);
      client.print("\r\n");
      esp_camera_fb_return(fb);

      // 写不完整说明客户端已经断了，必须跳出，否则会一直空转
      if (written != len) break;

      vTaskDelay(20);
    }
    client.stop();
  }
}

// ---------------------- 首页 ----------------------
static void handleRoot() {
  String ip = WiFi.localIP().toString();
  String html =
    "<!doctype html><meta charset=\"utf-8\"><title>ESP32-S3 摄像头</title>"
    "<body style=\"background:#111;color:#eee;font-family:sans-serif;text-align:center\">"
    "<h3>ESP32-S3 实时画面</h3>"
    "<img src=\"http://" + ip + ":81/stream\" style=\"max-width:100%;border:1px solid #444\">"
    "<p>画面走 81 端口，抓拍走 80 端口，两者互不阻塞。</p>"
    "<p><a href=\"/capture\" style=\"color:#6cf\">抓拍一张</a>"
    " · <a href=\"/info\" style=\"color:#6cf\">设备信息</a></p>"
    "</body>";
  server.send(200, "text/html; charset=utf-8", html);
}

// ---------------------- 单帧抓拍 ----------------------
// 电脑端（Python）就是从这个接口取图的，H2 直接用
static void handleCapture() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain; charset=utf-8", "抓拍失败：取不到帧");
    return;
  }
  WiFiClient client = server.client();
  client.print("HTTP/1.1 200 OK\r\n");
  client.print("Content-Type: image/jpeg\r\n");
  client.printf("Content-Length: %u\r\n", (unsigned)fb->len);
  client.print("Connection: close\r\n\r\n");
  client.write(fb->buf, fb->len);
  esp_camera_fb_return(fb);
  Serial.printf("抓拍一帧：%u 字节\n", (unsigned)fb->len);
}

// ---------------------- 设备信息 ----------------------
static void handleInfo() {
  sensor_t *s = esp_camera_sensor_get();
  char buf[256];
  snprintf(buf, sizeof(buf),
           "芯片: %s rev %d\n"
           "CPU: %d MHz\n"
           "Flash: %u 字节\n"
           "PSRAM: %u 字节（剩余 %u）\n"
           "摄像头 PID: 0x%04X (%s)\n"
           "分辨率: %dx%d\n"
           "剩余堆: %u 字节\n"
           "IP: %s\n",
           ESP.getChipModel(), ESP.getChipRevision(), ESP.getCpuFreqMHz(),
           ESP.getFlashChipSize(), ESP.getPsramSize(), ESP.getFreePsram(),
           s ? s->id.PID : 0, s ? sensorName(s->id.PID) : "无",
           640, 480, ESP.getFreeHeap(),
           WiFi.localIP().toString().c_str());
  server.send(200, "text/plain; charset=utf-8", buf);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("========== ESP32-S3 摄像头服务器 ==========");

  // ---- 摄像头初始化 ----
  camera_config_t cfg = {};  // 必须清零
  cfg.pin_pwdn     = PWDN_GPIO_NUM;
  cfg.pin_reset    = RESET_GPIO_NUM;
  cfg.pin_xclk     = XCLK_GPIO_NUM;
  cfg.pin_sccb_sda = SIOD_GPIO_NUM;
  cfg.pin_sccb_scl = SIOC_GPIO_NUM;
  cfg.pin_d7 = Y9_GPIO_NUM;  cfg.pin_d6 = Y8_GPIO_NUM;
  cfg.pin_d5 = Y7_GPIO_NUM;  cfg.pin_d4 = Y6_GPIO_NUM;
  cfg.pin_d3 = Y5_GPIO_NUM;  cfg.pin_d2 = Y4_GPIO_NUM;
  cfg.pin_d1 = Y3_GPIO_NUM;  cfg.pin_d0 = Y2_GPIO_NUM;
  cfg.pin_vsync = VSYNC_GPIO_NUM;
  cfg.pin_href  = HREF_GPIO_NUM;
  cfg.pin_pclk  = PCLK_GPIO_NUM;

  cfg.xclk_freq_hz     = 20000000;
  cfg.ledc_timer       = LEDC_TIMER_0;
  cfg.ledc_channel     = LEDC_CHANNEL_0;
  cfg.pixel_format     = PIXFORMAT_JPEG;
  cfg.frame_size       = FRAMESIZE_VGA;   // 640x480，够人脸检测用
  cfg.jpeg_quality     = 10;
  cfg.fb_count         = 2;
  cfg.grab_mode        = CAMERA_GRAB_LATEST;
  cfg.sccb_i2c_port    = 0;
  cfg.jpeg_buffer_size = 0;
  cfg.fb_location      = psramFound() ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;

  esp_err_t err = esp_camera_init(&cfg);
  if (err != ESP_OK) {
    Serial.printf("摄像头初始化失败，错误码 0x%x，停机。\n", err);
    Serial.println("检查：Tools -> PSRAM 是否 OPI PSRAM；排线是否插好。");
    while (true) delay(1000);
  }

  sensor_t *s = esp_camera_sensor_get();
  Serial.printf("摄像头就绪：PID=0x%04X (%s)\n", s->id.PID, sensorName(s->id.PID));
  // 本板不需要垂直翻转。官方 ESP32S3_EYE 配置里有 s->set_vflip(s, 1)，
  // 但这块板的摄像头安装方向和官方相反，加上那行画面反而上下颠倒。保持注释。
  // s->set_vflip(s, 1);

  // ---- 连 WiFi（NVS 保存的 → 候选列表 → 串口配置）----
  bool connected = false;
  prefs.begin("wifi", true);
  String savedSsid = prefs.getString("ssid", "");
  String savedPass = prefs.getString("pass", "");
  prefs.end();
  if (savedSsid.length()) {
    connected = tryConnect(savedSsid.c_str(), savedPass.c_str());
  }
  for (int i = 0; i < CAND_COUNT && !connected; i++) {
    connected = tryConnect(CAND_SSID[i], CAND_PASS[i]);
  }
  if (!connected) {
    serialConfigWiFi();  // 内部不会返回，配好后会重启
  }
  Serial.print("WiFi 已连接，本板 IP：");
  Serial.println(WiFi.localIP());

  // ---- 启动 HTTP ----
  server.on("/", handleRoot);
  server.on("/capture", handleCapture);
  server.on("/info", handleInfo);
  server.begin();

  streamServer.begin();
  streamServer.setNoDelay(true);
  // 画面流放到独立任务（核心 0），避免阻塞 80 端口的 /capture 和 /info
  xTaskCreatePinnedToCore(streamTask, "cam_stream", 4096, NULL, 1, NULL, 0);

  Serial.println("HTTP 服务已启动：");
  Serial.print("  首页/说明  http://");
  Serial.println(WiFi.localIP());
  Serial.print("  抓拍       http://");
  Serial.print(WiFi.localIP());
  Serial.println("/capture");
  Serial.print("  画面流     http://");
  Serial.print(WiFi.localIP());
  Serial.println(":81/stream");
}

void loop() {
  server.handleClient();
  delay(1);
}
