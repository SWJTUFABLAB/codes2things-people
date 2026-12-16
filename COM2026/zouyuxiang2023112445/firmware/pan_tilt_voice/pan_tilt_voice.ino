/*
 * pan_tilt_voice —— 语音链路第一步：INMP441 → 16kHz/16bit/mono PCM → TCP 推流
 * （2026-11-20 电脑端预写，实验室烧录验证）
 *
 * 目的：跑通"声音到 PC"的最小链路。S3 只管推流，VAD / ASR / LLM 全在 PC 端。
 *       与三合一固件 (pan_tilt_cam) 完全独立互不影响；验证通过后语音功能
 *       再合并回三合一（合并时逐行 diff——台账教训）。
 *
 * 推流协议（TCP 端口 8080，PC 端用 pc_recv.py 连接）：
 *   每帧 5 字节头 + 512 字节 PCM：
 *     [ 'A' 'U' 'D' ][ uint16 len 小端 ][ int16le mono 16kHz PCM × 256 样本 ]
 *   一帧 = 16ms 音频；无客户端时音频实时丢弃（不积压不断流）
 *
 * 数据流（双核分工，与三合一同策略）：
 *   micTask(核心1)：I2S 32bit stereo 读 → 左声道 >>16 转 int16 → 环形缓冲(16帧=256ms)
 *   netTask(核心0)：TCP accept → 循环取帧推流
 *
 * 串口 115200 命令：
 *   i    打印 IP / 推流统计 / 麦克风电平
 *   v    暂停 / 恢复推流（暂停时照常消费缓冲，只是不发送）
 *   wifi <ssid> <pass>   配网（同三合一，存 NVS 重启生效）
 *   每秒自动打印一行 rms/peak/统计（说话时 rms 明显变大 = 采集正常）
 *
 * 烧录：ESP32S3 Dev Module / USB CDC On Boot: Disabled /
 *       Partition: 16M Flash (3MB APP/9.9MB FATFS)
 * 依赖：仅 Arduino-ESP32 核心自带库（ESP_I2S/WiFi/Preferences），无第三方库
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <Preferences.h>
#include <ESP_I2S.h>

// ==================== 参数 ====================
#define I2S_BCLK    14
#define I2S_WS      21
#define I2S_DIN     38
#define SAMPLE_RATE 16000

static const int FRAMES = 256;              // I2S 每次读的样本对（stereo 32bit）
static const int PCM_BYTES = FRAMES * 2;    // 转 mono 16bit 后 = 512 字节/帧（16ms）
static const uint16_t SERVER_PORT = 8080;
static const int RB_SLOTS = 16;             // 环形缓冲 16 帧 ≈ 256ms 余量

// ==================== 共享状态 ====================
static int16_t rb[RB_SLOTS][FRAMES];
static volatile int rbHead = 0, rbTail = 0; // head=写指针 tail=读指针
static portMUX_TYPE rbMux = portMUX_INITIALIZER_UNLOCKED;

static I2SClass micI2S;
static volatile float micRms = 0;           // micTask 独占 I2S，主线程只读
static volatile long micPeak = 0;
static volatile bool micOk = false;
static volatile bool streaming = true;
static volatile uint32_t framesSent = 0, framesDropped = 0;

static WiFiServer server(SERVER_PORT);

// ==================== 麦克风：采集 → 环形缓冲（核心 1） ====================
static void micTask(void *param) {
  static int32_t buf[FRAMES * 2];           // stereo：每样本对 2 个 32bit 字
  static int16_t tmp[FRAMES];               // 转换结果（临界区外准备）
  for (;;) {
    if (!micOk) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }
    size_t got = micI2S.readBytes((char *)buf, sizeof(buf));
    if (got == 0) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }

    int n = got / 8;                        // 样本对数（每对 = L+R 各 32bit）
    long peak = 0;
    double sum = 0;
    for (int i = 0; i < n; i++) {
      int32_t v = buf[i * 2] >> 8;          // 左声道 24bit（INMP441 L/R 引脚接地=左声道有效）
      tmp[i] = (int16_t)(buf[i * 2] >> 16); // 取高 16bit 带符号 → 推流格式 s16le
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
  }
}

static bool micInit() {
  micI2S.setPins(I2S_BCLK, I2S_WS, -1, I2S_DIN);
  if (!micI2S.begin(I2S_MODE_STD, SAMPLE_RATE,
                    I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO)) {
    return false;
  }
  micOk = true;
  return true;
}

// ==================== 网络：环形缓冲 → TCP 推流（核心 0） ====================
static void netTask(void *param) {
  server.begin();
  Serial.printf("TCP server on port %u\n", SERVER_PORT);
  for (;;) {
    WiFiClient cli = server.available();
    if (!cli) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }

    Serial.printf("client connected: %s\n", cli.remoteIP().toString().c_str());
    while (cli.connected()) {
      int16_t frame[FRAMES];
      bool have = false;

      portENTER_CRITICAL(&rbMux);
      if (rbTail != rbHead) {
        memcpy(frame, rb[rbTail], PCM_BYTES);
        rbTail = (rbTail + 1) % RB_SLOTS;
        have = true;
      }
      portEXIT_CRITICAL(&rbMux);

      if (!have) { vTaskDelay(1); continue; }   // 缓冲空（理论少见，mic 16ms/帧）
      if (!streaming) { vTaskDelay(1); continue; }  // 暂停：照常消费不发送（2026-11-25 补延时防空转）

      uint8_t hdr[5] = {'A', 'U', 'D'};
      uint16_t len = (uint16_t)PCM_BYTES;
      memcpy(hdr + 3, &len, 2);                  // 小端（ESP32/x86 都是小端）
      cli.write(hdr, 5);
      cli.write((uint8_t *)frame, PCM_BYTES);
      framesSent++;
    }
    Serial.println("client disconnected");
  }
}

// ==================== WiFi（自三合一，三级回退） ====================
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

// ==================== 串口命令 ====================
static void printStatus() {
  Serial.printf("IP=%s port=%u streaming=%s\n",
                WiFi.localIP().toString().c_str(), SERVER_PORT,
                streaming ? "ON" : "OFF");
  Serial.printf("rms=%.0f peak=%ld sent=%lu dropped=%lu\n",
                micRms, micPeak, framesSent, framesDropped);
}

// ==================== setup / loop ====================
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== pan_tilt_voice: mic -> TCP stream ===");

  // WiFi 三级回退：NVS → 候选列表 → 串口配网
  bool connected = false;
  prefs.begin("wifi", true);
  String ssid = prefs.getString("ssid", "");
  String pass = prefs.getString("pass", "");
  prefs.end();
  if (tryConnect(ssid.c_str(), pass.c_str())) connected = true;
  if (!connected) {
    for (int i = 0; i < CAND_COUNT && !connected; i++) {
      connected = tryConnect(CAND_SSID[i], CAND_PASS[i]);
    }
  }
  if (!connected) serialConfigWiFi();

  // 麦克风（失败只警告不挡推流任务——没 mic 时 netTask 空转）
  if (micInit()) {
    Serial.println("mic OK: 16kHz/32bit/stereo, pins BCLK=14 WS=21 DIN=38");
  } else {
    Serial.println("mic INIT FAILED (check wiring 14/21/38, L/R->GND)");
  }

  xTaskCreatePinnedToCore(netTask, "net", 8192, NULL, 2, NULL, 0);
  xTaskCreatePinnedToCore(micTask, "mic", 8192, NULL, 1, NULL, 1);

  printStatus();
}

void loop() {
  static unsigned long last = 0;
  if (millis() - last >= 1000) {
    last = millis();
    Serial.printf("rms=%.0f peak=%ld sent=%lu drop=%lu\n",
                  micRms, micPeak, framesSent, framesDropped);
  }

  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'i') printStatus();
    else if (c == 'v') {
      streaming = !streaming;
      Serial.printf("streaming %s\n", streaming ? "ON" : "OFF");
    }
    else if (c == 'w') serialConfigWiFi();
  }
  delay(10);
}
