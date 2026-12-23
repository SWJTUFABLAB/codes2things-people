#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_SH110X.h>
#include <DHT.h>
#include "driver/gpio.h"
#include "config.h"
#include "web_ui.h"

WebServer server(80);
Preferences prefs;
DHT dht(Config::DHT_PIN, DHT22);
TwoWire oledBus0(0), oledBus1(1);
Adafruit_SSD1306 ssd0(128, 64, &oledBus0, -1), ssd1(128, 64, &oledBus1, -1);
Adafruit_SH1106G sh0(128, 64, &oledBus0, -1), sh1(128, 64, &oledBus1, -1);
bool oledSH[2] = {false, false};
bool oledOnline[2] = {false, false};
uint8_t oledAddress[2] = {0, 0};
bool enabled = false, controlLost = false, fault = false;
int servoCurrent[Config::SERVO_COUNT] = {90, 90, 90, 90};
int servoTarget[Config::SERVO_COUNT] = {90, 90, 90, 90};
bool servoAttached[Config::SERVO_COUNT] = {false, false, false, false};
float temperature = NAN, humidity = NAN;
uint32_t lastGoodSensor = 0, lastSensorAttempt = 0, lastHeartbeatMs = 0;
bool lastSensorOK = false;

hw_timer_t *stepTimer = nullptr;
portMUX_TYPE stepMux = portMUX_INITIALIZER_UNLOCKED;
volatile int32_t basePosition = 0, remaining = 0;
volatile int direction = 1;
volatile uint32_t timerTicks = 0, heartbeatTick = 0, pulseCountdown = 0;
volatile uint32_t periodTicks = 1000, moveDeadline = 0;
volatile bool pulseHigh = false, stepEnabled = false, isrTimedOut = false;
int requestedSpeed = Config::BASE_DEFAULT_SPEED;
float currentSpeed = Config::BASE_MIN_SPEED;

// A hardware timer generates steps independently of OLED / HTTP refreshes.
void ARDUINO_ISR_ATTR stepISR() {
  portENTER_CRITICAL_ISR(&stepMux);
  timerTicks = timerTicks + 1;
  if (pulseHigh) {
    gpio_set_level((gpio_num_t)Config::STEP_PIN, 0);
    pulseHigh = false;
  }
  if (stepEnabled && uint32_t(timerTicks - heartbeatTick) >
      Config::HEARTBEAT_TIMEOUT_MS * (1000 / Config::TIMER_US)) {
    remaining = 0;
    isrTimedOut = true;
  }
  if (stepEnabled && remaining > 0) {
    if (int32_t(timerTicks - moveDeadline) >= 0) {
      remaining = 0;
    } else if (pulseCountdown > 0) {
      pulseCountdown = pulseCountdown - 1;
    } else {
      int32_t next = basePosition + direction;
      if (next < Config::BASE_MIN || next > Config::BASE_MAX) {
        remaining = 0;
      } else {
        gpio_set_level((gpio_num_t)Config::STEP_PIN, 1);
        pulseHigh = true;
        basePosition = next;
        remaining = remaining - 1;
        pulseCountdown = periodTicks - 1;
      }
    }
  }
  portEXIT_CRITICAL_ISR(&stepMux);
}

void stopAll() {
  portENTER_CRITICAL(&stepMux);
  remaining = 0;
  pulseHigh = false;
  gpio_set_level((gpio_num_t)Config::STEP_PIN, 0);
  portEXIT_CRITICAL(&stepMux);
  for (int i = 0; i < Config::SERVO_COUNT; ++i) servoTarget[i] = servoCurrent[i];
  currentSpeed = Config::BASE_MIN_SPEED;
}

void releaseAll() {
  stopAll();
  portENTER_CRITICAL(&stepMux);
  stepEnabled = false;
  portEXIT_CRITICAL(&stepMux);
  digitalWrite(Config::ENABLE_PIN, HIGH);
  for (int i = 0; i < Config::SERVO_COUNT; ++i) {
    if (servoAttached[i]) ledcDetach(Config::SERVO_PINS[i]);
    servoAttached[i] = false;
    pinMode(Config::SERVO_PINS[i], OUTPUT);
    digitalWrite(Config::SERVO_PINS[i], LOW);
  }
  enabled = false;
  controlLost = false;
}

void writeServo(int id) {
  uint32_t pulse = map(servoCurrent[id], 0, 180,
                       Config::SERVO_MIN_US, Config::SERVO_MAX_US);
  uint32_t duty = (uint64_t(pulse) * ((1UL << Config::SERVO_RESOLUTION) - 1)) / 20000;
  ledcWrite(Config::SERVO_PINS[id], duty);
}

void heartbeat() {
  lastHeartbeatMs = millis();
  portENTER_CRITICAL(&stepMux);
  heartbeatTick = timerTicks;
  portEXIT_CRITICAL(&stepMux);
}

void jsonReply(int code, const String &body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json; charset=utf-8", body);
}
void ok() { jsonReply(200, "{\"ok\":true}"); }
void fail(int code, const char *why) {
  jsonReply(code, String("{\"ok\":false,\"error\":\"") + why + "\"}");
}
bool intArg(const char *name, long low, long high, long &out) {
  if (!server.hasArg(name)) return false;
  String value = server.arg(name);
  if (value.length() == 0 || value.length() > 10) return false;
  char *end = nullptr;
  out = strtol(value.c_str(), &end, 10);
  return end != value.c_str() && *end == '\0' && out >= low && out <= high;
}
bool readyToMove() {
  if (fault) { fail(503, "输出初始化失败，请检查串口"); return false; }
  if (!enabled || controlLost) { fail(409, "请先启用控制"); return false; }
  return true;
}

bool sensorValid() {
  return lastSensorOK && uint32_t(millis() - lastGoodSensor) <= Config::SENSOR_STALE_MS;
}
bool environmentOK() {
  return sensorValid() && temperature >= 18 && temperature <= 30 && humidity >= 30 && humidity <= 70;
}
String statusJSON() {
  int32_t pos, left;
  portENTER_CRITICAL(&stepMux);
  pos = basePosition; left = remaining;
  portEXIT_CRITICAL(&stepMux);
  String j; j.reserve(850);
  j = "{\"version\":\""; j += Config::VERSION;
  j += "\",\"enabled\":"; j += enabled ? "true" : "false";
  j += ",\"control_lost\":"; j += controlLost ? "true" : "false";
  j += ",\"fault\":"; j += fault ? "true" : "false";
  j += ",\"sensor_valid\":"; j += sensorValid() ? "true" : "false";
  j += ",\"environment_ok\":"; j += environmentOK() ? "true" : "false";
  j += ",\"temperature\":"; j += sensorValid() ? String(temperature, 1) : "null";
  j += ",\"humidity\":"; j += sensorValid() ? String(humidity, 1) : "null";
  j += ",\"sensor_age_ms\":"; j += lastGoodSensor ? String(uint32_t(millis()-lastGoodSensor)) : "null";
  j += ",\"base\":{\"position\":"; j += pos;
  j += ",\"driver\":\""; j += Config::DRIVER; j += '"';
  j += ",\"enable_pin\":"; j += digitalRead(Config::ENABLE_PIN);
  j += ",\"remaining\":"; j += left;
  j += ",\"speed\":"; j += requestedSpeed;
  j += "},\"servos\":[";
  for (int i = 0; i < Config::SERVO_COUNT; ++i) {
    if (i) j += ',';
    j += "{\"current\":"; j += servoCurrent[i];
    j += ",\"target\":"; j += servoTarget[i]; j += '}';
  }
  j += "],\"oled\":[";
  for (int i = 0; i < 2; ++i) {
    if (i) j += ',';
    j += "{\"online\":"; j += oledOnline[i] ? "true" : "false";
    j += ",\"controller\":\""; j += oledSH[i] ? "SH1106" : "SSD1306";
    j += "\",\"address\":\"0x"; j += String(oledAddress[i], HEX); j += "\"}";
  }
  j += "],\"ip\":\""; j += WiFi.softAPIP().toString();
  j += "\",\"clients\":"; j += WiFi.softAPgetStationNum();
  j += ",\"servo_count\":"; j += Config::SERVO_COUNT;
  j += ",\"uptime_ms\":"; j += millis(); j += '}';
  return j;
}

void setupRoutes() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", WEB_UI);
  });
  server.on("/api/status", HTTP_GET, []() { jsonReply(200, statusJSON()); });
  server.on("/api/heartbeat", HTTP_POST, []() { heartbeat(); ok(); });
  server.on("/api/enable", HTTP_POST, []() {
    if (fault) { fail(503, "输出初始化失败"); return; }
    stopAll();
    heartbeat();
    controlLost = false;
    portENTER_CRITICAL(&stepMux);
    isrTimedOut = false;
    portEXIT_CRITICAL(&stepMux);
    for (int i = 0; i < Config::SERVO_COUNT; ++i) {
      if (!servoAttached[i]) {
        servoAttached[i] = ledcAttach(Config::SERVO_PINS[i], 50, Config::SERVO_RESOLUTION);
        if (!servoAttached[i]) {
          fault = true; releaseAll(); fail(503, "舵机 PWM 初始化失败"); return;
        }
      }
      writeServo(i);
    }
    digitalWrite(Config::ENABLE_PIN, LOW);
    portENTER_CRITICAL(&stepMux);
    stepEnabled = true;
    portEXIT_CRITICAL(&stepMux);
    enabled = true; ok();
  });
  server.on("/api/release", HTTP_POST, []() { releaseAll(); ok(); });
  server.on("/api/stop", HTTP_POST, []() { stopAll(); ok(); });
  server.on("/api/base", HTTP_POST, []() {
    if (!readyToMove()) return;
    long steps, speed;
    if (!intArg("steps", -100, 100, steps) || steps == 0 ||
        !intArg("speed", Config::BASE_MIN_SPEED, Config::BASE_MAX_SPEED, speed)) {
      fail(400, "步数须为非零整数 -100～100，速度须为 20～300"); return;
    }
    portENTER_CRITICAL(&stepMux);
    bool busy = remaining != 0;
    bool inRange = (basePosition + steps >= Config::BASE_MIN && basePosition + steps <= Config::BASE_MAX);
    portEXIT_CRITICAL(&stepMux);
    if (busy) { fail(409, "底座正在运动，请先停止或等待完成"); return; }
    if (!inRange) { fail(400, "超过软件范围 -100～100 步"); return; }
    heartbeat();
    requestedSpeed = speed; currentSpeed = Config::BASE_MIN_SPEED;
    digitalWrite(Config::DIR_PIN, steps > 0 ? HIGH : LOW);
    portENTER_CRITICAL(&stepMux);
    direction = steps > 0 ? 1 : -1;
    pulseCountdown = Config::DIR_SETUP_TICKS;
    periodTicks = 1000000 / (Config::TIMER_US * Config::BASE_MIN_SPEED);
    moveDeadline = timerTicks + 10 * (1000000 / Config::TIMER_US);
    remaining = labs(steps);
    portEXIT_CRITICAL(&stepMux);
    ok();
  });
  server.on("/api/servo", HTTP_POST, []() {
    if (!readyToMove()) return;
    long id, angle;
    if (!intArg("id", 0, Config::SERVO_COUNT - 1, id) || !intArg("angle", 0, 180, angle) ||
        angle < Config::SERVO_MIN[id] || angle > Config::SERVO_MAX[id]) {
      fail(400, "舵机编号须为 0～3（大臂/中臂/小臂/爪子），角度须在该舵机允许范围内"); return;
    }
    heartbeat(); servoTarget[id] = angle; ok();
  });
  server.on("/api/zero", HTTP_POST, []() {
    portENTER_CRITICAL(&stepMux);
    bool moving = remaining != 0;
    if (!moving) basePosition = 0;
    portEXIT_CRITICAL(&stepMux);
    if (moving) fail(409, "底座运动时不能标零"); else ok();
  });
  server.on("/api/display", HTTP_POST, []() {
    long first, second;
    if (!intArg("first", 0, 1, first) || !intArg("second", 0, 1, second)) {
      fail(400, "屏幕类型参数无效"); return;
    }
    prefs.putBool("sh0", first); prefs.putBool("sh1", second); ok();
  });
  server.onNotFound([]() { fail(404, "接口不存在"); });
  server.begin();
}

void beginDisplays() {
  TwoWire *buses[2] = {&oledBus0, &oledBus1};
  for (int i = 0; i < 2; ++i) {
    oledSH[i] = prefs.getBool(i == 0 ? "sh0" : "sh1", false);
    if (!buses[i]->begin(Config::OLED_SDA[i], Config::OLED_SCL[i], 100000)) continue;
    buses[i]->setTimeOut(10);
    for (uint8_t address : {uint8_t(0x3c), uint8_t(0x3d)}) {
      buses[i]->beginTransmission(address);
      if (buses[i]->endTransmission() == 0) { oledAddress[i] = address; break; }
    }
    if (!oledAddress[i]) continue;
    if (oledSH[i]) {
      Adafruit_SH1106G &d = i == 0 ? sh0 : sh1;
      oledOnline[i] = d.begin(oledAddress[i], false);
    } else {
      Adafruit_SSD1306 &d = i == 0 ? ssd0 : ssd1;
      oledOnline[i] = d.begin(SSD1306_SWITCHCAPVCC, oledAddress[i], false, false);
    }
  }
}

void drawDisplay(int index) {
  if (!oledOnline[index]) return;
  Adafruit_GFX *g;
  if (oledSH[index]) {
    Adafruit_SH1106G &d = index == 0 ? sh0 : sh1;
    d.clearDisplay(); g = &d;
  } else {
    Adafruit_SSD1306 &d = index == 0 ? ssd0 : ssd1;
    d.clearDisplay(); g = &d;
  }
  g->setTextSize(1); g->setTextColor(1); g->setCursor(0, 0);
  if (index == 0) {
    g->println("TEMP / HUMIDITY");
    if (sensorValid()) {
      g->printf("Temp: %.1f C\nRH:   %.1f %%\n", temperature, humidity);
      g->println(environmentOK() ? "Status: NORMAL" : "Status: CHECK RANGE");
    } else {
      g->println("Temp: -- C\nRH:   -- %\nDHT22: WAIT / ERROR");
    }
    g->println("AP: RobotArm-S2Mini");
    g->println("IP: 192.168.4.1");
  } else {
    int32_t pos, left;
    portENTER_CRITICAL(&stepMux); pos = basePosition; left = remaining; portEXIT_CRITICAL(&stepMux);
    g->println(fault ? "FAULT" : !enabled ? "OUTPUTS OFF" : controlLost ? "LINK LOST / HOLD" : "MOTOR COMMAND STATUS");
    g->printf("Base: %ld %s\n", long(pos), !enabled ? "OFF" : left ? "MOVE" : "HOLD");
    const char *names[] = {"Shoulder", "Mid arm", "Forearm", "Gripper"};
    for (int i = 0; i < Config::SERVO_COUNT; ++i)
      g->printf("%s:%3d>%3d %s\n", names[i], servoCurrent[i], servoTarget[i], !enabled ? "OFF" : servoCurrent[i] == servoTarget[i] ? "HLD" : "MOV");
    g->println("Position: commanded");
  }
  if (oledSH[index]) (index == 0 ? sh0 : sh1).display();
  else (index == 0 ? ssd0 : ssd1).display();
}

void updateMotion() {
  static uint32_t lastUpdate = 0;
  uint32_t now = millis();
  if (enabled && !controlLost && (isrTimedOut || uint32_t(now - lastHeartbeatMs) > Config::HEARTBEAT_TIMEOUT_MS)) {
    stopAll(); controlLost = true;
    Serial.println("EVENT control_timeout: holding; enable required");
  }
  if (now - lastUpdate < Config::SERVO_INTERVAL_MS) return;
  uint32_t dt = min(uint32_t(now - lastUpdate), uint32_t(50)); lastUpdate = now;
  if (!enabled || controlLost) return;
  for (int i = 0; i < Config::SERVO_COUNT; ++i) {
    if (servoCurrent[i] == servoTarget[i]) continue;
    servoCurrent[i] += servoTarget[i] > servoCurrent[i] ? 1 : -1;
    writeServo(i);
  }
  int32_t left;
  portENTER_CRITICAL(&stepMux); left = remaining; portEXIT_CRITICAL(&stepMux);
  if (left > 0) {
    float stoppingSpeed = sqrtf(2.0f * Config::BASE_ACCELERATION * left);
    float goal = min(float(requestedSpeed), max(float(Config::BASE_MIN_SPEED), stoppingSpeed));
    float increment = Config::BASE_ACCELERATION * dt / 1000.0f;
    if (currentSpeed < goal) currentSpeed = min(goal, currentSpeed + increment);
    else currentSpeed = max(goal, currentSpeed - increment);
    uint32_t nextPeriod = lroundf(1000000.0f / (Config::TIMER_US * currentSpeed));
    portENTER_CRITICAL(&stepMux); periodTicks = nextPeriod; portEXIT_CRITICAL(&stepMux);
  }
}

void updateSensor() {
  if (millis() - lastSensorAttempt < Config::SENSOR_INTERVAL_MS) return;
  // Adafruit DHT masks interrupts for ~4 ms. Do not sample while STEP is active.
  portENTER_CRITICAL(&stepMux);
  bool moving = remaining != 0 || pulseHigh;
  portEXIT_CRITICAL(&stepMux);
  if (moving) return;
  lastSensorAttempt = millis();
  float h = dht.readHumidity(), t = dht.readTemperature();
  lastSensorOK = isfinite(h) && isfinite(t) && h >= 0 && h <= 100 && t >= -40 && t <= 80;
  if (lastSensorOK) { humidity = h; temperature = t; lastGoodSensor = millis(); }
}

void updateSerial() {
  static String command;
  int budget = 100;
  while (Serial.available() && --budget) {
    char ch = Serial.read();
    if (ch == '\n') {
      command.trim();
      if (command == "STATUS") Serial.println(statusJSON());
      else if (command == "STOP") { stopAll(); Serial.println("OK STOP"); }
      else if (command == "HELP") Serial.println("STATUS | STOP | HELP (115200 baud)");
      command = "";
    } else if (ch != '\r') {
      if (command.length() < 40) command += ch;
      else command = "";
    }
  }
}

void setup() {
  // Preload output latch, then acquire GPIO ownership before digitalWrite.
  // External ENABLE pull-up keeps the driver disabled during reset/boot.
  gpio_set_level((gpio_num_t)Config::ENABLE_PIN, 1);
  pinMode(Config::ENABLE_PIN, OUTPUT); digitalWrite(Config::ENABLE_PIN, HIGH);
  pinMode(Config::STEP_PIN, OUTPUT); digitalWrite(Config::STEP_PIN, LOW);
  pinMode(Config::DIR_PIN, OUTPUT); digitalWrite(Config::DIR_PIN, LOW);
  if (digitalRead(Config::ENABLE_PIN) != HIGH) fault = true;
  for (int i = 0; i < Config::SERVO_COUNT; ++i) {
    pinMode(Config::SERVO_PINS[i], OUTPUT); digitalWrite(Config::SERVO_PINS[i], LOW);
    servoCurrent[i] = servoTarget[i] = Config::SERVO_START[i];
  }
  Serial.begin(115200);
  prefs.begin("arm-s2-v1", false);
  dht.begin();
  beginDisplays();
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(Config::AP_SSID, Config::AP_PASSWORD, 6, false, 1)) fault = true;
  stepTimer = timerBegin(1000000);
  if (stepTimer) { timerAttachInterrupt(stepTimer, &stepISR); timerAlarm(stepTimer, Config::TIMER_US, true, 0); }
  else fault = true;
  heartbeat();
  setupRoutes();
  Serial.printf("\nROBOT_ARM_READY version=%s chip=%s\n", Config::VERSION, ESP.getChipModel());
  Serial.printf("AP=%s IP=%s; outputs=OFF; base bounds=%d..%d\n", Config::AP_SSID, WiFi.softAPIP().toString().c_str(), Config::BASE_MIN, Config::BASE_MAX);
  Serial.println(statusJSON());
  drawDisplay(0); drawDisplay(1);
}

void loop() {
  updateMotion();
  server.handleClient();
  updateMotion();
  updateSerial();
  updateSensor();
  static uint32_t lastDisplay = 0;
  if (millis() - lastDisplay >= 700) {
    lastDisplay = millis(); drawDisplay(0); drawDisplay(1);
  }
  delay(1);
}
