/*
 * 07_estop_only.ino  ——  单独测试“急停 + 分压检测 + 断电锁存”
 * SpinCoat Mini · 按 12/20 00:03《最终接线方案》
 *
 * 接线（只列本测试用到的）：
 *   急停检测：X2 → 100k → GPIO14 → 33k → 信号地
 *   OK 键：GPIO18 → GND（INPUT_PULLUP，按下 LOW）
 *   电机输出：PWM → GPIO5；DIR → GPIO6；DIR 默认 HIGH
 *   继电器/蜂鸣器：IN → GPIO21；跳线 L（低电平触发，所以 GPIO21=LOW 时响）
 *   TFT：CS=9, DC=10, SDA/MOSI=11, SCL/SCK=12, RST=EN, BL=3V3
 *
 * 使用方法：
 *   1. 不按键：IDLE，电机不转。
 *   2. 按 OK：RUNNING，电机先 40% 300 ms，再 30% 转（方便试急停）。
 *   3. 按急停：立即 PWM=0，锁存；屏显 E-STOP；松开也不会自己恢复。
 *   4. 松开急停后屏显 RELEASED；按 OK 才 RESET 回 IDLE。
 *   5. 再按 OK 才重新 RUNNING。
 *
 * 串口 115200 会打印 STATE / GPIO14 / PWM。
 * 如果没有接 100k/33k 分压，把 HAS_ESTOP 改成 0（否则 GPIO14 悬空会误报）。
 * 如果没有接 TFT，程序仍可用串口看状态；USE_TFT 可以改 0。
 */

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define USE_TFT 1
#define HAS_ESTOP 1

#define PIN_TFT_SCK   12
#define PIN_TFT_MISO  -1
#define PIN_TFT_MOSI  11
#define PIN_TFT_CS    9
#define PIN_TFT_DC    10
#define PIN_TFT_RST   -1

#define PIN_PWM       5
#define PIN_DIR       6
#define PIN_ESTOP     14
#define PIN_OK        18
#define PIN_RELAY     21

#define ESTOP_DEBOUNCE_MS 25
#define KEY_DEBOUNCE_MS   25
#define TEST_DUTY         307   // 30% 占空比（0~1023）
#define KICK_DUTY         409   // 40% 起步 300 ms
#define KICK_MS           300
#define BEEP_ON_MS        80
#define BEEP_OFF_MS       80

#if USE_TFT
Adafruit_ST7735 tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
#endif

bool running = false;
bool estopLatched = false;

bool estopStable = false;
bool estopRawLast = false;
uint32_t estopChangeMs = 0;

bool okStable = false;
bool okRawLast = false;
uint32_t okChangeMs = 0;

bool kickActive = false;
uint32_t kickStartMs = 0;
uint16_t lastPwm = 0;

// 蜂鸣器：继电器低电平触发
bool beepOn = false;
uint8_t beepsLeft = 0;
uint32_t beepPhaseMs = 0;

uint32_t lastLogMs = 0;
uint32_t lastDrawMs = 0;
uint8_t lastScreenSig = 0xFF;
uint16_t lastShownPwm = 0xFFFF;

// ---------- 小工具 ----------
static void relayWrite(bool on) {
  digitalWrite(PIN_RELAY, on ? LOW : HIGH);   // L 低电平触发
}

static void setPwm(uint16_t d) {
  if (d > 1023) d = 1023;
  lastPwm = d;
  ledcWrite(PIN_PWM, d);
}

static void startBeeps(uint8_t n) {
  beepsLeft = n;
  beepOn = true;
  beepPhaseMs = millis();
  relayWrite(true);
}

static void stopBeeps() {
  beepsLeft = 0;
  beepOn = false;
  relayWrite(false);
}

static void updateBeeps(uint32_t now) {
  if (beepsLeft == 0) return;
  uint32_t dur = beepOn ? BEEP_ON_MS : BEEP_OFF_MS;
  if ((uint32_t)(now - beepPhaseMs) < dur) return;
  beepPhaseMs = now;
  if (beepOn) {
    // 结束这一声
    beepOn = false;
    relayWrite(false);
    beepsLeft--;             // 一个“响+停”算一次
  } else {
    // 结束间隔，再响下一声
    if (beepsLeft > 0) {
      beepOn = true;
      relayWrite(true);
    }
  }
}

static const char* stateName() {
  if (estopLatched) return estopStable ? "E-STOP" : "RELEASED";
  return running ? "RUNNING" : "IDLE";
}

// ---------- 屏幕 ----------
#if USE_TFT
static void drawScreen() {
  tft.fillScreen(ST7735_BLACK);
  tft.setTextWrap(false);

  // 标题栏
  tft.fillRect(0, 0, 160, 18, ST7735_BLUE);
  tft.setTextSize(1);
  tft.setTextColor(ST7735_WHITE);
  tft.setCursor(4, 5);
  tft.print("E-STOP TEST");

  if (estopLatched && estopStable) {
    tft.setTextSize(3);
    tft.setTextColor(ST7735_RED);
    tft.setCursor(4, 30);
    tft.print("E-STOP");
    tft.setTextSize(1);
    tft.setTextColor(ST7735_RED);
    tft.setCursor(4, 64);
    tft.print("OUTPUT OFF / LATCHED");
    tft.setTextColor(ST7735_WHITE);
    tft.setCursor(4, 80);
    tft.print("Release e-stop");
    tft.setCursor(4, 92);
    tft.print("then press OK to reset");
  } else if (estopLatched && !estopStable) {
    tft.setTextSize(2);
    tft.setTextColor(ST7735_YELLOW);
    tft.setCursor(4, 34);
    tft.print("RELEASED");
    tft.setTextSize(1);
    tft.setTextColor(ST7735_WHITE);
    tft.setCursor(4, 64);
    tft.print("PWM = 0, still latched");
    tft.setCursor(4, 80);
    tft.print("PRESS OK TO RESET");
  } else if (running) {
    tft.setTextSize(2);
    tft.setTextColor(ST7735_GREEN);
    tft.setCursor(4, 34);
    tft.print("RUNNING");
    tft.setTextSize(1);
    tft.setTextColor(ST7735_WHITE);
    tft.setCursor(4, 64);
    tft.print("OK=STOP  E-STOP=TRIP");
    tft.setCursor(4, 80);
    tft.print("PWM:");
    tft.print((unsigned)lastPwm);
  } else {
    tft.setTextSize(2);
    tft.setTextColor(ST7735_WHITE);
    tft.setCursor(4, 34);
    tft.print("IDLE");
    tft.setTextSize(1);
    tft.setTextColor(ST7735_WHITE);
    tft.setCursor(4, 64);
    tft.print("OK=START");
    tft.setCursor(4, 80);
    tft.print("E-STOP=TRIP");
  }

  tft.setTextSize(1);
  tft.setTextColor(ST7735_CYAN);
  tft.setCursor(4, 112);
  tft.print("GPIO14:");
  tft.print(estopStable ? "LOW" : "HIGH");
  tft.print("  PWM:");
  tft.print((unsigned)lastPwm);
}
#endif

// ---------- 急停 ----------
static bool estopRawNow() {
#if HAS_ESTOP
  return digitalRead(PIN_ESTOP) == LOW;   // 分压：按下=0V
#else
  return false;
#endif
}

static void triggerEstop(uint32_t now) {
  if (estopLatched) return;
  estopLatched = true;
  running = false;
  kickActive = false;
  setPwm(0);
  startBeeps(6);
  Serial.println("EVT E-STOP: PWM=0, latched");
  (void)now;
}

static void updateEstop(uint32_t now) {
  bool raw = estopRawNow();
  if (raw != estopRawLast) {
    estopRawLast = raw;
    estopChangeMs = now;
  }
#if HAS_ESTOP
  if ((uint32_t)(now - estopChangeMs) >= ESTOP_DEBOUNCE_MS && raw != estopStable) {
    estopStable = raw;
    if (estopStable) {
      triggerEstop(now);
    }
  }
#endif
}

// ---------- OK 键 ----------
static bool updateOk(uint32_t now) {
  bool raw = (digitalRead(PIN_OK) == LOW);
  if (raw != okRawLast) {
    okRawLast = raw;
    okChangeMs = now;
  }
  bool justPressed = false;
  if ((uint32_t)(now - okChangeMs) >= KEY_DEBOUNCE_MS && raw != okStable) {
    okStable = raw;
    if (okStable) justPressed = true;
  }
  return justPressed;
}

static void handleOk(uint32_t now) {
  if (estopLatched) {
    if (estopStable) {
      Serial.println("OK ignored: e-stop still pressed");
      return;
    }
    estopLatched = false;
    running = false;
    kickActive = false;
    setPwm(0);
    stopBeeps();
    Serial.println("EVT RESET: latch cleared, idle");
    return;
  }

  if (!running) {
    running = true;
    kickActive = true;
    kickStartMs = now;
    setPwm(KICK_DUTY);
    startBeeps(1);
    Serial.println("EVT START: kick 40% 300ms then 30%");
  } else {
    running = false;
    kickActive = false;
    setPwm(0);
    Serial.println("EVT STOP");
  }
}

static void updateMotor(uint32_t now) {
  if (estopLatched || !running) {
    kickActive = false;
    setPwm(0);
    return;
  }
  if (kickActive) {
    if ((uint32_t)(now - kickStartMs) < KICK_MS) {
      setPwm(KICK_DUTY);
      return;
    }
    kickActive = false;
  }
  setPwm(TEST_DUTY);
}

void setup() {
  Serial.begin(115200);
  delay(1200);

  pinMode(PIN_OK, INPUT_PULLUP);
  pinMode(PIN_DIR, OUTPUT);
  digitalWrite(PIN_DIR, HIGH);
  pinMode(PIN_RELAY, OUTPUT);
  relayWrite(false);
#if HAS_ESTOP
  pinMode(PIN_ESTOP, INPUT);   // 分压输出，不能开内部上拉
#endif

  ledcAttach(PIN_PWM, 20000, 10);
  ledcWrite(PIN_PWM, 0);

  estopRawLast = estopRawNow();
  estopStable = estopRawLast;
  estopChangeMs = millis();
  okRawLast = (digitalRead(PIN_OK) == LOW);
  okStable = okRawLast;
  okChangeMs = millis();

#if USE_TFT
  SPI.begin(PIN_TFT_SCK, PIN_TFT_MISO, PIN_TFT_MOSI, -1);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(3);
  tft.fillScreen(ST7735_BLACK);
  tft.setTextWrap(false);
#endif

  Serial.println();
  Serial.println("=== 07_estop_only ===");
  Serial.println("OK = start/stop; e-stop = trip; release + OK = reset");
  Serial.println("relay GPIO21 active LOW (jumper L); TFT final pins CS9/DC10/SDA11/SCL12");
  Serial.println("GPIO14=HIGH(e-stop released) / LOW(e-stop pressed)");

  if (estopStable) triggerEstop(millis());
}

void loop() {
  uint32_t now = millis();

  updateEstop(now);

  if (updateOk(now)) {
    handleOk(now);
  }

  updateMotor(now);
  updateBeeps(now);

#if USE_TFT
  uint8_t sig = (estopStable ? 1 : 0) | (running ? 2 : 0) |
                (estopLatched ? 4 : 0) | ((lastPwm > 0) ? 8 : 0);
  if ((uint32_t)(now - lastDrawMs) >= 120 &&
      (sig != lastScreenSig || lastPwm != lastShownPwm)) {
    lastDrawMs = now;
    lastScreenSig = sig;
    lastShownPwm = lastPwm;
    drawScreen();
  }
#endif

  if ((uint32_t)(now - lastLogMs) >= 250) {
    lastLogMs = now;
    Serial.printf("STATE=%s ESTOP_PIN=%s LATCH=%d RUN=%d PWM=%u\n",
                  stateName(), estopStable ? "LOW" : "HIGH",
                  estopLatched ? 1 : 0, running ? 1 : 0, (unsigned)lastPwm);
  }
}
