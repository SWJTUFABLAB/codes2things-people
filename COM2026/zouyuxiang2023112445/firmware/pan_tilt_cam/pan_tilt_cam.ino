/*
 * pan_tilt_cam —— 四合一固件（2026-11-24 合并 mic 推流 + OTA）：
 *
 * = cam_server   （画面 /capture /info，MJPEG 流端口 81）
 * + pan_tilt     （双舵机：串口命令 a/s/d/e/m/b/p/t + HTTP /servo）
 * + mic_i2s      （电平监测 1Hz 串口打印 + /info 可查）
 * + 语音推流     （自 pan_tilt_voice，TCP 8080：'AUD'+uint16len+512B s16le mono 16kHz PCM，
 *                  一帧 16ms；无客户端实时丢弃不积压——pc_console.py 直连此端口）
 * + ArduinoOTA   （WiFi 烧录，USB 从此仅救援/首次刷机用）
 *
 * LEDC 通道分配（为什么不能用 ledcAttach 自动分配）：
 *   相机 XCLK 占  LEDC_TIMER_0 + LEDC_CHANNEL_0（20MHz）
 *   S3 的 LEDC：8 通道 4 定时器，通道 i 绑定定时器 i/2
 *   → 舵机必须用 CHANNEL_2/CHANNEL_3（映射 TIMER_1，50Hz/14bit 与相机无交集）
 *     若自动分配落到 CH1（同绑 TIMER_0），摄像头初始化直接失败 / 舵机一动画面消失
 *
 * I2S：S3 有 I2S0/I2S1 两个外设，相机不用 I2S，麦克风独占无冲突；
 *     引脚 14/21/38 避开相机 GPIO 4~18 ✓；I2S 实例只在 micTask 里碰（单任务独占）
 *
 * 任务分工：
 *   核 0：cam_stream（MJPEG）+ aud_net（音频推流）+ WiFi/OTA
 *   核 1：micTask（采集→电平+环形缓冲）+ loop（舵机/HTTP server）
 *
 * 接口：
 *   http://<IP>/            实时画面说明页
 *   http://<IP>/capture     抓拍单帧 JPEG
 *   http://<IP>/info        设备信息（舵机角度/麦克风电平+推流统计/电池电压）
 *   http://<IP>/battery     电池电压 JSON
 *   http://<IP>/servo       舵机控制（cmd=sweep|stop|center 或 p=&t=）
 *   http://<IP>:81/stream   MJPEG 画面流
 *   tcp://<IP>:8080         PCM 音频推流（pc_console.py / pc_recv.py 消费）
 *   串口 115200 命令：
 *     a        自动扫描（pan 30~150 / tilt 60~120 往复）
 *     s        停止回中位      d  断电（ledcDetach）    e  重新上电
 *     p<deg>   设 pan 角度     t<deg> 设 tilt 角度     m  三点电流测试
 *     b        读电池电压      v  暂停/恢复音频推流     i  推流状态
 *
 * OTA 烧录（USB 拔掉、纯电池下也能升级固件）：
 *   arduino-cli upload -p 192.168.38.2 --fqbn 'esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB,CDCOnBoot=default,PSRAM=opi' pan_tilt_cam
 *   USB 仅在变砖救援/首次刷机时使用
 *
 * 供电：板子 5V 引脚或 USB-C（注意两者直通无防倒灌二极管，勿双高电压源）；
 *      舵机走 5V 母线（电池升压），与 ESP32 共地；信号 3.3V 直驱
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESP_I2S.h>
#include <ArduinoOTA.h>
#include "esp_camera.h"

// ==================== 音频推流共享状态（servoCmd 也引用，须前置声明） ====================
static const int MIC_FRAMES = 256;
static const int PCM_BYTES = MIC_FRAMES * 2;   // mono 16bit = 512 字节/帧（16ms）
static const uint16_t AUDIO_PORT = 8080;
static const int RB_SLOTS = 16;

static int16_t rb[RB_SLOTS][MIC_FRAMES];
static volatile int rbHead = 0, rbTail = 0;    // head=写指针 tail=读指针
static portMUX_TYPE rbMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool streaming = true;
static volatile uint32_t framesSent = 0, framesDropped = 0;

// ==================== 舵机部分（自 pan_tilt） ====================
static const int PIN_PAN = 40;
static const int PIN_TILT = 41;

static const float PAN_MIN = 30, PAN_MAX = 150;
static const float TILT_MIN = 60, TILT_MAX = 120;

static const uint32_t SERVO_FREQ = 50;
// S3 的 LEDC 硬件计数器上限 14bit（老 ESP32 是 20bit）——50Hz@16bit 超出硬件能力，
// ledcAttachChannel 会静默失败（返回 false）→ 完全无 PWM 输出（2026-11-10 实测确认：
// 万用表量 GPIO40 对 GND 读数仅 0.2V 且缓慢下降 = 引脚从未被驱动）。
static const uint32_t SERVO_RES = 14;    // 14bit：满量程 16383 对应 20ms 周期
// 相机占 CH0/TIMER0；舵机固定 CH2/CH3（同绑 TIMER1，配置一致无冲突）
static const uint8_t CH_PAN = 2, CH_TILT = 3;

bool powered = true;
bool sweeping = false;
unsigned long t0 = 0;
float pan = 90, tilt = 90;

int dutyOf(float deg) {
  int us = 500 + (int)(constrain(deg, 0.0f, 180.0f) / 180.0f * 2000.0f);
  return (long)us * 16383 / 20000;       // 14bit 满量程 16383
}

void writeServos() {
  ledcWrite(PIN_PAN, dutyOf(constrain(pan, PAN_MIN, PAN_MAX)));
  ledcWrite(PIN_TILT, dutyOf(constrain(tilt, TILT_MIN, TILT_MAX)));
}

void setPan(float d)  { pan = constrain(d, PAN_MIN, PAN_MAX);  writeServos();
                        Serial.printf("[pan] %.1f\n", pan); }
void setTilt(float d) { tilt = constrain(d, TILT_MIN, TILT_MAX); writeServos();
                        Serial.printf("[tilt] %.1f\n", tilt); }

void powerOn() {
  // core 3.x 对已绑定引脚重复 ledcAttachChannel 会返回 false（2026-11-22 实测：
  // 's' 停止回中走 powerOn 触发 !! attach FAILED）——先解绑旧绑定，未绑定时 detach 无害
  ledcDetach(PIN_PAN);
  ledcDetach(PIN_TILT);
  bool ok1 = ledcAttachChannel(PIN_PAN, SERVO_FREQ, SERVO_RES, CH_PAN);
  bool ok2 = ledcAttachChannel(PIN_TILT, SERVO_FREQ, SERVO_RES, CH_TILT);
  if (!ok1 || !ok2) {
    Serial.printf("!! ledc attach FAILED pan=%d tilt=%d (check freq/res combo)\n", ok1, ok2);
  }
  pan = 90; tilt = 90;
  writeServos();
  powered = true; sweeping = false;
  Serial.println("servos ON, center 90/90");
}

void powerOff() {
  ledcDetach(PIN_PAN);
  ledcDetach(PIN_TILT);
  powered = false; sweeping = false;
  Serial.println("servos OFF (detach, move by hand)");
}

// ---- 复位原因（2026-11-25 排障：舵机动作打挂 WiFi 栈，需区分 brownout 与软件挂死）----
// 串口只在复位瞬间可见，OTA-only 场景靠 /info 回读。BROWNOUT = 供电跌落实锤。
static const char *rstName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "POWERON";
    case ESP_RST_SW:        return "SW";
    case ESP_RST_PANIC:     return "PANIC";
    case ESP_RST_INT_WDT:   return "INT_WDT";
    case ESP_RST_TASK_WDT:  return "TASK_WDT";
    case ESP_RST_WDT:       return "WDT";
    case ESP_RST_BROWNOUT:  return "BROWNOUT(supply-dip)";
    case ESP_RST_USB:       return "USB";
    case ESP_RST_JTAG:      return "JTAG";
    default:                return "OTHER";
  }
}

// ---- HTTP 舵机命令账本：handler 只记账立即回 200，loop() 统一执行 ----
// 2026-11-25：无退耦电容时舵机动作会打挂 WiFi 栈（HTTP 200 后板子挂死）。
// 把 writeServos 挪出 HTTP 回调路径：① 缩小挂死窗口；② 挂死时能区分
// "处理请求时挂"与"动舵机时挂"；③ 动作前后打 heap/RSSI 留现场。
// WebServer.handleClient 在 loop() 同一任务上下文，handler 与 loop 无并发，struct 无需加锁。
struct PendServo {
  bool has = false;
  bool dpOn = false, dtOn = false, apOn = false, atOn = false;
  float dp = 0, dt = 0, ap = 0, at = 0;
};
static PendServo pendServo;

void applyServoChange() {
  if (!pendServo.has) return;
  if (!powered) powerOn();     // 懒上电（内部回中，增量从 90/90 起算，与旧语义一致）
  if (pendServo.dpOn) pan  = constrain(pan + pendServo.dp, PAN_MIN, PAN_MAX);
  if (pendServo.dtOn) tilt = constrain(tilt + pendServo.dt, TILT_MIN, TILT_MAX);
  if (pendServo.apOn) pan  = constrain(pendServo.ap,        PAN_MIN, PAN_MAX);
  if (pendServo.atOn) tilt = constrain(pendServo.at,        TILT_MIN, TILT_MAX);
  sweeping = false;
  Serial.printf("[servo] pre  heap=%u rssi=%d\n", (unsigned)ESP.getFreeHeap(), WiFi.RSSI());
  writeServos();
  Serial.printf("[servo] done pan=%.1f tilt=%.1f heap=%u rssi=%d\n",
                pan, tilt, (unsigned)ESP.getFreeHeap(), WiFi.RSSI());
  pendServo = PendServo();
}

// 三角波 0->1->0，周期 2*period 秒
float tri(float period, float t) {
  float ph = fmodf(t / period, 2.0f);
  return ph < 1.0f ? ph : 2.0f - ph;
}

// 三点电流测试：中位->pan两端->中位->tilt两端->中位，每点 1.5s
float seq[] = {90, PAN_MIN, 90, PAN_MAX, 90};
float tseq[] = {90, TILT_MIN, 90, TILT_MAX, 90};
int seqIdx = 0, seqPhase = 0;
unsigned long seqT = 0;
bool seqRunning = false;

void seqStep() {
  if (millis() - seqT < 1500) return;
  seqT = millis();
  if (seqIdx >= 5) { seqRunning = false; Serial.println("3-point test done"); return; }
  if (seqPhase == 0) { setPan(seq[seqIdx]); seqPhase = 1; }
  else               { setTilt(tseq[seqIdx]); seqPhase = 0; seqIdx++; }
}

void servoCmd(char c) {
  if (c == 'a') { if (!powered) powerOn(); sweeping = true; t0 = millis();
                  Serial.println("sweep ON"); }
  else if (c == 's') { sweeping = false;
                       if (powered) {          // 已带电时只回中，重复 attach 会被 core 3.x 拒绝
                         pan = 90; tilt = 90; writeServos();
                         Serial.println("sweep OFF, center 90/90");
                       } else powerOn(); }
  else if (c == 'd') powerOff();
  else if (c == 'e') powerOn();
  else if (c == 'm') { if (!powered) powerOn();
                       sweeping = false; seqIdx = 0; seqPhase = 0;
                       seqT = millis(); seqRunning = true;
                       Serial.println("3-point current test: center-pan-tilt-center"); }
  else if (c == 'b') { Serial.printf("[bat] %.2f V\n", readVbat()); }
  else if (c == 'v') { streaming = !streaming;
                       Serial.printf("streaming %s\n", streaming ? "ON" : "OFF"); }
  else if (c == 'i') { Serial.printf("IP=%s audio: tcp=%u streaming=%s sent=%lu drop=%lu\n",
                                     WiFi.localIP().toString().c_str(), AUDIO_PORT,
                                     streaming ? "ON" : "OFF",
                                     (unsigned long)framesSent, (unsigned long)framesDropped); }
  else if (c == 'p' || c == 't') {
    float d = Serial.parseFloat();
    if (!powered) powerOn();
    if (c == 'p') setPan(d); else setTilt(d);
  }
}

// ==================== 麦克风 + 音频推流（自 mic_i2s + pan_tilt_voice） ====================
// 推流协议（TCP 8080）：每帧 5 字节头 + 512 字节 PCM
//   [ 'A' 'U' 'D' ][ uint16 len 小端 ][ int16le mono 16kHz PCM × 256 样本 ]
//   一帧 16ms；环形缓冲 16 帧 ≈ 256ms 余量，满则整帧丢弃（无客户端不积压）
// 注意：I2S 是 32bit stereo 读，取左声道（INMP441 L/R 接地）>>16 转 s16le；
//       旧 cam 版把 stereo 当 mono 算电平（n=got/4），统计口径与 voice 版不一致，此处统一
#define I2S_BCLK 14
#define I2S_WS 21
#define I2S_DIN 38
#define SAMPLE_RATE 16000

static I2SClass micI2S;
static WiFiServer audioServer(AUDIO_PORT);
static volatile float micRms = 0;      // micTask 独占 I2S，主线程只读
static volatile long micPeak = 0;
static volatile bool micOk = false;

static void micTask(void *param) {
  static int32_t buf[MIC_FRAMES * 2];  // stereo：每帧 256 对 × 2 个 32bit 字
  static int16_t tmp[MIC_FRAMES];      // 转换结果（临界区外准备）
  for (;;) {
    if (!micOk) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }
    size_t got = micI2S.readBytes((char *)buf, sizeof(buf));
    if (got == 0) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }

    int n = got / 8;                   // 样本对数（每对 = L+R 各 32bit）
    long peak = 0;
    double sum = 0;
    for (int i = 0; i < n; i++) {
      int32_t v = buf[i * 2] >> 8;     // INMP441 24bit 左对齐，右移 8 位还原（电平口径）
      tmp[i] = (int16_t)(buf[i * 2] >> 16);  // 高 16bit 带符号 → 推流格式 s16le
      long a = labs(v);
      if (a > peak) peak = a;
      sum += (double)v * (double)v;
    }

    // 写环形缓冲：满则整帧丢弃（无客户端时不积压）
    portENTER_CRITICAL(&rbMux);
    if (((rbHead + 1) % RB_SLOTS) != rbTail) {
      memcpy(rb[rbHead], tmp, PCM_BYTES);
      rbHead = (rbHead + 1) % RB_SLOTS;
    } else {
      framesDropped++;
    }
    portEXIT_CRITICAL(&rbMux);

    micPeak = peak;
    micRms = (float)sqrt(sum / (n > 0 ? n : 1));
    // 无 delay：I2S 阻塞读本身按 16ms/帧 节奏产出
  }
}

// 音频推流：环形缓冲 → TCP（核心 0，与画面流同核；voice 版已验证的参数）
static void netTask(void *param) {
  // 四合一里任务在 WiFi 之前创建（setup 顺序：相机→mic→WiFi），voice 版是
  // 先连 WiFi 再建任务——不等就 begin 会因 lwip 未初始化而崩溃
  // （2026-11-24 实测：assert failed: xQueueSemaphoreTake 崩溃循环）
  while (WiFi.status() != WL_CONNECTED) { vTaskDelay(pdMS_TO_TICKS(500)); }
  audioServer.begin();
  Serial.printf("audio TCP server on port %u\n", AUDIO_PORT);
  for (;;) {
    WiFiClient cli = audioServer.available();
    if (!cli) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }

    Serial.printf("audio client connected: %s\n", cli.remoteIP().toString().c_str());
    while (cli.connected()) {
      int16_t frame[MIC_FRAMES];
      bool have = false;

      portENTER_CRITICAL(&rbMux);
      if (rbTail != rbHead) {
        memcpy(frame, rb[rbTail], PCM_BYTES);
        rbTail = (rbTail + 1) % RB_SLOTS;
        have = true;
      }
      portEXIT_CRITICAL(&rbMux);

      if (!have) { vTaskDelay(1); continue; }  // 缓冲空（理论少见，mic 16ms/帧）
      if (!streaming) { vTaskDelay(1); continue; }  // 暂停：照常消费不发送（2026-11-25 补延时防空转）

      uint8_t hdr[5] = {'A', 'U', 'D'};
      uint16_t len = (uint16_t)PCM_BYTES;
      memcpy(hdr + 3, &len, 2);                // 小端（ESP32/x86 都是小端）
      cli.write(hdr, 5);
      cli.write((uint8_t *)frame, PCM_BYTES);
      framesSent++;
    }
    Serial.println("audio client disconnected");
  }
}

static bool micInit() {
  micI2S.setPins(I2S_BCLK, I2S_WS, -1, I2S_DIN);
  if (!micI2S.begin(I2S_MODE_STD, SAMPLE_RATE,
                    I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO)) {
    return false;
  }
  micOk = true;
  // micTask 核 1（栈 8192：2KB 读缓冲 + double 运算），netTask 核 0（与画面流同核，
  // voice 版已验证参数：优先级 2 > cam_stream 的 1，TCP 写入短暂抢占无碍画面）
  xTaskCreatePinnedToCore(micTask, "mic", 8192, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(netTask, "aud_net", 8192, NULL, 2, NULL, 0);
  return true;
}

// ==================== WiFi 部分（自 cam_server，三级回退） ====================
// 凭据不硬编码（2026-11-24 审查：防推库泄露）——首选 NVS（串口发
// `wifi <ssid> <password>` 配网一次即永久保存）；候选列表仅作后备，
// 需要时在此填自己的热点，切勿提交真实凭据
const char *CAND_SSID[] = {"YOUR_SSID_1", "YOUR_SSID_2"};
const char *CAND_PASS[] = {"YOUR_PASS_1", "YOUR_PASS_2"};
const int CAND_COUNT = 2;

Preferences prefs;

static bool tryConnect(const char *ssid, const char *pass) {
  if (!ssid || !ssid[0]) return false;
  Serial.printf("connect WiFi: %s ", ssid);
  WiFi.disconnect(true);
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

static void printScan() {
  Serial.println("scan WiFi ...");
  WiFi.disconnect(true);
  delay(300);
  int n = WiFi.scanNetworks();
  if (n <= 0) {
    Serial.println("  none found - check hotspot on / 2.4GHz");
    return;
  }
  for (int i = 0; i < n; i++) {
    Serial.printf("  %-24s ch %2d  %3d dBm\n",
                  WiFi.SSID(i).c_str(), WiFi.channel(i), WiFi.RSSI(i));
  }
}

static void serialConfigWiFi() {
  Serial.println("\nno known WiFi reachable.");
  printScan();
  Serial.println("send: wifi <ssid> <password>");
  String line;
  unsigned long lastScan = millis();
  while (true) {
    if (millis() - lastScan > 25000) { lastScan = millis(); printScan(); }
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
              Serial.printf("saved SSID=%s, restarting\n", ssid.c_str());
              delay(500);
              ESP.restart();
            }
          }
          Serial.println("bad format, ex: wifi zyx 12345678");
          line = "";
        }
      } else line += c;
    }
    delay(10);
  }
}

// ==================== 摄像头部分（自 cam_server） ====================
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

WebServer server(80);
WiFiServer streamServer(81);

static const char *sensorName(uint16_t pid) {
  switch (pid) {
    case 0x26:   return "OV2640";
    case 0x3660: return "OV3660";
    case 0x5640: return "OV5640";
    default:     return "unknown";
  }
}

static void streamTask(void *param) {
  for (;;) {
    WiFiClient client = streamServer.available();
    if (!client) { vTaskDelay(1); continue; }
    client.setNoDelay(true);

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
      if (!fb) { vTaskDelay(10); continue; }
      size_t len = fb->len;
      client.print("--frame\r\n");
      client.print("Content-Type: image/jpeg\r\n");
      client.printf("Content-Length: %u\r\n\r\n", (unsigned)len);
      size_t written = client.write(fb->buf, len);
      client.print("\r\n");
      esp_camera_fb_return(fb);
      if (written != len) break;
      vTaskDelay(20);
    }
    client.stop();
  }
}

static void handleRoot() {
  String ip = WiFi.localIP().toString();
  String html =
    "<!doctype html><meta charset=\"utf-8\"><title>ESP32-S3 pan/tilt cam</title>"
    "<body style=\"background:#111;color:#eee;font-family:sans-serif;text-align:center\">"
    "<h3>ESP32-S3 pan/tilt + camera</h3>"
    "<img src=\"http://" + ip + ":81/stream\" style=\"max-width:100%;border:1px solid #444\">"
    "<p><a href=\"/capture\" style=\"color:#6cf\">capture</a>"
    " · <a href=\"/info\" style=\"color:#6cf\">info</a></p>"
    "<p>servo cmd via serial: a sweep / s stop / d off / e on / m test / p&lt;deg&gt; / t&lt;deg&gt;</p>"
    "</body>";
  server.send(200, "text/html; charset=utf-8", html);
}

static void handleCapture() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.printf("capture FAILED: heap=%u maxblk=%u psram=%u\n",
                  (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap(),
                  (unsigned)ESP.getFreePsram());
    server.send(500, "text/plain; charset=utf-8", "capture failed");
    return;
  }
  WiFiClient client = server.client();
  client.print("HTTP/1.1 200 OK\r\n");
  client.print("Content-Type: image/jpeg\r\n");
  client.printf("Content-Length: %u\r\n", (unsigned)fb->len);
  client.print("Connection: close\r\n\r\n");
  client.write(fb->buf, fb->len);
  esp_camera_fb_return(fb);
  Serial.printf("capture: %u bytes\n", (unsigned)fb->len);
}

// ==================== 电池电压监测（H7-L3，方案 4.1/4.2） ====================
// GPIO1 = ADC1_CH0 是仅剩的可用 ADC 引脚（GPIO39~42 在 S3 上不是 ADC，勿改）；
// 100k/100k 1:1 分压：电池最高 4.2V → ADC 输入 2.1V，在 11dB 衰减量程内
static const int BAT_PIN = 1;

float readVbat() {
  // analogReadMilliVolts 用出厂 eFuse 校准（core 3.x），16 次平均压噪声
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) { sum += analogReadMilliVolts(BAT_PIN); delay(2); }
  return (sum / 16) * 2.0f / 1000.0f;    // ×2 = 1:1 分压还原电池电压，mV→V
}

static void handleBattery() {
  // diag=1：GPIO1 短暂启用内部上拉再读——分压支路断线时用于远程定位断点：
  //   上拉后 ≈3V（拉满）→ GPIO1 侧断线；0.5~0.7V（被 10k 下段分压）
  //   → B+ 到上端电阻段断线；均区别于悬空值 ~0.2V
  char buf[128];
  if (server.hasArg("diag") && server.arg("diag") == "1") {
    float v0 = readVbat();
    pinMode(BAT_PIN, INPUT_PULLUP);
    delay(5);
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) { sum += analogReadMilliVolts(BAT_PIN); delay(2); }
    float vpull = (sum / 16) / 1000.0f;
    pinMode(BAT_PIN, INPUT);                       // 恢复默认悬空输入
    snprintf(buf, sizeof(buf),
             "{\"vbat\": %.2f, \"diag_pullup\": %.2f}", v0, vpull);
  } else {
    float v = readVbat();
    // 单节锂电粗略线性映射（3.3V 截止 ~ 4.2V 满电），精确 SOC 曲线待标定
    int pct = constrain((int)((v - 3.3f) / (4.2f - 3.3f) * 100.0f), 0, 100);
    snprintf(buf, sizeof(buf), "{\"vbat\": %.2f, \"pct\": %d}", v, pct);
  }
  server.send(200, "application/json", buf);
}

// /servo HTTP 接口（主动感知方案第 7 节定案）：纯电池调试用——USB 一拔
// 升压板被倒灌压制的状态要重启，板子会复位，所以舵机命令不能依赖串口
static void handleServo() {
  if (server.hasArg("cmd")) {
    String c = server.arg("cmd");
    if (c == "sweep")      servoCmd('a');       // 只开扫视标志，写舵机仍在 loop()
    else if (c == "stop")  sweeping = false;    // 停止即止，不再顺手回中（避免 HTTP 回调写舵机）
    else if (c == "center") {                   // 回中走账本，loop() 的 applyServoChange 统一执行
      pendServo.ap = 90; pendServo.apOn = true;
      pendServo.at = 90; pendServo.atOn = true;
      pendServo.has = true; sweeping = false;
    }
    else { server.send(400, "text/plain; charset=utf-8", "bad cmd: sweep|stop|center"); return; }
  } else {
    if (server.hasArg("p")) { pendServo.ap = server.arg("p").toFloat(); pendServo.apOn = true; pendServo.has = true; }
    if (server.hasArg("t")) { pendServo.at = server.arg("t").toFloat(); pendServo.atOn = true; pendServo.has = true; }
    sweeping = false;
  }
  char b[80];
  snprintf(b, sizeof(b), "ok%s pan=%.1f tilt=%.1f %s", pendServo.has ? " (queued)" : "",
           pan, tilt, powered ? "ON" : "OFF");
  server.send(200, "text/plain; charset=utf-8", b);
}

// /voicecmd 语音动作词端点（2026-11-24 补齐审查报告 1.2-2 闭环断裂）：
// 与 pc_asr.py 的 ACTION_PATTERNS 参数对齐——dp/dt=增量(度)，ap/at=绝对(度)，
// cap=1 抓拍（返回 JPEG）。增量符号按 PC 端约定（向左 dp=-30）；实机转向
// 与预期相反时翻 ACTION_PATTERNS 的符号，固件只管 pan+=dp / tilt+=dt
static void handleVoiceCmd() {
  bool act = false;
  if (server.hasArg("dp")) { pendServo.dp = server.arg("dp").toFloat(); pendServo.dpOn = true; act = true; }
  if (server.hasArg("dt")) { pendServo.dt = server.arg("dt").toFloat(); pendServo.dtOn = true; act = true; }
  if (server.hasArg("ap")) { pendServo.ap = server.arg("ap").toFloat(); pendServo.apOn = true; act = true; }
  if (server.hasArg("at")) { pendServo.at = server.arg("at").toFloat(); pendServo.atOn = true; act = true; }
  if (act) pendServo.has = true;         // 打断扫视的语义在 applyServoChange 里保持
  if (server.hasArg("cap") && server.arg("cap") == "1") {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
      server.send(500, "text/plain; charset=utf-8", "cmd ok, capture failed");
      return;
    }
    server.send_P(200, "image/jpeg", (const char *)fb->buf, fb->len);
    esp_camera_fb_return(fb);
    return;
  }
  char b[64];
  snprintf(b, sizeof(b), "%s pan=%.1f tilt=%.1f", act ? "ok (queued)" : "no cmd", pan, tilt);
  server.send(200, "text/plain; charset=utf-8", b);
}

static void handleInfo() {
  sensor_t *s = esp_camera_sensor_get();
  char buf[384];
  snprintf(buf, sizeof(buf),
           "chip: %s rev %d\n"
           "CPU: %d MHz\n"
           "PSRAM: %u bytes (free %u)\n"
           "camera PID: 0x%04X (%s)\n"
           "free heap: %u bytes\n"
           "IP: %s\n"
           "servo: pan=%.1f tilt=%.1f %s\n"
           "reset: %s (%d)\n",
           ESP.getChipModel(), ESP.getChipRevision(),
           ESP.getCpuFreqMHz(),
           ESP.getPsramSize(), ESP.getFreePsram(),
           s ? s->id.PID : 0, s ? sensorName(s->id.PID) : "none",
           ESP.getFreeHeap(),
           WiFi.localIP().toString().c_str(),
           pan, tilt, powered ? "ON" : "OFF",
           rstName(esp_reset_reason()), esp_reset_reason());
  if (micOk) {
    char mb[96];
    snprintf(mb, sizeof(mb), "mic: rms=%.0f peak=%ld sent=%lu drop=%lu\n",
             micRms, micPeak, (unsigned long)framesSent, (unsigned long)framesDropped);
    strncat(buf, mb, sizeof(buf) - strlen(buf) - 1);
  }
  char bb[32];
  snprintf(bb, sizeof(bb), "battery: %.2f V\n", readVbat());
  strncat(buf, bb, sizeof(buf) - strlen(buf) - 1);
  server.send(200, "text/plain; charset=utf-8", buf);
}

// ==================== setup / loop ====================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("===== pan_tilt_cam: servos + camera =====");
  Serial.printf("reset reason: %s (%d)\n", rstName(esp_reset_reason()), esp_reset_reason());
  Serial.println("servo: pan=GPIO40 tilt=GPIO41 lim pan30-150 tilt60-120 (LEDC CH2/CH3)");
  Serial.println("cmd: a=sweep s=stop d=off e=on p<deg> t<deg> m=current-test b=vbat v=stream i=audio");

  analogReadResolution(12);
  analogSetPinAttenuation(BAT_PIN, ADC_11db);   // GPIO1 电池分压采样

  powerOn();   // 舵机先上电回中位——装摆臂/舵盘前先看中位在哪

  // ---- 摄像头初始化 ----
  camera_config_t cfg = {};
  cfg.pin_pwdn     = PWDN_GPIO_NUM;
  cfg.pin_reset    = RESET_GPIO_NUM;
  cfg.pin_xclk     = XCLK_GPIO_NUM;
  cfg.pin_sccb_sda = SIOD_GPIO_NUM;
  cfg.pin_sccb_scl = SIOC_GPIO_NUM;
  cfg.pin_d7 = Y9_GPIO_NUM;  cfg.pin_d6 = Y8_GPIO_NUM;
  cfg.pin_d5 = Y7_GPIO_NUM;  cfg.pin_d4 = Y6_GPIO_NUM;
  cfg.pin_d3 = Y5_GPIO_NUM;  cfg.pin_d2 = Y4_GPIO_NUM;
  cfg.pin_d1 = Y3_GPIO_NUM;  cfg.pin_d0 = Y2_GPIO_NUM;  // 2026-11-10 补：合并时漏抄此行，
                                                        // DVP 数据总线缺 2 根 → 帧流全断
  cfg.pin_vsync = VSYNC_GPIO_NUM;
  cfg.pin_href  = HREF_GPIO_NUM;
  cfg.pin_pclk  = PCLK_GPIO_NUM;
  cfg.xclk_freq_hz     = 20000000;
  cfg.ledc_timer       = LEDC_TIMER_0;    // 相机专用；舵机在 TIMER1（CH2/CH3）
  cfg.ledc_channel     = LEDC_CHANNEL_0;
  cfg.pixel_format     = PIXFORMAT_JPEG;
  // 隔离版2（2026-11-10）：配置与 cam_server 完全一致（VGA+PSRAM，S3 的 LCD_CAM
  // EDMA 只能访问 PSRAM，DRAM fb 在 S3 上传输不动——诊断版失败原因之一）。
  // 本版 = cam_server + 舵机LEDC - mic：通 → 凶手 mic；黑 → 凶手舵机 LEDC。
  cfg.frame_size       = FRAMESIZE_VGA;
  cfg.jpeg_quality     = 10;
  cfg.fb_count         = 2;
  cfg.grab_mode        = CAMERA_GRAB_LATEST;
  cfg.sccb_i2c_port    = 0;
  cfg.jpeg_buffer_size = 0;
  cfg.fb_location      = CAMERA_FB_IN_PSRAM;

  esp_err_t err = esp_camera_init(&cfg);
  if (err != ESP_OK) {
    Serial.printf("camera init FAILED 0x%x (check PSRAM=OPI / FPC cable)\n", err);
    while (true) delay(1000);
  }

  // ---- 麦克风（相机起来后再开，失败不挡流程；隔离测试已证明 mic/LEDC 无辜）----
  if (micInit()) {
    Serial.println("mic OK: 16kHz/32bit/stereo, pins BCLK=14 WS=21 DIN=38");
  } else {
    Serial.println("mic INIT FAILED (check wiring 14/21/38, L/R->GND) - continuing without mic");
  }
  sensor_t *s = esp_camera_sensor_get();
  Serial.printf("camera OK: PID=0x%04X (%s)\n", s->id.PID, sensorName(s->id.PID));
  // 本板不需要 set_vflip（安装方向与官方相反，加了反而颠倒）

  // ---- WiFi ----
  bool connected = false;
  prefs.begin("wifi", true);
  String savedSsid = prefs.getString("ssid", "");
  String savedPass = prefs.getString("pass", "");
  prefs.end();
  if (savedSsid.length()) connected = tryConnect(savedSsid.c_str(), savedPass.c_str());
  for (int i = 0; i < CAND_COUNT && !connected; i++) {
    connected = tryConnect(CAND_SSID[i], CAND_PASS[i]);
  }
  if (!connected) serialConfigWiFi();
  Serial.print("WiFi OK, IP: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/capture", handleCapture);
  server.on("/info", handleInfo);
  server.on("/battery", handleBattery);
  server.on("/servo", handleServo);
  server.on("/voicecmd", handleVoiceCmd);
  server.begin();

  streamServer.begin();
  streamServer.setNoDelay(true);
  xTaskCreatePinnedToCore(streamTask, "cam_stream", 4096, NULL, 1, NULL, 0);

  Serial.println("HTTP up:");
  Serial.print("  page    http://"); Serial.println(WiFi.localIP());
  Serial.print("  capture http://"); Serial.print(WiFi.localIP()); Serial.println("/capture");
  Serial.print("  stream  http://"); Serial.print(WiFi.localIP()); Serial.println(":81/stream");
  Serial.print("  audio   tcp://"); Serial.print(WiFi.localIP()); Serial.println(":8080");

  // ---- OTA（WiFi 烧录，USB 从此仅救援/首次刷机） ----
  ArduinoOTA.setHostname("pan-tilt-cam");
  ArduinoOTA.begin();
  Serial.print("  OTA     arduino-cli upload -p ");
  Serial.print(WiFi.localIP());
  Serial.println(" --fqbn <esp32s3-8M> pan_tilt_cam");
}

void loop() {
  ArduinoOTA.handle();   // WiFi 烧录请求
  server.handleClient();
  applyServoChange();    // HTTP 记账的舵机动作在此执行（200 已先行返回）

  if (sweeping && powered) {
    float t = (millis() - t0) / 1000.0f;
    pan  = PAN_MIN  + (PAN_MAX  - PAN_MIN)  * tri(8.0f,  t);
    tilt = TILT_MIN + (TILT_MAX - TILT_MIN) * tri(16.0f, t);
    writeServos();
  }
  if (seqRunning) seqStep();

  if (Serial.available()) servoCmd(Serial.read());

  // 麦克风电平每秒一行（1Hz 不刷屏；说话时 rms 明显变大 = 麦克风正常）
  static unsigned long lastMicPrint = 0;
  if (micOk && millis() - lastMicPrint >= 1000) {
    lastMicPrint = millis();
    Serial.printf("mic peak %8ld  rms %8.0f\n", micPeak, (double)micRms);
  }

  delay(2);
}
