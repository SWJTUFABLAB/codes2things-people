// 温湿度监测报警器（ESP32-S2 Mini + DHT11 + OLED + 有源蜂鸣器）
// 开发板：LOLIN S2 Mini，USB CDC On Boot = Enabled
// 依赖库：Adafruit GFX / Adafruit SSD1306 / Adafruit BusIO
//         DHT sensor library / Adafruit Unified Sensor

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// ================= 引脚 =================
#define I2C_SDA     33
#define I2C_SCL     35
#define OLED_ADDR   0x3C      // 黑屏时可改试 0x3D
#define DHT_PIN     7
#define BUZZER_PIN  4

// ================= 报警阈值（按需修改） =================
const float TEMP_HIGH = 30.0;  // 温度上限 ℃
const float TEMP_LOW  = 10.0;  // 温度下限 ℃
const float HUMI_HIGH = 70.0;  // 湿度上限 %
const float HUMI_LOW  = 20.0;  // 湿度下限 %

Adafruit_SSD1306 display(128, 64, &Wire, -1);
DHT dht(DHT_PIN, DHT11);

unsigned long lastMs = 0;

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 2000) delay(10);  // 等 USB 串口就绪

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);       // 有源蜂鸣器高电平触发，默认关闭

  Wire.begin(I2C_SDA, I2C_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed: check SDA/SCL/address");
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  dht.begin();
}

void loop() {
  if (millis() - lastMs < 2000) return;   // DHT11 采样间隔 2s
  lastMs = millis();

  float t = dht.readTemperature();
  float h = dht.readHumidity();
  bool valid = !isnan(t) && !isnan(h);

  bool tempAlarm = valid && (t > TEMP_HIGH || t < TEMP_LOW);
  bool humiAlarm = valid && (h > HUMI_HIGH || h < HUMI_LOW);
  digitalWrite(BUZZER_PIN, (tempAlarm || humiAlarm) ? HIGH : LOW);

  Serial.printf("T=%.1fC H=%.1f%%\n", t, h);

  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("DHT11 Monitor");

  display.setTextSize(2);
  display.setCursor(0, 14);
  display.print("T:");
  if (valid) display.print(t, 1); else display.print("--.-");
  display.print(" C");

  display.setCursor(0, 36);
  display.print("H:");
  if (valid) display.print(h, 1); else display.print("--.-");
  display.print(" %");

  display.setTextSize(1);
  display.setCursor(0, 56);
  if (!valid)                      display.print("Sensor error");
  else if (tempAlarm && humiAlarm) display.print("ALARM: TEMP+HUMI");
  else if (tempAlarm)              display.print("ALARM: TEMPERATURE");
  else if (humiAlarm)              display.print("ALARM: HUMIDITY");
  else                             display.print("Status: NORMAL");

  display.display();
}
