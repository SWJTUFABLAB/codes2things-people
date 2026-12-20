#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESP_I2S.h>
#include <mp3dec.h>
#include <Wire.h>

#include "track1_data.h"
#include "track2_data.h"
#include "track3_data.h"
#include "track4_data.h"
#include "track5_data.h"
#include "track6_data.h"
#include "oled_faces.h"

// MAX98357A 接线：BCLK=GPIO5，LRC/WS=GPIO6，DIN=GPIO7
#define I2S_BCLK 5
#define I2S_LRC  6
#define I2S_DOUT 7

// 0.96 寸 SSD1306 四针 I2C OLED：SDA=GPIO8，SCL=GPIO9
#define OLED_SDA 8
#define OLED_SCL 9
#define OLED_ADDR_PRIMARY 0x3C
#define OLED_ADDR_ALT     0x3D

#define AP_SSID "EOUS_Music"
#define AP_PASS "12345678"

struct Track {
  const char *title;
  const unsigned char *data;
  unsigned int bytes;
  uint16_t seconds;
};

static const Track TRACKS[] = {
  {"视频音频 1", t1_mp3, t1_mp3_len, 4},
  {"视频音频 2", t2_mp3, t2_mp3_len, 6},
  {"视频音频 3", t3_mp3, t3_mp3_len, 10},
  {"兰花草",     t4_mp3, t4_mp3_len, 69},
  {"视频音频 4", t5_mp3, t5_mp3_len, 7},
  {"视频音频 5", t6_mp3, t6_mp3_len, 8},
};
static const uint8_t TRACK_COUNT = sizeof(TRACKS) / sizeof(TRACKS[0]);

enum PlayerState : uint8_t {
  STATE_STOPPED = 0,
  STATE_PLAYING = 1,
  STATE_PAUSED = 2
};

enum CommandType : uint8_t {
  CMD_PLAY_INDEX = 0,
  CMD_PLAY = 1,
  CMD_RESUME = 2,
  CMD_PAUSE = 3,
  CMD_TOGGLE = 4,
  CMD_NEXT = 5,
  CMD_PREV = 6
};

struct AudioCommand {
  CommandType type;
  int16_t index;
};

static I2SClass audio;
static WebServer server(80);
static QueueHandle_t commandQueue = nullptr;

static volatile uint8_t playerState = STATE_STOPPED;
static volatile uint8_t currentIndex = 0;
static volatile uint8_t volumePercent = 70;
static volatile uint32_t positionSec = 0;

static int16_t pcmBuffer[MAX_NCHAN * MAX_NGRAN * MAX_NSAMP];

static const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>EOUS 音乐控制</title>
  <style>
    * { box-sizing: border-box; }
    body {
      margin: 0;
      min-height: 100vh;
      padding: 22px 14px;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", "Microsoft YaHei", sans-serif;
      background: linear-gradient(160deg, #eef2ff 0%, #f8fafc 55%, #ecfeff 100%);
      color: #0f172a;
      display: flex;
      justify-content: center;
      align-items: flex-start;
    }
    .card {
      width: 100%;
      max-width: 420px;
      background: rgba(255,255,255,0.96);
      border-radius: 22px;
      padding: 24px 22px 20px;
      box-shadow: 0 18px 45px rgba(15,23,42,0.13);
    }
    h1 { margin: 0; font-size: 22px; text-align: center; }
    .sub { margin: 7px 0 20px; text-align: center; color: #64748b; font-size: 13px; }
    .now {
      background: #f1f5f9;
      border-radius: 16px;
      padding: 16px;
      text-align: center;
      margin-bottom: 18px;
    }
    .title { font-size: 18px; font-weight: 800; margin-bottom: 7px; word-break: break-all; }
    .time { color: #64748b; font-size: 13px; font-variant-numeric: tabular-nums; }
    .controls { display: grid; grid-template-columns: 1fr 1.25fr 1fr; gap: 10px; margin: 16px 0; }
    button {
      border: 0;
      border-radius: 13px;
      padding: 13px 8px;
      background: #2563eb;
      color: #fff;
      font-size: 15px;
      font-weight: 700;
      cursor: pointer;
      transition: transform .08s ease, background .15s ease;
    }
    button:active { transform: scale(.97); background: #1d4ed8; }
    button.secondary { background: #e2e8f0; color: #1e293b; }
    button.play { background: #16a34a; }
    button.play:active { background: #15803d; }
    .volume { display: grid; grid-template-columns: 42px 1fr 42px; gap: 10px; align-items: center; margin: 18px 0 8px; }
    .volume button { padding: 10px 0; font-size: 18px; }
    input[type="range"] { width: 100%; accent-color: #2563eb; height: 8px; }
    .vol-text { text-align: center; color: #64748b; font-size: 13px; margin-bottom: 18px; }
    .list-title { font-weight: 800; margin: 18px 0 9px; }
    .tracks { display: flex; flex-direction: column; gap: 8px; }
    .track {
      display: flex;
      justify-content: space-between;
      align-items: center;
      gap: 10px;
      width: 100%;
      text-align: left;
      background: #f8fafc;
      color: #1e293b;
      border: 1px solid #e2e8f0;
      padding: 11px 13px;
      border-radius: 12px;
      font-size: 14px;
    }
    .track:active { background: #e0e7ff; }
    .track.active { border-color: #2563eb; background: #dbeafe; }
    .track .dur { color: #64748b; font-size: 12px; white-space: nowrap; }
    .badge { display: inline-block; font-size: 11px; color: #fff; background: #2563eb; border-radius: 99px; padding: 2px 7px; margin-right: 7px; }
  </style>
</head>
<body>
  <main class="card">
    <h1>EOUS 音乐控制</h1>
    <div class="sub">音箱模块已连接 · 热点 EOUS_Music</div>

    <section class="now">
      <div class="title" id="title">等待播放</div>
      <div class="time"><span id="position">00:00</span> / <span id="duration">00:00</span></div>
    </section>

    <section class="controls">
      <button class="secondary" onclick="sendCmd('prev')">上一首</button>
      <button class="play" id="playBtn" onclick="sendCmd('toggle')">播放</button>
      <button class="secondary" onclick="sendCmd('next')">下一首</button>
    </section>

    <section class="volume">
      <button class="secondary" onclick="stepVolume(-5)">−</button>
      <input id="volume" type="range" min="0" max="100" value="70" onchange="setVolume(this.value)">
      <button class="secondary" onclick="stepVolume(5)">＋</button>
    </section>
    <div class="vol-text" id="volText">音量 70</div>

    <div class="list-title">播放列表</div>
    <div class="tracks" id="trackList"></div>
  </main>

  <script>
    let status = { index: 0, state: "stopped", volume: 70, position: 0, duration: 0, tracks: [] };

    function fmt(sec) {
      sec = Math.max(0, Math.floor(sec || 0));
      const m = Math.floor(sec / 60);
      const s = sec % 60;
      return String(m).padStart(2, "0") + ":" + String(s).padStart(2, "0");
    }

    async function sendCmd(cmd, index) {
      let url = "/api/control?cmd=" + encodeURIComponent(cmd);
      if (index !== undefined) url += "&index=" + index;
      try {
        await fetch(url);
        await refresh();
      } catch (e) {}
    }

    let volumeTimer = null;
    function setVolume(v) {
      v = Math.max(0, Math.min(100, parseInt(v, 10) || 0));
      status.volume = v;
      document.getElementById("volume").value = v;
      document.getElementById("volText").textContent = "音量 " + v;
      clearTimeout(volumeTimer);
      volumeTimer = setTimeout(async () => {
        try { await fetch("/api/volume?value=" + v); } catch (e) {}
      }, 80);
    }

    function stepVolume(delta) {
      setVolume((status.volume || 0) + delta);
    }

    function renderTracks() {
      const box = document.getElementById("trackList");
      if (!status.tracks || box.childElementCount === status.tracks.length) {
        Array.from(box.children).forEach((el, i) => {
          el.classList.toggle("active", i === status.index);
        });
        return;
      }
      box.innerHTML = "";
      status.tracks.forEach((t, i) => {
        const b = document.createElement("button");
        b.className = "track" + (i === status.index ? " active" : "");
        b.innerHTML = "<span>" + (i + 1) + ". " + t.title + "</span><span class='dur'>" + fmt(t.duration) + "</span>";
        b.onclick = () => sendCmd("play", i);
        box.appendChild(b);
      });
    }

    function render() {
      const current = status.tracks[status.index];
      document.getElementById("title").textContent = current ? current.title : "等待播放";
      document.getElementById("position").textContent = fmt(status.position);
      document.getElementById("duration").textContent = fmt(status.duration || (current && current.duration));
      document.getElementById("volume").value = status.volume;
      document.getElementById("volText").textContent = "音量 " + status.volume;

      const btn = document.getElementById("playBtn");
      if (status.state === "playing") btn.textContent = "暂停";
      else if (status.state === "paused") btn.textContent = "继续";
      else btn.textContent = "播放";

      renderTracks();
    }

    async function refresh() {
      try {
        const r = await fetch("/api/status");
        status = await r.json();
        render();
      } catch (e) {}
    }

    document.getElementById("volume").addEventListener("input", (e) => {
      const v = parseInt(e.target.value, 10) || 0;
      status.volume = v;
      document.getElementById("volText").textContent = "音量 " + v;
    });

    refresh();
    setInterval(refresh, 1000);
  </script>
</body>
</html>
)HTML";

static String jsonEscape(const char *text) {
  String out;
  for (const char *p = text; *p; ++p) {
    unsigned char c = static_cast<unsigned char>(*p);
    if (c == '"' || c == '\\') {
      out += '\\';
      out += static_cast<char>(c);
    } else if (c == '\n' || c == '\r' || c == '\t') {
      out += ' ';
    } else {
      out += static_cast<char>(c);
    }
  }
  return out;
}

static const char *stateName(uint8_t state) {
  if (state == STATE_PLAYING) return "playing";
  if (state == STATE_PAUSED) return "paused";
  return "stopped";
}

static void handleRoot() {
  server.send(200, "text/html; charset=utf-8", INDEX_HTML);
}

static void handleStatus() {
  String json = "{";
  json += "\"index\":" + String(currentIndex) + ",";
  json += "\"state\":\"" + String(stateName(playerState)) + "\",";
  json += "\"volume\":" + String(volumePercent) + ",";
  json += "\"position\":" + String(positionSec) + ",";
  json += "\"duration\":" + String(TRACKS[currentIndex].seconds) + ",";
  json += "\"count\":" + String(TRACK_COUNT) + ",";
  json += "\"tracks\":[";

  for (uint8_t i = 0; i < TRACK_COUNT; ++i) {
    if (i) json += ",";
    json += "{\"title\":\"" + jsonEscape(TRACKS[i].title) + "\",";
    json += "\"duration\":" + String(TRACKS[i].seconds) + "}";
  }

  json += "]}";
  server.send(200, "application/json; charset=utf-8", json);
}

static bool sendCommand(CommandType type, int16_t index = -1) {
  if (!commandQueue) return false;
  AudioCommand cmd{type, index};
  return xQueueSend(commandQueue, &cmd, pdMS_TO_TICKS(50)) == pdPASS;
}

static void handleControl() {
  if (!server.hasArg("cmd")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing cmd\"}");
    return;
  }

  String cmd = server.arg("cmd");
  int16_t index = -1;
  if (server.hasArg("index")) {
    index = static_cast<int16_t>(constrain(server.arg("index").toInt(), 0, TRACK_COUNT - 1));
  }

  bool ok = false;
  if (cmd == "play" && index >= 0) {
    ok = sendCommand(CMD_PLAY_INDEX, index);
  } else if (cmd == "play") {
    ok = sendCommand(CMD_PLAY);
  } else if (cmd == "pause") {
    ok = sendCommand(CMD_PAUSE);
  } else if (cmd == "toggle") {
    ok = sendCommand(CMD_TOGGLE);
  } else if (cmd == "next") {
    ok = sendCommand(CMD_NEXT);
  } else if (cmd == "prev") {
    ok = sendCommand(CMD_PREV);
  } else {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"unknown cmd\"}");
    return;
  }

  server.send(ok ? 200 : 503, "application/json",
              ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"queue full\"}");
}

static void handleVolume() {
  if (!server.hasArg("value")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing value\"}");
    return;
  }

  int value = constrain(server.arg("value").toInt(), 0, 100);
  volumePercent = static_cast<uint8_t>(value);
  server.send(200, "application/json",
              "{\"ok\":true,\"volume\":" + String(value) + "}");
}

static void resetI2SDma() {
  i2s_chan_handle_t channel = audio.txChan();
  if (!channel) return;
  i2s_channel_disable(channel);
  i2s_channel_enable(channel);
}

static void audioTask(void *parameter) {
  audio.setPins(I2S_BCLK, I2S_LRC, I2S_DOUT, -1, -1);

  if (!audio.begin(I2S_MODE_STD, 44100, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("[AUDIO] I2S begin failed");
    playerState = STATE_STOPPED;
    vTaskDelete(nullptr);
  }

  audio.configureTX(44100, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);

  int track = currentIndex;
  bool trackActive = false;
  HMP3Decoder decoder = nullptr;
  unsigned char *readPtr = nullptr;
  int bytesLeft = 0;
  uint32_t samplesPlayed = 0;

  auto closeTrack = [&]() {
    if (decoder) {
      MP3FreeDecoder(decoder);
      decoder = nullptr;
    }
    trackActive = false;
    readPtr = nullptr;
    bytesLeft = 0;
    samplesPlayed = 0;
    positionSec = 0;
  };

  auto openTrack = [&](int newIndex) {
    closeTrack();

    track = constrain(newIndex, 0, TRACK_COUNT - 1);
    currentIndex = static_cast<uint8_t>(track);

    decoder = MP3InitDecoder();
    if (!decoder) {
      Serial.println("[AUDIO] MP3 decoder init failed");
      playerState = STATE_STOPPED;
      return;
    }

    readPtr = const_cast<unsigned char *>(TRACKS[track].data);
    bytesLeft = static_cast<int>(TRACKS[track].bytes);
    trackActive = true;
    positionSec = 0;

    resetI2SDma();
    Serial.printf("[AUDIO] play %d: %s\n", track + 1, TRACKS[track].title);
  };

  while (true) {
    AudioCommand cmd{};
    TickType_t waitTime = trackActive ? 0 : portMAX_DELAY;

    if (xQueueReceive(commandQueue, &cmd, waitTime) == pdPASS) {
      switch (cmd.type) {
        case CMD_PLAY_INDEX:
          if (cmd.index >= 0 && cmd.index < TRACK_COUNT) {
            openTrack(cmd.index);
            playerState = STATE_PLAYING;
          }
          break;

        case CMD_PLAY:
        case CMD_RESUME:
          if (playerState == STATE_PAUSED) {
            i2s_chan_handle_t channel = audio.txChan();
            if (channel) i2s_channel_enable(channel);
            playerState = STATE_PLAYING;
          } else if (playerState == STATE_STOPPED) {
            openTrack(track);
            playerState = STATE_PLAYING;
          }
          break;

        case CMD_PAUSE:
          if (playerState == STATE_PLAYING) {
            playerState = STATE_PAUSED;
            i2s_chan_handle_t channel = audio.txChan();
            if (channel) i2s_channel_disable(channel);
          }
          break;

        case CMD_TOGGLE:
          if (playerState == STATE_PLAYING) {
            playerState = STATE_PAUSED;
            i2s_chan_handle_t channel = audio.txChan();
            if (channel) i2s_channel_disable(channel);
          } else if (playerState == STATE_PAUSED) {
            i2s_chan_handle_t channel = audio.txChan();
            if (channel) i2s_channel_enable(channel);
            playerState = STATE_PLAYING;
          } else {
            openTrack(track);
            playerState = STATE_PLAYING;
          }
          break;

        case CMD_NEXT: {
          int nextIndex = (track + 1) % TRACK_COUNT;
          openTrack(nextIndex);
          playerState = STATE_PLAYING;
          break;
        }

        case CMD_PREV: {
          int prevIndex = (positionSec > 3)
              ? track
              : (track - 1 + TRACK_COUNT) % TRACK_COUNT;
          openTrack(prevIndex);
          playerState = STATE_PLAYING;
          break;
        }
      }
    }

    if (playerState != STATE_PLAYING || !trackActive || !decoder) {
      vTaskDelay(pdMS_TO_TICKS(12));
      continue;
    }

    int offset = MP3FindSyncWord(readPtr, bytesLeft);
    if (offset < 0) {
      Serial.println("[AUDIO] track ended, next");
      int nextIndex = (track + 1) % TRACK_COUNT;
      openTrack(nextIndex);
      playerState = STATE_PLAYING;
      continue;
    }

    readPtr += offset;
    bytesLeft -= offset;

    int err = MP3Decode(decoder, &readPtr, &bytesLeft, pcmBuffer, 0);
    if (err != ERR_MP3_NONE) {
      if (bytesLeft > 0) {
        ++readPtr;
        --bytesLeft;
      } else {
        int nextIndex = (track + 1) % TRACK_COUNT;
        openTrack(nextIndex);
        playerState = STATE_PLAYING;
      }
      vTaskDelay(pdMS_TO_TICKS(2));
      continue;
    }

    MP3FrameInfo info{};
    MP3GetLastFrameInfo(decoder, &info);

    if (info.samprate > 0 && info.bitsPerSample == 16) {
      audio.configureTX(
        info.samprate,
        I2S_DATA_BIT_WIDTH_16BIT,
        info.nChans == 2 ? I2S_SLOT_MODE_STEREO : I2S_SLOT_MODE_MONO
      );
    }

    int samples = info.outputSamps;
    uint8_t volume = volumePercent;

    if (volume < 100) {
      for (int i = 0; i < samples; ++i) {
        pcmBuffer[i] = static_cast<int16_t>(
          (static_cast<int32_t>(pcmBuffer[i]) * volume) / 100
        );
      }
    }

    size_t pcmBytes = static_cast<size_t>(samples) * sizeof(int16_t);
    size_t written = audio.write(reinterpret_cast<uint8_t *>(pcmBuffer), pcmBytes);
    if (written != pcmBytes) {
      vTaskDelay(pdMS_TO_TICKS(2));
    }

    uint32_t samplesPerChannel = (info.nChans > 0)
        ? static_cast<uint32_t>(samples / info.nChans)
        : static_cast<uint32_t>(samples);
    samplesPlayed += samplesPerChannel;

    uint32_t sampleRate = info.samprate > 0 ? info.samprate : 44100U;
    positionSec = samplesPlayed / sampleRate;
  }
}

class SSD1306Display {
public:
  bool begin(uint8_t address) {
    address_ = address;

    if (!probe()) return false;

    // SSD1306 128x64 initialization sequence.
    writeCommand(0xAE); // display off
    writeCommand(0xD5); writeCommand(0x80); // clock divide / oscillator
    writeCommand(0xA8); writeCommand(0x3F); // multiplex ratio 1/64
    writeCommand(0xD3); writeCommand(0x00); // display offset
    writeCommand(0x40); // start line = 0
    writeCommand(0x8D); writeCommand(0x14); // enable charge pump
    writeCommand(0x20); writeCommand(0x00); // horizontal addressing mode
    writeCommand(0xA1); // segment remap
    writeCommand(0xC8); // COM scan direction
    writeCommand(0xDA); writeCommand(0x12); // COM pins for 128x64
    writeCommand(0x81); writeCommand(0xCF); // contrast
    writeCommand(0xD9); writeCommand(0xF1); // pre-charge period
    writeCommand(0xDB); writeCommand(0x40); // VCOMH deselect
    writeCommand(0xA4); // resume RAM content
    writeCommand(0xA6); // normal display (not inverted)
    writeCommand(0xAF); // display on

    clear();
    present();
    return true;
  }

  bool probe() {
    if (address_ == 0) return false;
    Wire.beginTransmission(address_);
    return Wire.endTransmission() == 0;
  }

  void clear() {
    memset(buffer_, 0, sizeof(buffer_));
  }

  void showBitmap(const unsigned char *bitmap) {
    if (!bitmap) return;
    memcpy(buffer_, bitmap, sizeof(buffer_));
    present();
  }

private:
  uint8_t address_ = 0;
  uint8_t buffer_[1024]{};

  void writeCommand(uint8_t command) {
    Wire.beginTransmission(address_);
    Wire.write(0x00); // command stream
    Wire.write(command);
    Wire.endTransmission();
  }

  void present() {
    if (address_ == 0) return;

    writeCommand(0x21); // column address
    writeCommand(0x00);
    writeCommand(0x7F);
    writeCommand(0x22); // page address
    writeCommand(0x00);
    writeCommand(0x07);

    const uint16_t total = sizeof(buffer_);
    uint16_t offset = 0;

    while (offset < total) {
      const uint8_t chunk = 32;
      Wire.beginTransmission(address_);
      Wire.write(0x40); // data stream
      Wire.write(buffer_ + offset, min<uint16_t>(chunk, total - offset));
      if (Wire.endTransmission() != 0) break;
      offset += chunk;
    }
  }
};

static SSD1306Display oled;

static const unsigned char *const IDLE_FACES[] = {
  OLED_FACE_STANDBY,
  OLED_FACE_HAPPY,
  OLED_FACE_SURPRISED,
  OLED_FACE_SLEEPY,
  OLED_FACE_ANGRY
};
static const uint8_t IDLE_FACE_COUNT = sizeof(IDLE_FACES) / sizeof(IDLE_FACES[0]);
static const uint8_t FACE_MUSIC_INDEX = IDLE_FACE_COUNT;

static void oledTask(void *parameter) {
  Wire.begin(OLED_SDA, OLED_SCL, 100000);

  bool ready = false;
  uint32_t nextProbeMs = 0;

  uint8_t idleFace = 0;
  int shownFace = -1;
  uint32_t nextFaceChangeMs = 0;

  while (true) {
    uint32_t now = millis();

    if (!ready) {
      if (now >= nextProbeMs) {
        uint8_t address = OLED_ADDR_PRIMARY;
        if (oled.begin(address)) {
          ready = true;
          Serial.println("[OLED] SSD1306 found at 0x3C");
        } else {
          address = OLED_ADDR_ALT;
          if (oled.begin(address)) {
            ready = true;
            Serial.println("[OLED] SSD1306 found at 0x3D");
          }
        }

        if (!ready) {
          nextProbeMs = now + 2000;
        }
      }

      vTaskDelay(pdMS_TO_TICKS(250));
      continue;
    }

    uint8_t state = playerState;

    if (state == STATE_PLAYING) {
      if (shownFace != FACE_MUSIC_INDEX) {
        oled.showBitmap(OLED_FACE_MUSIC);
        shownFace = FACE_MUSIC_INDEX;
      }

      // 播放期间固定显示音乐颜文字，不参与 5-10 秒随机轮换。
      vTaskDelay(pdMS_TO_TICKS(150));
      continue;
    }

    bool leavingMusicFace = (shownFace == FACE_MUSIC_INDEX);
    bool intervalReached = (int32_t)(now - nextFaceChangeMs) >= 0;

    if (shownFace < 0 || leavingMusicFace || intervalReached) {
      uint8_t nextFace;

      if (shownFace < 0) {
        nextFace = 0; // 开机先显示待机表情
      } else {
        nextFace = idleFace;
        if (IDLE_FACE_COUNT > 1) {
          while (nextFace == idleFace) {
            nextFace = static_cast<uint8_t>(random(0, IDLE_FACE_COUNT));
          }
        }
      }

      idleFace = nextFace;
      oled.showBitmap(IDLE_FACES[idleFace]);
      shownFace = idleFace;

      uint32_t waitMs = static_cast<uint32_t>(random(5000, 10001));
      nextFaceChangeMs = now + waitMs;
    }

    vTaskDelay(pdMS_TO_TICKS(120));
  }
}

void setup() {
  Serial.begin(115200);
  delay(800);
  Serial.println();
  Serial.println("EOUS music web player starting...");

  commandQueue = xQueueCreate(12, sizeof(AudioCommand));
  randomSeed(micros());

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  WiFi.setSleep(false);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/control", HTTP_GET, handleControl);
  server.on("/api/volume", HTTP_GET, handleVolume);
  server.begin();

  xTaskCreatePinnedToCore(
    audioTask,
    "audioTask",
    24576,
    nullptr,
    2,
    nullptr,
    0
  );

  xTaskCreatePinnedToCore(
    oledTask,
    "oledTask",
    8192,
    nullptr,
    1,
    nullptr,
    0
  );

  Serial.print("WiFi AP: ");
  Serial.print(AP_SSID);
  Serial.print("  http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
}
