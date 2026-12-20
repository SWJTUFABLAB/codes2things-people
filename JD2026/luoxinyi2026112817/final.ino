#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

// ===== 引脚定义 (ESP32-S3) =====
#define PIN_LOAD_LIMIT   4   // 上料/托盘到位限位开关
#define PIN_BLOCK_SENSOR 5   // 异物遮挡光电传感器
#define PIN_RELAY        6   // 继电器控制真空泵
#define PIN_BUZZER       7   // 有源蜂鸣器
#define PIN_RGB          10  // WS2812 信号
#define RGB_COUNT        8   // 灯珠数量，按实际改

// ===== 电平配置 =====
#define LOAD_ACTIVE_LEVEL   LOW    // 限位压下=LOW
#define BLOCK_ACTIVE_LEVEL  LOW   // 光电遮挡=HIGN（若遮挡输出HIGH则改HIGH）

#define RELAY_ON    HIGH
#define RELAY_OFF   LOW
#define BUZZER_ON   HIGH
#define BUZZER_OFF  LOW

Adafruit_NeoPixel rgb(RGB_COUNT, PIN_RGB, NEO_GRB + NEO_KHZ800);

bool trayPresent = false;
bool blocked = false;
bool blinkOn = false;
unsigned long lastBlink = 0;
unsigned long lastDebounce = 0;
int lastBlockRaw = HIGH;

void setColor(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < RGB_COUNT; i++) {
    rgb.setPixelColor(i, rgb.Color(r, g, b));
  }
  rgb.show();
}

void setRelay(bool on) {
  digitalWrite(PIN_RELAY, on ? RELAY_ON : RELAY_OFF);
}

void setBuzzer(bool on) {
  digitalWrite(PIN_BUZZER, on ? BUZZER_ON : BUZZER_OFF);
}

void readInputs() {
  // 1. 托盘限位开关（上拉）
  bool newTray = (digitalRead(PIN_LOAD_LIMIT) == LOAD_ACTIVE_LEVEL);
  if (newTray != trayPresent) {
    trayPresent = newTray;
    Serial.print("[限位] 托盘：");
    Serial.println(trayPresent ? "到位" : "拿走");
  }

  // 2. 光电遮挡传感器（消抖）
  int raw = digitalRead(PIN_BLOCK_SENSOR);
  if (raw != lastBlockRaw) lastDebounce = millis();

  if (millis() - lastDebounce > 40) {
    bool newBlocked = (raw == BLOCK_ACTIVE_LEVEL);
    if (newBlocked != blocked) {
      blocked = newBlocked;
      Serial.print("[光电] 异物/偏移：");
      Serial.println(blocked ? "报警" : "正常");
    }
  }
  lastBlockRaw = raw;
}

void updateOutputs() {
  if (blocked) {
    // 异常：停泵 + 蜂鸣 + 红灯闪
    setRelay(false);
    setBuzzer(true);

    if (millis() - lastBlink > 250) {
      lastBlink = millis();
      blinkOn = !blinkOn;
      if (blinkOn) setColor(255, 0, 0);
      else setColor(0, 0, 0);
    }
  } else if (trayPresent) {
    // 正常到位：抽真空 + 绿灯
    setRelay(true);
    setBuzzer(false);
    setColor(0, 255, 0);
  } else {
    // 待机：蓝灯
    setRelay(false);
    setBuzzer(false);
    setColor(0, 0, 255);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(PIN_LOAD_LIMIT, INPUT_PULLUP);
  pinMode(PIN_BLOCK_SENSOR, INPUT_PULLUP);
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  setRelay(false);
  setBuzzer(false);

  rgb.begin();
  rgb.setBrightness(80);
  setColor(0, 0, 255);

  Serial.println("System Ready");
}

void loop() {
  readInputs();
  updateOutputs();
  delay(10);
}
