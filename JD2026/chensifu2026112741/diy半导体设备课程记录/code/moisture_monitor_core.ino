#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_VL53L0X.h>

// 测距稳定性优化：每100ms采样一次，对最近5次有效距离取滑动平均后再判断是否缺片。

// ================= 1. 引脚定义 =================
#define SDA_PIN       8
#define SCL_PIN       9
#define DHT_PIN       4
#define WS2812_PIN    6
#define BUZZER_PIN    7
#define RELAY_PIN     10
#define POT_PIN       3

// ================= 2. 参数配置 =================
#define DHTTYPE DHT22
#define OLED_ADDR 0x3C
#define NUMPIXELS 8           // WS2812实际灯珠数量，按需修改
#define BRIGHTNESS 30         // 亮度设低防USB掉压重启

#define RELAY_ACTIVE_HIGH 1   // 1=高电平吸合（H跳线）；若L跳线改0

// 激光测距判定托盘/芯片到位的范围（单位:mm）
// 上电看串口 Dist= 实际数值后微调
#define DIST_MIN 15
#define DIST_MAX 100
#define DIST_SAMPLE_COUNT 5   // 最近5次有效测距的滑动平均窗口（约0.5秒）

// 温度报警阈值(℃)
const float TEMP_THRESHOLD = 40.0;

// 湿度阈值全局变量（由电位器动态调节：15%~60%）
float HUM_THRESHOLD = 40.0;

// ================= 3. 全局对象 =================
DHT dht(DHT_PIN, DHTTYPE);
Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_NeoPixel pixels(NUMPIXELS, WS2812_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_VL53L0X lox;

unsigned long lastDhtRead = 0;
unsigned long lastLoxRead = 0;
unsigned long lastOledUpdate = 0;
unsigned long lastSerialPrint = 0;

float currentTemp = NAN;
float currentHum  = NAN;
bool dhtHasValid  = false;    // 曾成功读到过有效值
int currentDist   = 9999;
bool loxOK        = false;
int distSamples[DIST_SAMPLE_COUNT] = {0};
uint8_t distSampleIndex = 0;
uint8_t distSampleUsed = 0;
long distSampleSum = 0;

// ================= 4. 无源蜂鸣器PWM（兼容Core 2.x/3.x） =================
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
void setActuator(bool on) {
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

void updateAverageDistance(int mm) {
  if (distSampleUsed == DIST_SAMPLE_COUNT) {
    distSampleSum -= distSamples[distSampleIndex];
  } else {
    distSampleUsed++;
  }
  distSamples[distSampleIndex] = mm;
  distSampleSum += mm;
  distSampleIndex = (distSampleIndex + 1) % DIST_SAMPLE_COUNT;
  currentDist = distSampleSum / distSampleUsed;
}

bool readChipPresent() {
  if (!loxOK) return false;
  return (currentDist >= DIST_MIN && currentDist <= DIST_MAX);
}

// ================= 6. setup =================
void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(RELAY_PIN, OUTPUT);
  setActuator(false);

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

  // 初始化VL53L0X激光测距
  if (!lox.begin()) {
    Serial.println("VL53L0X init failed!");
    loxOK = false;
  } else {
    loxOK = true;
    lox.setMeasurementTimingBudget(20000); // 20ms快速测距
    Serial.println("VL53L0X OK");
  }

  delay(1200);
}

// ================= 7. loop =================
void loop() {
  unsigned long now = millis();

  // 1. 电位器调节湿度阈值：15% ~ 60%
  int potRaw = analogRead(POT_PIN);
  HUM_THRESHOLD = 15.0 + (potRaw / 4095.0) * 45.0;

  // 2. 每2秒读DHT22（带一次重试）
  if (now - lastDhtRead >= 2000) {
    lastDhtRead = now;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (isnan(h) || isnan(t)) {
      delay(30);
      h = dht.readHumidity();
      t = dht.readTemperature();
    }
    if (!isnan(h) && !isnan(t)) {
      currentHum = h;
      currentTemp = t;
      dhtHasValid = true;
    }
  }

  // 3. 每100ms读一次激光测距，并对最近5次有效距离取滑动平均
  if (loxOK && now - lastLoxRead >= 100) {
    lastLoxRead = now;
    VL53L0X_RangingMeasurementData_t measure;
    lox.rangingTest(&measure, false);
    if (measure.RangeStatus != 4) {
      updateAverageDistance(measure.RangeMilliMeter);
    } else {
      currentDist = 9999;
    }
  }

  bool chipPresent = readChipPresent();
  bool chipMissing = !chipPresent;

  bool humAlarm  = dhtHasValid && (currentHum > HUM_THRESHOLD);
  bool tempAlarm = dhtHasValid && (currentTemp > TEMP_THRESHOLD);

  bool actuatorOn = false;
  const char* stateStr = "STATUS: OK";
  uint8_t r = 0, g = 0, b = 0;
  bool buzzerEnable = false;
  unsigned long buzzerPeriod = 500;

  // 优先级：温湿度超限(开风扇) > 激光异常 > 缺片/未到位 > DHT异常 > 正常
  if (humAlarm || tempAlarm) {
    actuatorOn = true;                 // 继电器吸合，风扇转
    stateStr = humAlarm ? "ALARM: HUMID" : "ALARM: TEMP";
    r = 255; g = 0; b = 0;             // 红灯
    buzzerEnable = true;
    buzzerPeriod = 300;                // 快响
  } else if (!loxOK) {
    actuatorOn = false;
    stateStr = "LOX ERROR";
    r = 0; g = 0; b = 255;             // 蓝灯
    buzzerEnable = false;
  } else if (chipMissing) {
    actuatorOn = false;
    stateStr = "NG: NO CHIP";
    r = 255; g = 180; b = 0;           // 黄灯
    buzzerEnable = true;
    buzzerPeriod = 800;                // 慢响
  } else if (!dhtHasValid) {
    actuatorOn = false;
    stateStr = "DHT22 ERROR";
    r = 0; g = 0; b = 255;             // 蓝灯
    buzzerEnable = false;
  } else {
    actuatorOn = false;
    stateStr = "STATUS: OK";
    r = 0; g = 255; b = 0;             // 绿灯
    buzzerEnable = false;
  }

  // 4. 执行器联动
  setActuator(actuatorOn);
  setColor(r, g, b);
  updateBuzzer(buzzerEnable, buzzerPeriod);

  // 5. 刷新OLED
  if (now - lastOledUpdate >= 250) {
    lastOledUpdate = now;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    if (dhtHasValid) {
      display.print("T:");
      display.print(currentTemp, 1);
      display.print("C H:");
      display.print(currentHum, 1);
      display.println("%");
    } else {
      display.println("DHT22 READ ERR");
    }

    display.setCursor(0, 16);
    display.print("Dist:");
    display.print(currentDist);
    display.print("mm ");
    display.println(chipPresent ? "OK" : "NG");

    display.setCursor(0, 32);
    display.print("TH:");
    display.print(HUM_THRESHOLD, 0);
    display.print("% Act:");
    display.println(actuatorOn ? "ON" : "OFF");

    display.setCursor(0, 48);
    display.println(stateStr);

    display.display();
  }

  // 6. 串口调试输出
  if (now - lastSerialPrint >= 500) {
    lastSerialPrint = now;
    Serial.print("T=");
    Serial.print(currentTemp, 1);
    Serial.print(" H=");
    Serial.print(currentHum, 1);
    Serial.print(" Dist=");
    Serial.print(currentDist);
    Serial.print(" TH=");
    Serial.print(HUM_THRESHOLD, 0);
    Serial.print(" POT=");
    Serial.print(potRaw);
    Serial.print(" Chip=");
    Serial.print(chipPresent);
    Serial.print(" Act=");
    Serial.println(actuatorOn);
  }
}
