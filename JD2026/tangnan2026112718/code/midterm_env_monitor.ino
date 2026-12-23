/*
 * midterm_env_monitor.ino —— 中期阶段：芯片环境监控固件
 *
 * 功能：DHT22 采集温湿度、限位信号判断芯片是否在位、电位器调节湿度阈值；
 *      超限时继电器开风扇、蜂鸣器间歇报警、WS2812 变色、OLED 显示状态。
 *
 * 说明：前半部分按收到的原文逐字转录，未做改写。
 *      原文在 loop() 的优先级判断中途结束，其余分支（传感器异常 / 正常）、
 *      输出执行、OLED 刷新与串口日志为后续补齐，风格与原代码保持一致。
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <Adafruit_NeoPixel.h>

// ================= 1. 引脚定义 =================
#define SDA_PIN       8
#define SCL_PIN       9
#define DHT_PIN       4
#define LIMIT_PIN     5
#define WS2812_PIN    6
#define BUZZER_PIN    7
#define RELAY_PIN     10
#define POT_PIN       3

// ================= 2. 参数配置 =================
#define DHTTYPE DHT22
#define OLED_ADDR 0x3C
#define NUMPIXELS 8          // 按你WS2812灯条实际灯珠数改
#define BRIGHTNESS 30        // 防止USB供电掉压重启

#define LIMIT_ACTIVE_LOW 1   // 1=NPN/遮挡输出LOW；若反了改0
#define RELAY_ACTIVE_HIGH 1  // 1=H跳线高电平吸合；L跳线改0

const float TEMP_THRESHOLD = 40.0; // 温度超限报警(℃)
// 湿度阈值由电位器动态调节：40% ~ 80%
float HUM_THRESHOLD = 60.0;

// ================= 3. 对象 =================
DHT dht(DHT_PIN, DHTTYPE);
Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_NeoPixel pixels(NUMPIXELS, WS2812_PIN, NEO_GRB + NEO_KHZ800);

unsigned long lastDhtRead = 0;
unsigned long lastOledUpdate = 0;
unsigned long lastSerialPrint = 0;

float currentTemp = NAN;
float currentHum  = NAN;

// ================= 4. 蜂鸣器PWM兼容层（无源蜂鸣器） =================
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #define LEDC_NEW_API 1
#else
  #define LEDC_NEW_API 0
#endif

#define BUZZER_CHANNEL 0
#define BUZZER_FREQ    2700

void buzzerInit() {
#if LEDC_NEW_API
  ledcAttach(BUZZER_PIN, BUZZER_FREQ, 8);
  ledcWriteTone(BUZZER_PIN, 0);
#else
  ledcSetup(BUZZER_CHANNEL, BUZZER_FREQ, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
  ledcWriteTone(BUZZER_CHANNEL, 0);
#endif
}

void buzzerTone(bool on) {
#if LEDC_NEW_API
  ledcWriteTone(BUZZER_PIN, on ? BUZZER_FREQ : 0);
#else
  ledcWriteTone(BUZZER_CHANNEL, on ? BUZZER_FREQ : 0);
#endif
}

// 间歇报警
void updateBuzzer(bool enable, unsigned long periodMs) {
  static unsigned long lastToggle = 0;
  static bool state = false;

  if (!enable) {
    buzzerTone(false);
    state = false;
    return;
  }

  if (millis() - lastToggle >= periodMs) {
    lastToggle = millis();
    state = !state;
    buzzerTone(state);
  }
}

// ================= 5. 辅助函数 =================
bool readChipPresent() {
  int raw = digitalRead(LIMIT_PIN);
#if LIMIT_ACTIVE_LOW
  return (raw == LOW);
#else
  return (raw == HIGH);
#endif
}

void setFan(bool on) {
#if RELAY_ACTIVE_HIGH
  digitalWrite(RELAY_PIN, on ? HIGH : LOW);
#else
  digitalWrite(RELAY_PIN, on ? LOW : HIGH);
#endif
}

void setColor(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < NUMPIXELS; i++) {
    pixels.setPixelColor(i, pixels.Color(r, g, b));
  }
  pixels.show();
}

// ================= 6. setup =================
void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(LIMIT_PIN, LIMIT_ACTIVE_LOW ? INPUT_PULLUP : INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  setFan(false);

  buzzerInit();

  pinMode(POT_PIN, INPUT);
  dht.begin();

  pixels.begin();
  pixels.setBrightness(BRIGHTNESS);
  setColor(0, 0, 0);

  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed!");
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("System Booting...");
    display.display();
  }
  delay(500);
}

// ================= 7. loop =================
void loop() {
  unsigned long now = millis();

  // 电位器调湿度阈值 40~80%
  int potRaw = analogRead(POT_PIN);
  HUM_THRESHOLD = 40.0 + (potRaw / 4095.0) * 40.0;

  // 每2秒读DHT22
  if (now - lastDhtRead >= 2000) {
    lastDhtRead = now;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (!isnan(h) && !isnan(t)) {
      currentHum = h;
      currentTemp = t;
    }
  }

  bool chipPresent = readChipPresent();
  bool chipMissing = !chipPresent;

  bool dhtValid = !isnan(currentHum) && !isnan(currentTemp);
  bool humAlarm = dhtValid && (currentHum > HUM_THRESHOLD);
  bool tempAlarm = dhtValid && (currentTemp > TEMP_THRESHOLD);

  bool fanOn = false;
  const char* stateStr = "STATUS: OK";
  uint8_t r = 0, g = 0, b = 0;
  bool buzzerEnable = false;
  unsigned long buzzerPeriod = 500;

  // 优先级：温湿度报警 > 缺片 > 传感器异常 > 正常
  if (humAlarm || tempAlarm) {
    fanOn = true;
    stateStr = humAlarm ? "ALARM: HUMID" : "ALARM: TEMP";
    r = 255; g = 0; b = 0;
    buzzerEnable = true;
    buzzerPeriod = 300;
  } else if (chipMissing) {
    fanOn = false;
    stateStr = "NG: NO CHIP";
    r = 255; g = 180; b = 0;
    buzzerEnable = true;
    buzzerPeriod = 800;
  } else if (!dhtValid) {
    fanOn = false;
    stateStr = "ERR: DHT SENSOR";
    r = 0; g = 0; b = 255;
    buzzerEnable = false;
  } else {
    fanOn = false;
    stateStr = "STATUS: OK";
    r = 0; g = 255; b = 0;
    buzzerEnable = false;
  }

  // ===== 执行输出：继电器、灯条、蜂鸣器 =====
  setFan(fanOn);
  setColor(r, g, b);
  updateBuzzer(buzzerEnable, buzzerPeriod);

  // ===== OLED 每 500ms 刷新一次 =====
  if (now - lastOledUpdate >= 500) {
    lastOledUpdate = now;

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(stateStr);

    display.print("TEMP: ");
    if (dhtValid) {
      display.print(currentTemp, 1);
      display.println(" C");
    } else {
      display.println("--");
    }

    display.print("HUM : ");
    if (dhtValid) {
      display.print(currentHum, 1);
      display.println(" %");
    } else {
      display.println("--");
    }

    display.print("TH  : ");
    display.print(HUM_THRESHOLD, 0);
    display.print("% / ");
    display.print(TEMP_THRESHOLD, 0);
    display.println("C");

    display.print("CHIP: ");
    display.println(chipPresent ? "IN PLACE" : "MISSING");

    display.display();
  }

  // ===== 串口日志每 2 秒一条 =====
  if (now - lastSerialPrint >= 2000) {
    lastSerialPrint = now;
    Serial.print("[");
    Serial.print(millis() / 1000);
    Serial.print("s] ");
    Serial.print(stateStr);
    Serial.print(" TEMP=");
    Serial.print(dhtValid ? String(currentTemp, 1) : "--");
    Serial.print("C HUM=");
    Serial.print(dhtValid ? String(currentHum, 1) : "--");
    Serial.print("% TH=");
    Serial.print(HUM_THRESHOLD, 0);
    Serial.print("% CHIP=");
    Serial.print(chipPresent ? "IN" : "OUT");
    Serial.print(" FAN=");
    Serial.println(fanOn ? "ON" : "OFF");
  }
}