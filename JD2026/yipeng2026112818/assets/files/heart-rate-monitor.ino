/*
 * 基于 ESP32-S3 + MAX30102 的心率/血氧监测仪
 *
 * 硬件接线：
 *   MAX30102：VIN->3V3  GND->GND  SDA->GPIO8  SCL->GPIO9  INT 不接
 *   OLED    ：VCC->3V3  GND->GND  SDA->GPIO8  SCL->GPIO9
 *   蜂鸣器  ：VCC->3V3  GND->GND  I/O->GPIO4
 *
 * 所需库：
 *   SparkFun MAX3010x Pulse and Proximity Sensor Library
 *   U8g2
 *
 * 声明：本程序仅供教学演示，不能作为医疗设备使用。
 */

#include <Wire.h>
#include <U8g2lib.h>
#include "MAX30105.h"
#include "spo2_algorithm.h"

// ---------------- 引脚 ----------------
const int I2C_SDA = 8;
const int I2C_SCL = 9;
const int BUZZER_PIN = 4;

// 有源蜂鸣器：高电平响。低电平触发模块请把这两个值互换
const int BUZZER_ON  = HIGH;
const int BUZZER_OFF = LOW;

// ---------------- 参数 ----------------
const int SAMPLE_COUNT = 100;          // 采样点数
const uint32_t FINGER_THRESHOLD = 50000; // 判断手指是否放上
const int ALARM_HIGH = 120;           // 心率过高报警（BPM）
const int ALARM_LOW  = 50;            // 心率过低报警（BPM）

// ---------------- 对象 ----------------
MAX30105 sensor;
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

// ---------------- 数据 ----------------
uint32_t irBuffer[SAMPLE_COUNT];
uint32_t redBuffer[SAMPLE_COUNT];

int32_t spo2 = 0;
int8_t  validSPO2 = 0;
int32_t heartRate = 0;
int8_t  validHeartRate = 0;

bool alarmActive = false;

// ---------------- 蜂鸣器服务 ----------------
void serviceBuzzer() {
  if (alarmActive) {
    digitalWrite(BUZZER_PIN, ((millis() / 150) % 2) ? BUZZER_ON : BUZZER_OFF);
  } else {
    digitalWrite(BUZZER_PIN, BUZZER_OFF);
  }
}

// ---------------- 采集样本 ----------------
void readSamples(int start, int count) {
  for (int i = start; i < start + count; i++) {
    while (sensor.available() == false) {
      sensor.check();
      serviceBuzzer();
    }
    redBuffer[i] = sensor.getRed();
    irBuffer[i] = sensor.getIR();
    sensor.nextSample();
  }
}

// ---------------- 底部波形 ----------------
void drawWaveform() {
  uint32_t mn = irBuffer[0], mx = irBuffer[0];
  for (int i = 1; i < SAMPLE_COUNT; i++) {
    if (irBuffer[i] < mn) mn = irBuffer[i];
    if (irBuffer[i] > mx) mx = irBuffer[i];
  }
  uint32_t span = mx - mn;
  if (span < 2000) span = 2000;

  int prevX = 0;
  int prevY = 63 - (int)((irBuffer[0] - mn) * 22UL / span);
  for (int i = 1; i < SAMPLE_COUNT; i++) {
    int x = (int)((long)i * 127 / (SAMPLE_COUNT - 1));
    int y = 63 - (int)((irBuffer[i] - mn) * 22UL / span);
    oled.drawLine(prevX, prevY, x, y);
    prevX = x;
    prevY = y;
  }
}

// ---------------- OLED 显示 ----------------
void updateOled(bool finger) {
  oled.clearBuffer();

  // 第一行：心率
  oled.setFont(u8g2_font_ncenB14_tr);
  oled.setCursor(0, 16);
  if (!finger) {
    oled.print("No finger");
  } else {
    oled.print("HR:");
    if (validHeartRate) oled.print(heartRate);
    else oled.print("--");
  }

  // 第二行：血氧 + 原始IR
  oled.setFont(u8g2_font_6x10_tr);
  oled.setCursor(0, 28);
  oled.print("SpO2:");
  if (finger && validSPO2) {
    oled.print(spo2);
    oled.print("%");
  } else {
    oled.print("--");
  }
  oled.setCursor(64, 28);
  oled.print("IR:");
  oled.print(irBuffer[SAMPLE_COUNT - 1]);

  // 第三行：状态
  oled.setCursor(0, 39);
  if (!finger) {
    oled.print("Put finger here");
  } else if (alarmActive) {
    oled.print("HR ALERT!");
  } else {
    oled.print("Measuring...");
  }

  // 底部波形
  drawWaveform();

  oled.sendBuffer();
}

// ---------------- setup ----------------
void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, BUZZER_OFF);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);

  // 如果扫描到 OLED 地址是 0x3D，取消下面这行注释（放在 begin 之前）
  // oled.setI2CAddress(0x3D << 1);
  oled.begin();

  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tr);
  oled.drawStr(8, 24, "Starting MAX30102...");
  oled.sendBuffer();

  if (!sensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 not found. Check wiring!");
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x10_tr);
    oled.drawStr(8, 24, "MAX30102 ERROR");
    oled.drawStr(8, 38, "Check wiring!");
    oled.sendBuffer();
    while (true) delay(1000);
  }

  // LED亮度、平均次数、led模式(2=红+红外)、采样率、脉宽、量程
  sensor.setup(60, 4, 2, 100, 411, 4096);
  Serial.println("MAX30102 OK");

  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tr);
  oled.drawStr(8, 24, "Place finger...");
  oled.drawStr(8, 38, "Measuring ~5s");
  oled.sendBuffer();
}

// ---------------- loop ----------------
void loop() {
  // 先采满 100 个样本
  readSamples(0, SAMPLE_COUNT);

  while (true) {
    maxim_heart_rate_and_oxygen_saturation(
        irBuffer, SAMPLE_COUNT, redBuffer,
        &spo2, &validSPO2, &heartRate, &validHeartRate);

    bool finger = (irBuffer[SAMPLE_COUNT - 1] > FINGER_THRESHOLD);
    alarmActive = finger && validHeartRate &&
                  (heartRate > ALARM_HIGH || heartRate < ALARM_LOW);
    serviceBuzzer();

    Serial.print("HR=");
    Serial.print(validHeartRate ? heartRate : 0);
    Serial.print("  SpO2=");
    Serial.print(validSPO2 ? spo2 : 0);
    Serial.print("  IR=");
    Serial.println(irBuffer[SAMPLE_COUNT - 1]);

    updateOled(finger);

    // 滑动窗口：保留后 75 个，再补 25 个新样本
    for (int i = 25; i < SAMPLE_COUNT; i++) {
      irBuffer[i - 25] = irBuffer[i];
      redBuffer[i - 25] = redBuffer[i];
    }
    readSamples(SAMPLE_COUNT - 25, 25);
  }
}