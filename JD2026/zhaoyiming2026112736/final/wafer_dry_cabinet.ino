/*
 * 晶圆干燥柜 / 自动除湿柜（Wafer Dry Cabinet）控制程序
 * 主控：ESP32-S3 DevKitC-1（Arduino 框架）
 * 依赖库：U8g2（oliver）、Adafruit NeoPixel、DHT sensor library（Adafruit）
 *
 * 功能：
 *  - DHT22 每 2 秒读取柜内温度、湿度
 *  - 湿度 >= RH_ON_PCT：自动开风扇除湿；湿度 <= RH_OFF_PCT：自动停风扇（回差控制）
 *  - OLED 显示湿度、温度、风扇状态；WS2812 指示绿（干燥）/ 黄（除湿中）/ 红（传感器故障）
 *  - 连续读取失败 3 次判传感器故障，停风扇并红灯提示
 */

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_NeoPixel.h>
#include <DHT.h>

// ==================== 引脚定义（ESP32-S3） ====================
#define PIN_DHT        4    // DHT22 DATA（选带 PCB 的模块，板载上拉）
#define PIN_FAN_PWM    5    // AT8236 PWM / IN1（DIR / IN2 直接接 GND）
#define PIN_OLED_SDA   8    // OLED SDA
#define PIN_OLED_SCL   9    // OLED SCL
#define PIN_WS2812     12   // WS2812 DIN（短线直接连接）

// ==================== 可调参数 ====================
#define WS2812_COUNT          8
#define DHT_TYPE              DHT22
#define FAN_PWM_ON            255      // 风扇运行 PWM（0～255）
#define FAN_RAMP_MS           800UL    // 风扇软启动时间，降低 USB 供电瞬间冲击
#define RH_ON_PCT             60.0f    // 湿度高于该值开风扇除湿
#define RH_OFF_PCT            50.0f    // 湿度低于该值停风扇（回差）
#define DHT_READ_INTERVAL_MS  2000UL   // DHT22 最小采样间隔 2 秒
#define DHT_ERR_LIMIT         3        // 连续读取失败次数判传感器故障
#define UI_PERIOD_MS          100

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, PIN_OLED_SCL, PIN_OLED_SDA);
Adafruit_NeoPixel strip(WS2812_COUNT, PIN_WS2812, NEO_GRB + NEO_KHZ800);
DHT dht(PIN_DHT, DHT_TYPE);

bool  fanOn = false;
bool  dhtValid = false;
bool  sensorError = false;
float tempC = NAN;
float humidity = NAN;
int   dhtErrCount = 0;

uint32_t lastDhtReadMs = 0;
uint32_t lastUiMs = 0;
uint32_t fanRampStartMs = 0;

// LED 状态缓存
uint8_t ledR = 255, ledG = 255, ledB = 255;
int fanDuty = -1;

// ==================== 风扇输出（带软启动） ====================
void fanWrite(int duty) {
  duty = constrain(duty, 0, 255);
  if (duty == fanDuty) return;
  fanDuty = duty;
  analogWrite(PIN_FAN_PWM, duty);
}

void updateFan() {
  if (!fanOn) return;
  uint32_t t = millis() - fanRampStartMs;
  int duty = (t >= FAN_RAMP_MS) ? FAN_PWM_ON : (int)((uint32_t)FAN_PWM_ON * t / FAN_RAMP_MS);
  fanWrite(duty);
}

// ==================== WS2812 ====================
void setLed(uint8_t r, uint8_t g, uint8_t b) {
  if (r == ledR && g == ledG && b == ledB) return;
  ledR = r;
  ledG = g;
  ledB = b;
  for (int i = 0; i < WS2812_COUNT; i++) {
    strip.setPixelColor(i, strip.Color(r, g, b));
  }
  strip.show();
}

void updateLed() {
  if (sensorError) {
    setLed(60, 0, 0);      // 红：传感器故障
  } else if (fanOn) {
    setLed(50, 35, 0);     // 黄：除湿中
  } else if (dhtValid) {
    setLed(0, 50, 0);      // 绿：干燥
  } else {
    setLed(0, 0, 50);      // 蓝：上电读取中
  }
}

// ==================== DHT22 读取与风扇回差控制 ====================
void updateDht() {
  uint32_t now = millis();
  if (now - lastDhtReadMs < DHT_READ_INTERVAL_MS) return;
  lastDhtReadMs = now;

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t) || h < 0.0f || h > 100.0f) {
    dhtErrCount++;
    if (dhtErrCount >= DHT_ERR_LIMIT) {
      sensorError = true;
      if (fanOn) {
        fanOn = false;
        fanWrite(0);
        Serial.println("[FAN] OFF (sensor error)");
      }
    }
    return;
  }

  dhtErrCount = 0;
  sensorError = false;
  dhtValid = true;
  humidity = h;
  tempC = t;

  if (humidity >= RH_ON_PCT && !fanOn) {
    fanOn = true;
    fanRampStartMs = millis();
    fanWrite(0);
    Serial.printf("[FAN] ON  RH=%.1f%%\n", humidity);
  } else if (humidity <= RH_OFF_PCT && fanOn) {
    fanOn = false;
    fanWrite(0);
    Serial.printf("[FAN] OFF RH=%.1f%%\n", humidity);
  }
}

// ==================== OLED 显示 ====================
void drawUi() {
  char buf[24];

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 9, "WAFER DRY CABINET");

  // 湿度大字
  if (dhtValid && !isnan(humidity)) {
    int h = (int)(humidity + 0.5f);
    if (h < 0) h = 0;
    if (h > 100) h = 100;
    snprintf(buf, sizeof(buf), "%3d", h);
  } else {
    snprintf(buf, sizeof(buf), " --");
  }
  u8g2.setFont(u8g2_font_logisoso20_tn);
  u8g2.drawStr(0, 34, buf);
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(58, 34, "%RH");

  // 温度与风扇状态
  if (dhtValid && !isnan(tempC)) {
    snprintf(buf, sizeof(buf), "T:%4.1fC  FAN:%s", tempC, fanOn ? "ON " : "OFF");
  } else {
    snprintf(buf, sizeof(buf), "T: --.-C  FAN:%s", fanOn ? "ON " : "OFF");
  }
  u8g2.drawStr(0, 47, buf);

  // 状态提示
  const char* msg = "";
  if (sensorError) {
    msg = "DHT ERR - CHECK";
  } else if (!dhtValid) {
    msg = "READING...";
  } else if (fanOn) {
    msg = "DEHUMIDIFYING";
  } else {
    msg = "DRY OK";
  }
  u8g2.drawStr(0, 59, msg);

  u8g2.sendBuffer();
}

// ==================== 初始化与主循环 ====================
void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(PIN_FAN_PWM, OUTPUT);
  fanWrite(0);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  Wire.setClock(400000);
  u8g2.setI2CAddress(0x3C << 1);
  u8g2.begin();
  u8g2.setBusClock(400000);

  pinMode(PIN_DHT, INPUT_PULLUP);   // 若只有裸 DHT22，可用内部上拉应急
  dht.begin();

  strip.begin();
  strip.setBrightness(40);
  setLed(0, 0, 50);

  lastDhtReadMs = millis();
  lastUiMs = millis();
  drawUi();

  Serial.println("Wafer dry cabinet ready.");
}

void loop() {
  updateDht();
  updateFan();
  updateLed();

  uint32_t now = millis();
  if (now - lastUiMs >= UI_PERIOD_MS) {
    lastUiMs = now;
    drawUi();
  }
}
