/*
 * 湿法清洗槽（Wet Bench）主控固件 —— ESP32-S2
 * 课程：从代码到实物：DIY 半导体设备 · 中期创客项目
 *
 * 行为流程：
 *   按开始键 -> 继电器吸合、12V 水泵注水
 *   -> M03 水位读数到达阈值 -> 停泵、响一声
 *   -> 浸泡 20 秒（模拟 DI 水冲洗）
 *   -> TD 水质传感器读电导率并和阈值比较
 *   -> OLED 显示水质结果；干净响一声 DI WATER OK，超标响三声 RINSE NEEDED
 *   -> 5 秒后回到待机
 *
 * 依赖库（Arduino 库管理器安装）：
 *   - Adafruit GFX Library
 *   - Adafruit SSD1306
 * 开发板：ESP32S2 Dev Module（需装 esp32 开发板包）
 *
 * 注意：本固件只控制清水/淡盐水演示，不接触任何化学药液。
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ===================== 现场标定后回填的参数 =====================
// 打开串口监视器（115200）可看到实时 "LEVEL=... TD=..." 数值：
//   1) 记下空盒与目标水位（45 mm）时的 LEVEL 读数，把目标水位对应的值填到 LEVEL_THRESHOLD；
//   2) 记下清水与淡盐水的 TD 读数，取两者中间值填到 TD_THRESHOLD。
static const int  LEVEL_THRESHOLD   = 2102;   // M03 到达目标水位的 ADC 读数（干=4095 / 水碰≈110，取中值 2102）
static const bool LEVEL_TRIGGER_ABOVE = true; // 读数 >= 阈值 视为到位；若模块输出相反改为 false
static const int  TD_THRESHOLD      = 1940;   // 清水/淡盐水 TD 读数中值 1940，高于它判为水脏

// 若领到的是“数字输出”水位模块（只有 HIGH/LOW），把下面改成 1，并把阈值设为 2048 左右
#define LEVEL_SENSOR_DIGITAL 0

static const unsigned long FILL_TIMEOUT_MS  = 20000UL; // 注水超时保护
static const unsigned long SOAK_MS          = 20000UL; // 浸泡 20 秒
static const unsigned long RESULT_HOLD_MS   = 5000UL;  // 结果保持 5 秒
static const unsigned long SERIAL_PERIOD_MS = 500UL;   // 串口打印周期
static const unsigned long DISPLAY_PERIOD_MS = 200UL;  // 屏幕刷新周期

// ===================== 引脚定义（ESP32-S2，避开 GPIO0/3/45/46） =====================
static const int PIN_LEVEL  = 1;   // M03 水位  -> GPIO1（模拟输入；数字模块也可）
static const int PIN_TD     = 2;   // TD 水质   -> GPIO2（模拟输入）
static const int PIN_RELAY  = 4;   // 继电器 IN -> GPIO4
static const int PIN_START  = 5;   // 开始按键（限位开关一端接 GPIO5，一端接 GND）
static const int PIN_SDA    = 8;   // OLED SDA  -> GPIO8
static const int PIN_SCL    = 9;   // OLED SCL  -> GPIO9
static const int PIN_BUZZER = 10;  // 有源蜂鸣器 + -> GPIO10

static const bool RELAY_ACTIVE_HIGH  = true; // 常见 5V 继电器模块为高电平吸合
static const bool BUZZER_ACTIVE_HIGH = true; // 有源蜂鸣器高电平响

// ===================== OLED =====================
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_ADDR     0x3C   // 若一直黑屏：先查 SDA/SCL 是否接反；部分屏换成 0x3D 或 SH1106
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ===================== 状态机 =====================
enum SystemState {
  ST_IDLE,
  ST_FILLING,
  ST_SOAKING,
  ST_RESULT_CLEAN,
  ST_RESULT_DIRTY,
  ST_ERROR
};

SystemState state = ST_IDLE;
unsigned long stateStart = 0;
unsigned long lastDraw = 0;
unsigned long lastSerial = 0;
int  levelRaw = 0;
int  tdRaw = 0;
unsigned long soakLeftSec = 0;
unsigned long resultLeftSec = 0;

// ===================== 基础 IO =====================
void pumpOn()  { digitalWrite(PIN_RELAY, RELAY_ACTIVE_HIGH ? HIGH : LOW); }
void pumpOff() { digitalWrite(PIN_RELAY, RELAY_ACTIVE_HIGH ? LOW : HIGH); }
void buzzerOn()  { digitalWrite(PIN_BUZZER, BUZZER_ACTIVE_HIGH ? HIGH : LOW); }
void buzzerOff() { digitalWrite(PIN_BUZZER, BUZZER_ACTIVE_HIGH ? LOW : HIGH); }

void beep(int times, unsigned int onMs, unsigned int offMs) {
  for (int i = 0; i < times; i++) {
    buzzerOn();
    delay(onMs);
    buzzerOff();
    if (i < times - 1 && offMs > 0) delay(offMs);
  }
}

int readLevel() {
#if LEVEL_SENSOR_DIGITAL
  return (digitalRead(PIN_LEVEL) == HIGH) ? 4095 : 0;
#else
  return analogRead(PIN_LEVEL);
#endif
}

bool levelReached(int raw) {
  return LEVEL_TRIGGER_ABOVE ? (raw >= LEVEL_THRESHOLD) : (raw <= LEVEL_THRESHOLD);
}

int readTdAverage() {
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(PIN_TD);
    delay(5);
  }
  return (int)(sum / 8);
}

// 开始按键：INPUT_PULLUP，按下为 LOW；30 ms 消抖 + 下降沿触发
bool startPressed() {
  static bool lastRaw = false;
  static bool stable = false;
  static unsigned long changedAt = 0;
  bool raw = (digitalRead(PIN_START) == LOW);
  if (raw != lastRaw) {
    lastRaw = raw;
    changedAt = millis();
  }
  if (millis() - changedAt >= 30 && raw != stable) {
    stable = raw;
    if (stable) return true;
  }
  return false;
}

const char* stateName(SystemState s) {
  switch (s) {
    case ST_IDLE:         return "IDLE";
    case ST_FILLING:      return "FILLING";
    case ST_SOAKING:      return "SOAKING";
    case ST_RESULT_CLEAN: return "DI_OK";
    case ST_RESULT_DIRTY: return "RINSE_NEEDED";
    case ST_ERROR:        return "ERROR";
  }
  return "?";
}

// ===================== 显示 =====================
void drawFourLines(const char* a, const char* b, const char* c, const char* d) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 2);  display.println(a);
  display.drawFastHLine(0, 13, SCREEN_WIDTH, SSD1306_WHITE);
  display.setCursor(0, 19); display.println(b);
  display.setCursor(0, 33); display.println(c);
  display.setCursor(0, 47); display.println(d);
  display.display();
}

void renderState() {
  char l1[24], l2[24], l3[24], l4[24];
  unsigned long now = millis();

  switch (state) {
    case ST_IDLE:
      snprintf(l1, sizeof(l1), "WET BENCH - DI RINSE");
      snprintf(l2, sizeof(l2), "Wet Bench Controller");
      snprintf(l3, sizeof(l3), "Press START");
      snprintf(l4, sizeof(l4), "LEVEL=%4d TD=%4d", levelRaw, tdRaw);
      break;

    case ST_FILLING:
      snprintf(l1, sizeof(l1), "FILLING...");
      snprintf(l2, sizeof(l2), "LEVEL=%4d / %d", levelRaw, LEVEL_THRESHOLD);
      snprintf(l3, sizeof(l3), "Pump ON  M03 monitor");
      snprintf(l4, sizeof(l4), "Target: 45 mm mark");
      break;

    case ST_SOAKING:
      soakLeftSec = (SOAK_MS - (now - stateStart)) / 1000UL;
      snprintf(l1, sizeof(l1), "SOAKING...");
      snprintf(l2, sizeof(l2), "Left: %2lu s / 20 s", soakLeftSec);
      snprintf(l3, sizeof(l3), "Simulating DI rinse");
      snprintf(l4, sizeof(l4), "Pump OFF  soaking");
      break;

    case ST_RESULT_CLEAN:
      resultLeftSec = (RESULT_HOLD_MS - (now - stateStart)) / 1000UL;
      snprintf(l1, sizeof(l1), "DI WATER OK");
      snprintf(l2, sizeof(l2), "TD=%4d (<=%d)", tdRaw, TD_THRESHOLD);
      snprintf(l3, sizeof(l3), "Beep x1: water is clean");
      snprintf(l4, sizeof(l4), "Back in %lu s", resultLeftSec);
      break;

    case ST_RESULT_DIRTY:
      resultLeftSec = (RESULT_HOLD_MS - (now - stateStart)) / 1000UL;
      snprintf(l1, sizeof(l1), "RINSE NEEDED");
      snprintf(l2, sizeof(l2), "TD=%4d (>%d)", tdRaw, TD_THRESHOLD);
      snprintf(l3, sizeof(l3), "BEEP x3: change water");
      snprintf(l4, sizeof(l4), "Back in %lu s", resultLeftSec);
      break;

    case ST_ERROR:
      snprintf(l1, sizeof(l1), "FILL TIMEOUT");
      snprintf(l2, sizeof(l2), "Check water/tube/M03");
      snprintf(l3, sizeof(l3), "Pump forced OFF");
      snprintf(l4, sizeof(l4), "Press START to reset");
      break;
  }

  drawFourLines(l1, l2, l3, l4);
}

void enterState(SystemState next) {
  state = next;
  stateStart = millis();
  lastDraw = 0; // 下一轮立即刷新
}

// ===================== setup / loop =====================
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("=== Wet Bench (ESP32-S2) boot ===");

  pinMode(PIN_RELAY, OUTPUT);
  pumpOff();
  pinMode(PIN_BUZZER, OUTPUT);
  buzzerOff();
  pinMode(PIN_START, INPUT_PULLUP);
#if LEVEL_SENSOR_DIGITAL
  pinMode(PIN_LEVEL, INPUT);
#endif

  analogReadResolution(12); // 0~4095

  Wire.begin(PIN_SDA, PIN_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("[WARN] SSD1306 init failed, continue without OLED");
  } else {
    display.clearDisplay();
    display.display();
  }

  drawFourLines("WET BENCH v1.0", "DI Rinse + Monitor", "ESP32-S2 ready", "Press START");
  Serial.printf("LEVEL_THRESHOLD=%d TD_THRESHOLD=%d\n", LEVEL_THRESHOLD, TD_THRESHOLD);
}

void loop() {
  unsigned long now = millis();

  // ---- 传感器采样 ----
  levelRaw = readLevel();

  // ---- 状态机 ----
  switch (state) {
    case ST_IDLE:
      if (startPressed()) {
        pumpOn();
        enterState(ST_FILLING);
        Serial.println("[STATE] FILLING: pump ON");
      }
      break;

    case ST_FILLING:
      if (levelReached(levelRaw)) {
        pumpOff();
        beep(1, 200, 0);              // 到位提示：响一声
        enterState(ST_SOAKING);
        Serial.println("[STATE] SOAKING: level reached, pump OFF");
      } else if (now - stateStart >= FILL_TIMEOUT_MS) {
        pumpOff();
        beep(3, 150, 120);
        enterState(ST_ERROR);
        Serial.println("[STATE] ERROR: fill timeout, pump forced OFF");
      }
      break;

    case ST_SOAKING:
      if (now - stateStart >= SOAK_MS) {
        tdRaw = readTdAverage();
        if (tdRaw <= TD_THRESHOLD) {
          beep(1, 200, 0);            // 干净：响一声
          enterState(ST_RESULT_CLEAN);
          Serial.printf("[RESULT] DI WATER OK  TD=%d <= %d\n", tdRaw, TD_THRESHOLD);
        } else {
          beep(3, 180, 120);          // 水脏：响三声
          enterState(ST_RESULT_DIRTY);
          Serial.printf("[RESULT] RINSE NEEDED TD=%d > %d\n", tdRaw, TD_THRESHOLD);
        }
      }
      break;

    case ST_RESULT_CLEAN:
    case ST_RESULT_DIRTY:
      if (now - stateStart >= RESULT_HOLD_MS) {
        enterState(ST_IDLE);
        Serial.println("[STATE] IDLE");
      }
      break;

    case ST_ERROR:
      if (startPressed()) {
        pumpOff();
        enterState(ST_IDLE);
        Serial.println("[STATE] IDLE (error reset)");
      }
      break;
  }

  // ---- 屏幕刷新（节流） ----
  if (now - lastDraw >= DISPLAY_PERIOD_MS) {
    lastDraw = now;
    renderState();
  }

  // ---- 串口打印（标定用） ----
  if (now - lastSerial >= SERIAL_PERIOD_MS) {
    lastSerial = now;
    if (state == ST_IDLE || state == ST_FILLING) {
      tdRaw = analogRead(PIN_TD);
    }
    Serial.printf("LEVEL=%4d  TD=%4d  STATE=%s\n", levelRaw, tdRaw, stateName(state));
  }

  delay(2);
}
