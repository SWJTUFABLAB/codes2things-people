/*
 * DieBonder.ino — 微型真空贴片机（Die Bonder / 固晶机）原型 · 主程序
 * 课程：从代码到实物 2026 秋 · 期末黑客松
 *
 * ── 引脚（ESP32-S3，已避开 Flash/PSRAM 占用脚）────────────────────────
 *   STEP       GPIO12        TMC2208 STEP
 *   DIR        GPIO14        TMC2208 DIR
 *   EN         GPIO4         TMC2208 EN（低有效）
 *   MIN 限位   GPIO5         常开(NO) → GND，内部上拉，触发=低
 *   MAX 限位   GPIO6         常开(NO) → GND，内部上拉，触发=低（安全限位）
 *   继电器 IN  GPIO25        默认低电平吸合（见 RELAY_ON_LEVEL）
 *   蜂鸣器     GPIO7         高电平响（建议用三极管/模块驱动 5V 蜂鸣器）
 *   WS2812 DIN GPIO13        5V 供电，数据 3.3V（不稳时看接线图注意事项）
 *   OK 按键    GPIO0         接 GND；板载 BOOT 键也可当 OK 键
 *   I2C SDA    GPIO21        VL53L0X(0x29) + OLED(0x3C/0x3D)
 *   I2C SCL    GPIO22
 *
 * ⚠ 为什么不用原来的 GPIO26/27/32/33：
 *   ESP32-S3 的 GPIO26–32 通常被内部 SPI Flash/PSRAM 占用，GPIO33–37 在
 *   Octal PSRAM 模组（常见的 N8R8/N16R8）上也被占用，这些脚不会引出到
 *   开发板排针。原方案用 26/27/32/33 会直接接不上或不能工作。
 *   若使用 ESP32-S3-CAM 板，摄像头/SD 卡还会占用 GPIO4–17，请换回普通
 *   ESP32-S3 开发板作为主控，不要直接把本程序烧到 CAM 板。
 *
 * ── 依赖库（Arduino 库管理器）─────────────────────────────────────────
 *   AccelStepper、Adafruit VL53L0X、Adafruit SSD1306、Adafruit NeoPixel
 *   （只有把 USE_Z_SERVO 设为 1 时才需要额外安装 ESP32Servo）
 *
 * ── 状态机 ─────────────────────────────────────────────────────────────
 *   HOMING → READY → GOTO_LOAD → PICKUP → GOTO_INSPECT → INSPECT
 *          → GOTO_PLACE → PLACE → DONE →（再按 OK）GOTO_LOAD
 *   任意运动状态按 OK = 中止并重新回零；FAULT 后按 OK = 复位回零。
 *
 * ── 重要使用说明 ──────────────────────────────────────────────────────
 *   1. 依赖的 I2C 引脚在 setup() 里用 Wire.begin(21,22) 显式指定；
 *      不要依赖 Arduino-ESP32 的默认 I2C（S3 默认是 GPIO8/9）。
 *   2. 运动过程中绝对不要做 OLED 刷新/长 delay：AccelStepper 需要每个 loop
 *      都调用 stepper.run()，否则电机会明显变慢甚至抖动。本程序只在状态
 *      切换时刷新 OLED。
 *   3. 所有“标定值”都在下面 CONFIG 区，先改这里再烧录。
 *   4. 无 Z 轴时，取/放靠吸盘高度与料盒/夹具等高设计；若吸盘没有收缩行程，
 *      请把 USE_Z_SERVO 打开并加舵机（见接线图与调试手册）。
 */

#include <Arduino.h>
#include <Wire.h>
#include <string.h>
#include <AccelStepper.h>
#include <Adafruit_VL53L0X.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_NeoPixel.h>

// ======================== 1. 用户配置 CONFIG ========================

// ---- 引脚 ----
#define PIN_STEP        12
#define PIN_DIR         14
#define PIN_EN          4
#define PIN_LIMIT_MIN   5
#define PIN_LIMIT_MAX   6
#define PIN_RELAY       25
#define PIN_BUZZER      7
#define PIN_WS2812      13
#define PIN_OK_BUTTON   0
#define PIN_SDA         21
#define PIN_SCL         22
#define LED_COUNT       1
#define LED_BRIGHTNESS  80      // 0-255，WS2812 调低亮度更省电、不刺眼

// ---- 电平 ----
// 多数带光耦的 5V 继电器模块是“低电平吸合”。上电前先用万用表/听声音确认；
// 若是高电平吸合，把 RELAY_ON_LEVEL 改成 HIGH、RELAY_OFF_LEVEL 改成 LOW。
#define RELAY_ON_LEVEL      LOW
#define RELAY_OFF_LEVEL     HIGH
#define BUZZER_ON_LEVEL     HIGH
#define BUZZER_OFF_LEVEL    LOW
#define LIMIT_ACTIVE_LEVEL  LOW
#define BUTTON_ACTIVE_LEVEL LOW

// ---- 可选 Z 轴舵机 ----
// 默认关闭。若吸盘没有收缩行程、无法把裸片提出料盒，就加一个 9g 舵机抬吸嘴：
//   USE_Z_SERVO 改 1；安装 ESP32Servo 库；舵机信号接 GPIO8，电源接 5V，
//   注意 PWM 角度 Z_UP_DEG/Z_DOWN_DEG 要按你的结构实测调整。
#define USE_Z_SERVO     0
#if USE_Z_SERVO
  #include <ESP32Servo.h>
  #define PIN_Z_SERVO 8
  #define Z_UP_DEG    90
  #define Z_DOWN_DEG  0
  const uint16_t Z_SETTLE_MS = 350;
  Servo zServo;
#else
  const uint16_t Z_SETTLE_MS = 0;
#endif

// ---- 机械参数（装机后用直尺/串口标定！）----
// 按 1/8 细分 + GT2 20 齿同步轮：200×8/40 = 40 steps/mm。
// ⚠ 第三轮提醒：很多 TMC2208 独立模块出厂默认是 1/16 细分（不是 1/8）！
//   若实际是 1/16，则 STEPS_PER_MM 应为 80，所有行程会差一倍。
//   第一次上电务必低速走 100 mm 用尺量：只走了约 50 mm 就改成 80.0f。
// 若改了细分或同步轮，请重算；也可临时把 POS_* 设成实际位置后微调。
const float STEPS_PER_MM    = 40.0f;
const float POS_LOAD_MM     = 10.0f;    // 装载位（TODO 实测）
const float POS_INSPECT_MM  = 90.0f;    // 检测位（TODO 实测）
const float POS_PLACE_MM    = 170.0f;   // 贴装位（TODO 实测）
const float MAX_SPEED       = 3000.0f;  // steps/s ≈ 75 mm/s
const float ACCEL           = 2500.0f;  // steps/s^2
const float HOME_FAST_SPEED = 800.0f;   // 回零快寻
const float HOME_SLOW_SPEED = 120.0f;   // 回零慢寻
const float HOME_BACKOFF_MM = 4.0f;     // 碰限位后回退，保证松开开关
const float HOME_TRAVEL_MM  = 250.0f;   // 回零最大行程，必须 > 你的轴总长
const unsigned long HOME_TIMEOUT_MS     = 20000;
const unsigned long HOME_STOP_TIMEOUT_MS = 3000;

// ---- 真空/测距（用串口打印的 VL53 avg 来标定）----
// 吸到片时传感器看到的是裸片顶面（比台面近）；没吸到时看到台面。
// 先记下两种实测值，再把阈值放在两者中间：
const uint16_t DIST_PICKED_MAX_MM = 90;   // 吸到片时读数应 ≤ 此值
const uint16_t DIST_EMPTY_MIN_MM  = 120;  // 没吸到片时读数应 ≥ 此值
const uint8_t  PICK_SAMPLES       = 5;    // 多次采样取平均
const uint16_t SENSOR_SAMPLE_DELAY_MS = 20;
const uint16_t PICK_SETTLE_MS     = 400;  // 开泵后等负压建立
const uint16_t RELEASE_MS         = 300;  // 关泵后等裸片落下（第三轮 150→300，防粘嘴；仍粘可加到 500）
const uint8_t  MAX_PICK_RETRIES   = 2;    // 最多重吸 2 次（共尝试 3 次）
// VL53L0X 初始化失败/读数未知时：1=继续演示（演示更稳），0=直接报警停机。
#define SENSOR_FAIL_OPEN  1

// ---- 其它 ----
#define OLED_I2C_ADDR    0x3C
const uint16_t BUTTON_DEBOUNCE_MS = 30;
const uint16_t LIMIT_DEBOUNCE_MS  = 5;

// ======================== 2. 全局对象 ========================
AccelStepper stepper(AccelStepper::DRIVER, PIN_STEP, PIN_DIR);
Adafruit_VL53L0X lox;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Adafruit_NeoPixel led(LED_COUNT, PIN_WS2812, NEO_GRB + NEO_KHZ800);

bool loxReady  = false;
bool oledReady = false;

enum State {
  ST_HOMING,
  ST_READY,
  ST_GOTO_LOAD,
  ST_PICKUP,
  ST_GOTO_INSPECT,
  ST_INSPECT,
  ST_GOTO_PLACE,
  ST_PLACE,
  ST_DONE,
  ST_FAULT
};

State state = ST_HOMING;
bool  stateChanged = true;

uint8_t       homePhase = 0;
unsigned long homePhaseStart = 0;

uint8_t       pickPhase = 0;
unsigned long pickPhaseStart = 0;
unsigned long pickStart = 0;
uint8_t       pickRetries = 0;

uint8_t       placePhase = 0;
unsigned long placePhaseStart = 0;

bool          inspectDone = false;

bool          buttonStable = false;
bool          lastButtonRaw = false;
unsigned long buttonLastChange = 0;
bool          buttonEvent = false;

unsigned long buzzerOffAt = 0;

char faultText[16] = "ERROR";

// ======================== 3. 基础工具 ========================
long mmToSteps(float mm) {
  return (long)(mm * STEPS_PER_MM);
}

bool limitMinRaw() {
  return digitalRead(PIN_LIMIT_MIN) == LIMIT_ACTIVE_LEVEL;
}

bool limitMaxRaw() {
  return digitalRead(PIN_LIMIT_MAX) == LIMIT_ACTIVE_LEVEL;
}

// 回零时用的简单消抖，避免开关抖动误触发
bool limitMinDebounced() {
  static bool last = false;
  static unsigned long lastChange = 0;
  bool now = limitMinRaw();
  if (now != last) {
    last = now;
    lastChange = millis();
  }
  return now && (millis() - lastChange >= LIMIT_DEBOUNCE_MS);
}

bool buttonRaw() {
  return digitalRead(PIN_OK_BUTTON) == BUTTON_ACTIVE_LEVEL;
}

void updateButton() {
  bool raw = buttonRaw();
  if (raw != lastButtonRaw) {
    lastButtonRaw = raw;
    buttonLastChange = millis();
  }
  if (millis() - buttonLastChange >= BUTTON_DEBOUNCE_MS) {
    if (raw != buttonStable) {
      buttonStable = raw;
      if (buttonStable) buttonEvent = true;   // 只产生一次“按下事件”
    }
  }
}

bool consumeButton() {
  if (buttonEvent) {
    buttonEvent = false;
    return true;
  }
  return false;
}

// 非阻塞蜂鸣器
void beep(uint16_t ms) {
  digitalWrite(PIN_BUZZER, BUZZER_ON_LEVEL);
  buzzerOffAt = millis() + ms;
}

void updateBuzzer() {
  if (buzzerOffAt != 0 && (long)(millis() - buzzerOffAt) >= 0) {
    digitalWrite(PIN_BUZZER, BUZZER_OFF_LEVEL);
    buzzerOffAt = 0;
  }
}

void setLed(uint8_t r, uint8_t g, uint8_t b) {
  for (uint16_t i = 0; i < LED_COUNT; i++) {
    led.setPixelColor(i, led.Color(r, g, b));
  }
  led.show();
}

void showStatus(const char* line1, const char* line2) {
  if (!oledReady) return;
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.println(line1);
  oled.setCursor(0, 20);
  oled.println(line2);
  oled.display();
}

void setPump(bool on) {
  digitalWrite(PIN_RELAY, on ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
}

void zUp() {
#if USE_Z_SERVO
  zServo.write(Z_UP_DEG);
#endif
}

void zDown() {
#if USE_Z_SERVO
  zServo.write(Z_DOWN_DEG);
#endif
}

void startMoveToMM(float mm) {
  stepper.moveTo(mmToSteps(mm));
}

// 紧急/故障用：立即停止脉冲，放弃剩余行程（会丢步，之后回零恢复）
void stopMotorHard() {
  // setCurrentPosition 会同时清 _speed/_stepInterval/_n，并让 target=current，
  // 比 setSpeed(0)+moveTo 更干净（后者可能留下非零的 _n）。
  stepper.setCurrentPosition(stepper.currentPosition());
}

// ======================== 4. 状态与故障 ========================
void setState(State s) {
  if (state == s) return;
  state = s;
  stateChanged = true;
}

void fault(const char* msg) {
  Serial.print("FAULT: ");
  Serial.println(msg);
  stopMotorHard();
  setPump(false);
  zUp();
  strncpy(faultText, msg, sizeof(faultText) - 1);
  faultText[sizeof(faultText) - 1] = '\0';
  setState(ST_FAULT);
}

void abortToHome() {
  Serial.println("ABORT -> HOMING");
  stopMotorHard();
  setPump(false);
  zUp();
  if (Z_SETTLE_MS > 0) delay(Z_SETTLE_MS);   // 等吸嘴抬起再走 X
  pickRetries = 0;
  setState(ST_HOMING);
}

// ======================== 5. 回零（两段式 + 超时） ========================
// 阶段 0 快速找 MIN → 1 停稳 → 2 回退 → 3 慢速精找 → 4 停稳清零
void beginHoming() {
  homePhase = 0;
  homePhaseStart = millis();
  stepper.setMaxSpeed(HOME_FAST_SPEED);
  stepper.setAcceleration(ACCEL);
  // 用相对当前位置的目标：无论从哪个位置开始回零，都有足够行程
  stepper.moveTo(stepper.currentPosition() - mmToSteps(HOME_TRAVEL_MM));
}

void updateHoming() {
  switch (homePhase) {
    case 0: // 快速找 MIN
      if (limitMinDebounced()) {
        stepper.stop();
        homePhase = 1;
        homePhaseStart = millis();
      } else if (millis() - homePhaseStart > HOME_TIMEOUT_MS) {
        fault("HOME TIMEOUT");
      }
      break;

    case 1: // 等减速停稳
      if (stepper.distanceToGo() == 0) {
        stepper.moveTo(stepper.currentPosition() + mmToSteps(HOME_BACKOFF_MM));
        homePhase = 2;
        homePhaseStart = millis();
      } else if (millis() - homePhaseStart > HOME_STOP_TIMEOUT_MS) {
        fault("HOME STOP");
      }
      break;

    case 2: // 回退完成，换成慢速再碰一次
      if (stepper.distanceToGo() == 0) {
        stepper.setCurrentPosition(mmToSteps(HOME_BACKOFF_MM));
        stepper.setMaxSpeed(HOME_SLOW_SPEED);
        stepper.moveTo(0);
        homePhase = 3;
        homePhaseStart = millis();
      }
      break;

    case 3: // 慢速精找 MIN
      if (limitMinDebounced()) {
        stepper.stop();
        homePhase = 4;
        homePhaseStart = millis();
      } else if (stepper.distanceToGo() == 0) {
        // 第三轮：回退 4mm 再慢速找一遍仍没碰到 MIN → 限位没接好/坏了，
        // 立即报错（否则要空等 20s 超时，现场排障慢）。
        fault("NO MIN LIMIT");
      } else if (millis() - homePhaseStart > HOME_TIMEOUT_MS) {
        fault("HOME TIMEOUT");
      }
      break;

    case 4: // 停稳，坐标清零
      if (stepper.distanceToGo() == 0) {
        stepper.setCurrentPosition(0);
        stepper.moveTo(0);
        stepper.setMaxSpeed(MAX_SPEED);
        stepper.setAcceleration(ACCEL);
        homePhase = 0;
        setState(ST_READY);
      } else if (millis() - homePhaseStart > HOME_STOP_TIMEOUT_MS) {
        fault("HOME STOP");
      }
      break;
  }
}

// ======================== 6. 测高判断 ========================
// 返回：1=吸到，0=没吸到，-1=测不准/传感器不可用
int8_t pickCheck() {
  if (!loxReady) return -1;

  uint32_t sum = 0;
  uint8_t  n = 0;
  for (uint8_t i = 0; i < PICK_SAMPLES; i++) {
    VL53L0X_RangingMeasurementData_t m;
    lox.rangingTest(&m, false);
    if (m.RangeStatus != 4) {      // 4 = out of range / phase fail
      sum += m.RangeMilliMeter;
      n++;
    }
    delay(SENSOR_SAMPLE_DELAY_MS);
  }

  if (n == 0) {
    Serial.println("VL53: no valid sample");
    return -1;
  }

  uint16_t avg = (uint16_t)(sum / n);
  Serial.print("VL53 avg=");
  Serial.print(avg);
  Serial.println(" mm");

  if (avg <= DIST_PICKED_MAX_MM) return 1;
  if (avg >= DIST_EMPTY_MIN_MM)  return 0;
  return -1;
}

// ======================== 7. 状态进入动作 ========================
// 只在这里刷新 OLED/LED；运动循环里不再做 I2C 刷新。
void handleStateEntry() {
  switch (state) {
    case ST_HOMING:
      setPump(false);
      zUp();
      setLed(0, 0, 60);
      showStatus("HOMING", "TO MIN LIMIT");
      beginHoming();
      break;

    case ST_READY:
      setPump(false);
      setLed(0, 0, 30);
      showStatus("READY", "PRESS OK");
      break;

    case ST_GOTO_LOAD:
      setPump(false);
      setLed(0, 80, 80);
      showStatus("MOVING", "TO LOAD");
      startMoveToMM(POS_LOAD_MM);
      break;

    case ST_PICKUP:
      setLed(120, 60, 0);
      showStatus("PICKUP", "PUMP ON");
      pickPhase = 0;
      pickPhaseStart = millis();
      break;

    case ST_GOTO_INSPECT:
      setLed(0, 80, 80);
      showStatus("MOVING", "TO INSPECT");
      startMoveToMM(POS_INSPECT_MM);
      break;

    case ST_INSPECT:
      setLed(120, 100, 0);
      showStatus("CHECKING", "PICKED?");
      inspectDone = false;
      break;

    case ST_GOTO_PLACE:
      setLed(0, 80, 80);
      showStatus("MOVING", "TO PLACE");
      startMoveToMM(POS_PLACE_MM);
      break;

    case ST_PLACE:
      setLed(0, 120, 80);
      showStatus("PLACE", "RELEASE");
      placePhase = 0;
      placePhaseStart = millis();
      break;

    case ST_DONE:
      setPump(false);
      setLed(0, 140, 0);
      showStatus("PLACED", "PRESS OK");
      break;

    case ST_FAULT:
      setPump(false);
      zUp();
      setLed(150, 0, 0);
      showStatus("FAULT", faultText);
      break;
  }
}

// ======================== 8. 初始化 ========================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("DieBonder boot");

  // 先写电平再设输出，避免上电瞬间继电器误吸合
  digitalWrite(PIN_RELAY, RELAY_OFF_LEVEL);
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_BUZZER, BUZZER_OFF_LEVEL);
  pinMode(PIN_BUZZER, OUTPUT);

  pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_EN, LOW);        // TMC2208 EN 低有效 -> 使能电机

  pinMode(PIN_LIMIT_MIN, INPUT_PULLUP);
  pinMode(PIN_LIMIT_MAX, INPUT_PULLUP);
  pinMode(PIN_OK_BUTTON, INPUT_PULLUP);

  // 必须显式指定 I2C 引脚！S3 Arduino 默认是 GPIO8/9，不是 21/22。
  // 注意：Adafruit_VL53L0X::begin() 内部会再调用一次 i2c->begin()（不带参数）。
  // Arduino-ESP32 的 Wire 会复用之前 setPins 的引脚，所以先这样指定即可；
  // OLED 的 begin 则传 periphBegin=false，表示 I2C 已经由我们初始化好了。
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);

  loxReady = lox.begin();
  if (!loxReady) Serial.println("VL53L0X init FAIL (continue fail-open)");

  // 第三轮保险：lox.begin() 内部（Adafruit_I2CDevice）会再调一次无参 Wire.begin()。
  // 在 arduino-esp32 3.x 上，这可能把总线按默认引脚（S3 为 GPIO8/9）重新初始化，
  // 顶掉上面的 Wire.begin(21,22)。这里再显式指定一次，确保 OLED 与 VL53 同总线。
  Wire.begin(PIN_SDA, PIN_SCL);

  oledReady = oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR, true, false);
  if (!oledReady) {
    oledReady = oled.begin(SSD1306_SWITCHCAPVCC, 0x3D, true, false);  // 少数模块是 0x3D
    if (oledReady) Serial.println("OLED found at 0x3D");
  }
  if (!oledReady) {
    Serial.println("OLED init FAIL (continue without display)");
  } else {
    oled.clearDisplay();
    oled.display();
  }

  led.begin();
  led.setBrightness(LED_BRIGHTNESS);
  setLed(0, 0, 0);

  stepper.setMaxSpeed(MAX_SPEED);
  stepper.setAcceleration(ACCEL);

#if USE_Z_SERVO
  zServo.attach(PIN_Z_SERVO);
  zServo.write(Z_UP_DEG);
  delay(Z_SETTLE_MS);
#endif

  Serial.print("Pins: STEP=");   Serial.print(PIN_STEP);
  Serial.print(" DIR=");         Serial.print(PIN_DIR);
  Serial.print(" EN=");          Serial.print(PIN_EN);
  Serial.print(" MIN=");         Serial.print(PIN_LIMIT_MIN);
  Serial.print(" MAX=");         Serial.print(PIN_LIMIT_MAX);
  Serial.print(" RELAY=");       Serial.print(PIN_RELAY);
  Serial.print(" BUZZER=");      Serial.print(PIN_BUZZER);
  Serial.print(" WS2812=");      Serial.print(PIN_WS2812);
  Serial.print(" SDA=");         Serial.print(PIN_SDA);
  Serial.print(" SCL=");         Serial.println(PIN_SCL);
  Serial.print("Z servo: ");     Serial.println(USE_Z_SERVO ? "ON" : "OFF");

  stateChanged = true;   // 进入 HOMING 并执行进入动作
}

// ======================== 9. 主循环 ========================
void loop() {
  // 必须每轮都调用；运动期间不要出现 OLED 刷新/长 delay。
  stepper.run();
  updateButton();
  updateBuzzer();

  if (stateChanged) {
    stateChanged = false;
    handleStateEntry();
  }

  // 正常运动时碰到 MAX 限位 -> 立即故障停机（回零过程不检查）
  if (state != ST_HOMING && stepper.isRunning() && limitMaxRaw()) {
    fault("MAX LIMIT");
  }

  switch (state) {
    case ST_HOMING:
      updateHoming();
      break;

    case ST_READY:
      if (consumeButton()) {
        pickRetries = 0;
        setState(ST_GOTO_LOAD);
      }
      break;

    case ST_GOTO_LOAD:
      if (consumeButton()) { abortToHome(); break; }
      if (stepper.distanceToGo() == 0) setState(ST_PICKUP);
      break;

    case ST_PICKUP:
      if (consumeButton()) { abortToHome(); break; }
      if (pickPhase == 0) {
        zDown();
        setPump(true);
        pickStart = millis();
        pickPhaseStart = millis();
        pickPhase = 1;
      } else if (pickPhase == 1) {
        // 等负压建立，并且（若装了舵机）等吸嘴下降到位
        if (millis() - pickStart >= PICK_SETTLE_MS &&
            millis() - pickPhaseStart >= Z_SETTLE_MS) {
          zUp();
          pickPhase = 2;
          pickPhaseStart = millis();
        }
      } else if (pickPhase == 2) {
        if (millis() - pickPhaseStart >= Z_SETTLE_MS) {
          setState(ST_GOTO_INSPECT);
        }
      }
      break;

    case ST_GOTO_INSPECT:
      if (consumeButton()) { abortToHome(); break; }
      if (stepper.distanceToGo() == 0) setState(ST_INSPECT);
      break;

    case ST_INSPECT:
      if (consumeButton()) { abortToHome(); break; }
      if (!inspectDone) {
        inspectDone = true;
        int8_t r = pickCheck();
        if (r > 0) {
          Serial.println("Pick OK");
          setState(ST_GOTO_PLACE);
        } else if (r == 0) {
          setPump(false);
          if (pickRetries < MAX_PICK_RETRIES) {
            pickRetries++;
            Serial.print("Pick miss, retry ");
            Serial.println(pickRetries);
            showStatus("MISS", "RETRY");
            beep(150);
            delay(250);            // 让操作者看到，等待真空释放
            setState(ST_GOTO_LOAD);
          } else {
            fault("PICK FAIL");
          }
        } else {
#if SENSOR_FAIL_OPEN
          Serial.println("Sensor unknown -> continue (fail-open)");
          beep(180);
          setState(ST_GOTO_PLACE);
#else
          fault("NO SENSOR");
#endif
        }
      }
      break;

    case ST_GOTO_PLACE:
      if (consumeButton()) { abortToHome(); break; }
      if (stepper.distanceToGo() == 0) setState(ST_PLACE);
      break;

    case ST_PLACE:
      if (consumeButton()) { abortToHome(); break; }
      if (placePhase == 0) {
        zDown();
        placePhase = 1;
        placePhaseStart = millis();
      } else if (placePhase == 1) {
        if (millis() - placePhaseStart >= Z_SETTLE_MS) {
          setPump(false);
          placePhase = 2;
          placePhaseStart = millis();
        }
      } else if (placePhase == 2) {
        if (millis() - placePhaseStart >= RELEASE_MS) {
          zUp();
          placePhase = 3;
          placePhaseStart = millis();
        }
      } else if (placePhase == 3) {
        if (millis() - placePhaseStart >= Z_SETTLE_MS) {
          beep(80);
          setState(ST_DONE);
        }
      }
      break;

    case ST_DONE:
      if (consumeButton()) {
        pickRetries = 0;
        setState(ST_GOTO_LOAD);
      }
      break;

    case ST_FAULT:
      if (consumeButton()) {
        pickRetries = 0;
        setState(ST_HOMING);
      }
      break;
  }

  // 未被当前状态消费的按键事件不跨周期保留
  buttonEvent = false;
}
