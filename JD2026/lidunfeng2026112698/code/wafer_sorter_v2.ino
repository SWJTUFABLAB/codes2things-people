/*
 * ============================================================
 *  晶圆检测分选台 — 固件 v2（ESP32-S3 · Arduino 框架）
 *  配套结构：SG90×2（转盘 + 压头）+ VL53L0X（确认压头到位）
 *            TCRT5000 灰度（找纸板上的深色标记）+ OLED + 蜂鸣器
 * ------------------------------------------------------------
 *  流程：待机(等纸板上台) → 转盘慢扫 60°→170°，每步读灰度
 *        → 读到深色标记：再转 55.3° 把标记转到压头正下方
 *        → 压头下压（VL53L0X 距离 +5 mm 确认到位）→ LED/蜂鸣器
 *        → OLED 显示 → 2 s 后复位，等纸板拿走才允许下一次
 * ------------------------------------------------------------
 *  引脚：
 *    I2C0 (Wire) : SDA=GPIO8,  SCL=GPIO9   -> OLED 0.96" (0x3C)
 *    I2C1 (Wire1): SDA=GPIO10, SCL=GPIO11  -> VL53L0X (0x29)
 *    水平舵机(转盘)  : GPIO5
 *    俯仰舵机(压头)  : GPIO6
 *    有源蜂鸣器      : GPIO7
 *    标记头 LED(可选): GPIO4
 *    TCRT5000 灰度 AO: GPIO2   (DO 可悬空，模块电位器拧到刚好)
 *    INMP441(可选)   : WS=12 / SCK=13 / SD=14
 * ------------------------------------------------------------
 *  依赖库（Arduino 库管理器）：Adafruit GFX Library、Adafruit SSD1306、
 *            Adafruit_VL53L0X、ESP32Servo
 * ============================================================
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_VL53L0X.h>
#include <ESP32Servo.h>

// ---------------- 引脚 ----------------
#define I2C0_SDA        8
#define I2C0_SCL        9
#define I2C1_SDA        10
#define I2C1_SCL        11
#define SERVO_PAN_PIN   5
#define SERVO_TILT_PIN  6
#define BUZZER_PIN      7
#define MARK_LED_PIN    4
#define GRAY_PIN        2      // TCRT5000 的 AO（模拟输出）；用 DO 也行，见下方说明

// ---------------- 舵机角度（按 SG90 版打印件标定，纸板厚 4 mm） ----------------
// 俯仰（压头）：水平 = 90
//   抬起     90 - 16.5 ≈ 73.5  → 用 73
//   印垫触板 90 + 12.5 ≈ 102.5
//   推荐压合 90 + 13.8 ≈ 103.8 → 用 104（印垫压 0.15 mm，压头外缘离纸板 0.2 mm）
//   机械上限 90 + 15.1 ≈ 105.1 → 绝对不要写超过 105
const float TILT_UP_DEG   = 73.0f;
const float TILT_DOWN_DEG = 104.0f;

// 水平（转盘）：扫描 60..170，扫到标记后再转 55.3° 到压头下方
//   灰度传感器在 135° 方位，压头在 79.7° 方位 → 方位差 55.3°
const int   PAN_START      = 60;
const int   PAN_END        = 170;
const int   PAN_STEP       = 2;
const int   PAN_STEP_MS    = 25;
const int   PAN_HOME       = 60;
const float MARK_OFFSET    = 55.3f;   // 扫描到标记后要回退的角度
const int   PAN_DIR        = -1;      // 补偿方向：先实测，转反了把 -1 改成 +1

// ---------------- 灰度阈值（12 位 ADC，0..4095，务必现场标定） ----------------
// 串口会每 0.5 s 打印一次灰度值：纸板(亮)、标记(暗)、空槽(底) 各记一个数
int GRAY_PAPER_MIN = 1500;    // > 此值认为纸板在上面
int GRAY_MARK_MAX  = 1100;    // < 此值认为读到深色标记
// 如果用模块的 DO（数字口，电位器调阈值）：把 readGray() 换成 digitalRead(GRAY_PIN)==LOW

// ---------------- VL53L0X：压头到位判据（没有这个模块就把 USE_TOF 改成 0） ----------------
// 抬头 ~34.2 mm → 压下 ~39.4 mm，变化约 5.2 mm
#define USE_TOF 0            // 1 = 装了 VL53L0X；0 = 没装，按时间判断（照样能跑）
const float TOF_DOWN_DELTA_MM = 2.5f;

// ---------------- 对象 ----------------
#define OLED_ADDR 0x3C
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Adafruit_VL53L0X lox = Adafruit_VL53L0X();
Servo panServo, tiltServo;

// ---------------- 状态机 ----------------
enum State { IDLE, SCAN, MOVE, PRESS, SHOW, WAIT_REMOVE };
State state = IDLE;
bool  armed = false;          // 拿走纸板后才重新允许触发
int   foundAngle = -1;
unsigned long tState = 0;
unsigned long tLastGrayPrint = 0;
char  msg1[16] = "WAFER INSPECT", msg2[16] = "Place wafer...";

// ---------------- 小工具 ----------------
void showOLED(const char *l1, const char *l2) {
  strncpy(msg1, l1, 15); msg1[15] = 0;
  strncpy(msg2, l2, 15); msg2[15] = 0;
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 8);  oled.print(msg1);
  oled.setCursor(0, 32); oled.print(msg2);
  oled.display();
}

void beep(int ms) {
  digitalWrite(BUZZER_PIN, HIGH); delay(ms); digitalWrite(BUZZER_PIN, LOW);
}

int readGray() { return analogRead(GRAY_PIN); }

bool paperPresent() { return readGray() > GRAY_PAPER_MIN; }
bool isMark()       { return readGray() < GRAY_MARK_MAX; }

// 读 VL53L0X，返回 mm；无效返回 -1
float readToFmm() {
#if !USE_TOF
  return -1;
#else
  VL53L0X_RangingMeasurementData_t m;
  memset(&m, 0, sizeof(m));
  if (!lox.rangingTest(&m, false)) return -1;
  if (m.RangeStatus != 0) return -1;       // 只认 0 = 有效
  return (float)m.RangeMilliMeter;
#endif
}

// ---------------- setup ----------------
void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);  digitalWrite(BUZZER_PIN, LOW);
  pinMode(MARK_LED_PIN, OUTPUT); digitalWrite(MARK_LED_PIN, LOW);
  pinMode(GRAY_PIN, INPUT);
  analogReadResolution(12);

  Wire.begin(I2C0_SDA, I2C0_SCL);
  Wire1.begin(I2C1_SDA, I2C1_SCL);

  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) Serial.println("OLED init failed!");
  oled.setTextColor(SSD1306_WHITE);
  showOLED("WAFER INSPECT", "Place wafer...");

#if USE_TOF
  if (!lox.begin(0x29, false, &Wire1)) Serial.println("VL53L0X init failed!");
#endif

  tiltServo.attach(SERVO_TILT_PIN);
  tiltServo.write((int)TILT_UP_DEG);
  panServo.attach(SERVO_PAN_PIN);
  panServo.write(PAN_HOME);
  delay(600);

  float d = readToFmm();
  Serial.print("ToF at UP = "); Serial.println(d, 1);
  Serial.println("Ready.");
}

// ---------------- loop ----------------
void loop() {
  unsigned long now = millis();

  // 待机时每 0.5 s 打印灰度，方便标定阈值
  if (state == IDLE && now - tLastGrayPrint > 500) {
    tLastGrayPrint = now;
    Serial.print("gray="); Serial.print(readGray());
    Serial.print("  tof="); Serial.println(readToFmm(), 1);
  }

  switch (state) {
    case IDLE:
      // 边沿触发：必须先“没纸板”再“有纸板”
      if (!armed) {
        if (!paperPresent()) armed = true;
        break;
      }
      if (paperPresent()) {
        armed = false;
        foundAngle = -1;
        panServo.write(PAN_START);
        tiltServo.write((int)TILT_UP_DEG);
        delay(400);
        showOLED("SCANNING...", "Rotating wafer");
        state = SCAN; tState = millis();
      }
      break;

    case SCAN: {
      // 一步一步转（不阻塞太久，每步 25 ms + 采样）
      static int a = PAN_START;
      if (millis() - tState < PAN_STEP_MS) break;
      tState = millis();
      panServo.write(a);
      int g = readGray();
      if (g < GRAY_MARK_MAX) { foundAngle = a; state = MOVE; break; }
      a += PAN_STEP;
      if (a > PAN_END) {
        // 扫完没找到 → PASS
        a = PAN_START;
        showOLED("PASS - OK", "No bad mark");
        beep(80);
        state = SHOW; tState = millis();
      }
      break;
    }

    case MOVE: {
      int target = foundAngle + PAN_DIR * (int)MARK_OFFSET;
      if (target < 0) target = 0;
      if (target > 180) target = 180;
      panServo.write(target);
      showOLED("NG - BAD DIE", "Marker moving");
      state = PRESS; tState = millis();
      break;
    }

    case PRESS: {
      if (millis() - tState < 900) break;          // 等转盘停稳
      float base = readToFmm();                     // 抬头基线（没装 ToF 时为 -1）
      tiltServo.write((int)TILT_DOWN_DEG);          // 下压
      digitalWrite(MARK_LED_PIN, HIGH);
      delay(600);
      float down = readToFmm();
#if USE_TOF
      bool ok = (base > 0 && down > 0) && ((down - base) > TOF_DOWN_DELTA_MM);
#else
      bool ok = true;                               // 没装 ToF：按“舵机已到位”处理
#endif
      Serial.print("ToF base="); Serial.print(base, 1);
      Serial.print(" down="); Serial.print(down, 1);
      Serial.print(" delta="); Serial.println(down - base, 1);
      beep(300);
      digitalWrite(MARK_LED_PIN, LOW);
      tiltServo.write((int)TILT_UP_DEG);
      if (ok) showOLED("NG - INKED", "Press OK");
      else    showOLED("NG - PRESS?", "Check ToF");
      state = SHOW; tState = millis();
      break;
    }

    case SHOW:
      if (millis() - tState > 2000) {
        panServo.write(PAN_HOME);
        tiltServo.write((int)TILT_UP_DEG);
        showOLED("WAFER INSPECT", "Place wafer...");
        state = WAIT_REMOVE;
      }
      break;

    case WAIT_REMOVE:
      // 纸板还压着就继续等，拿走（读不到亮面）才回到待机
      if (!paperPresent()) { armed = true; state = IDLE; }
      break;
  }
}
