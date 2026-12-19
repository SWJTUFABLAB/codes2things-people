/*
 * USB 智能风扇 - 130 电机 + 红扇叶 + L298N
 * ESP32-S2 Mini / Wild IDE
 *
 * 接线:
 *   IR OUT    -> GPIO4
 *   Button    -> GPIO5 (另一端 GND)
 *   L298N IN1 -> GPIO6
 *   L298N IN2 -> GPIO7
 *   L298N ENA -> GPIO8 (PWM)
 *   DHT11 DATA-> GPIO9
 *   LED       -> GPIO10 (220Ω 到 GND)
 *
 * 电源:
 *   USB 5V -> ESP32 5V
 *   ESP32 5V -> L298N 12V 和 L298N 5V
 *   拔掉 L298N 5V-EN 跳帽
 *   所有 GND 共地
 */

#include <DHT.h>

#define PIN_IR    4
#define PIN_BTN   5
#define PIN_IN1   6
#define PIN_IN2   7
#define PIN_ENA   8
#define PIN_DHT   9
#define PIN_LED   10

#define FAN_KICK  200      // 起步占空比，转不动可改 255
#define FAN_DUTY  255      // 运行占空比
#define TEMP_ON   32.0     // 高于 32°C 开
#define TEMP_OFF  30.0     // 低于 30°C 关

DHT dht(PIN_DHT, DHT11);

enum Mode { MODE_GESTURE, MODE_AUTO, MODE_OFF };
Mode mode = MODE_GESTURE;
bool fanOn = false;
bool dhtOk = true;

uint32_t lastDHTCheck = 0;
uint32_t lastIR = 0;
uint32_t lastBtn = 0;
uint32_t lastFanUpdate = 0;

bool lastIRState = HIGH;
bool lastBtnState = HIGH;
int fanDuty = 0;

void fanWrite(uint8_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_ENA, duty);
#else
  ledcWrite(0, duty);
#endif
}

void printMode() {
  Serial.print("[MODE] ");
  if (mode == MODE_GESTURE) Serial.println("GESTURE");
  else if (mode == MODE_AUTO) Serial.println("AUTO");
  else Serial.println("OFF");
}

void nextMode() {
  if (mode == MODE_GESTURE) mode = MODE_AUTO;
  else if (mode == MODE_AUTO) mode = MODE_OFF;
  else mode = MODE_GESTURE;

  if (mode == MODE_OFF) fanOn = false;
  printMode();

  // 模式提示：1/2/3 次短闪
  for (int i = 0; i <= (int)mode; i++) {
    digitalWrite(PIN_LED, HIGH);
    delay(70);
    digitalWrite(PIN_LED, LOW);
    delay(70);
  }
}

void updateButton() {
  bool s = digitalRead(PIN_BTN);
  if (s == LOW && lastBtnState == HIGH && millis() - lastBtn > 250) {
    lastBtn = millis();
    nextMode();
  }
  lastBtnState = s;
}

void updateIR() {
  bool s = digitalRead(PIN_IR);  // 大多数模块：检测到手时 LOW
  if (mode == MODE_GESTURE && s == LOW && lastIRState == HIGH && millis() - lastIR > 600) {
    lastIR = millis();
    fanOn = !fanOn;
    Serial.print("[IR] fan=");
    Serial.println(fanOn ? "ON" : "OFF");
  }
  lastIRState = s;
}

void updateDHT() {
  if (millis() - lastDHTCheck < 2000) return;
  lastDHTCheck = millis();

  float t = dht.readTemperature();
  if (isnan(t)) {
    dhtOk = false;
    Serial.println("[DHT] read failed");
    if (mode == MODE_AUTO) fanOn = false;
    return;
  }

  dhtOk = true;
  Serial.print("[TEMP] ");
  Serial.println(t, 1);

  if (mode == MODE_AUTO) {
    if (t >= TEMP_ON) fanOn = true;
    if (t <= TEMP_OFF) fanOn = false;
  }
}

void updateFan() {
  if (millis() - lastFanUpdate < 20) return;
  lastFanUpdate = millis();

  if (mode == MODE_OFF) fanOn = false;

  int target = fanOn ? FAN_DUTY : 0;

  if (target > 0 && fanDuty == 0) {
    fanDuty = FAN_KICK;
  } else if (target > fanDuty) {
    fanDuty += 8;
    if (fanDuty > target) fanDuty = target;
  } else if (target < fanDuty) {
    fanDuty -= 8;
    if (fanDuty < target) fanDuty = target;
  }

  if (fanDuty < 0) fanDuty = 0;
  fanWrite((uint8_t)fanDuty);
  digitalWrite(PIN_LED, fanOn ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(PIN_IR, INPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_ENA, OUTPUT);
  pinMode(PIN_LED, OUTPUT);

  digitalWrite(PIN_LED, LOW);
  digitalWrite(PIN_IN1, HIGH);
  digitalWrite(PIN_IN2, LOW);
  digitalWrite(PIN_ENA, LOW);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_ENA, 20000, 8);
#else
  ledcSetup(0, 20000, 8);
  ledcAttachPin(PIN_ENA, 0);
#endif
  fanWrite(0);

  dht.begin();

  Serial.println("USB Fan ready");
  printMode();
}

void loop() {
  updateButton();
  updateIR();
  updateDHT();
  updateFan();
}