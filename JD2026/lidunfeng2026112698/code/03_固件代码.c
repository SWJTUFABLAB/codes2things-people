/*
 * 本文件为 03_固件代码.ino 的 C 文件版本（内容相同）。
 * 说明：该源码使用 Arduino 框架（C++，依赖 Adafruit 库 / ESP32Servo），
 *       建议在 Arduino IDE 中直接打开 .ino 编译；此 .c 仅作归档 / 提交用。
 */

/*
 * ============================================================
 *  晶圆检测分选台 — 固件（ESP32-S3 · Arduino 框架）
 * ============================================================
 *  功能：放上模拟晶圆 → 测距感知 → 水平舵机旋转载片台扫描
 *        → 灰度传感器识别黑色标记(不良) → 俯仰舵机下压打标
 *        → OLED 显示结果 + 蜂鸣器提示
 *
 *  引脚定义：
 *    I2C0 (Wire) : SDA=GPIO8, SCL=GPIO9  -> OLED(0x3C)
 *    I2C1 (Wire1): SDA=GPIO10, SCL=GPIO11 -> VL53L0X(0x29)
 *    水平舵机(旋转载片台) : GPIO5
 *    俯仰舵机(标记头上下) : GPIO6
 *    有源蜂鸣器           : GPIO7
 *    标记头 LED(可选)     : GPIO4
 *    灰度传感器(模拟输入) : GPIO2  [黑=低电平，白=高电平]
 *    INMP441(语音,可选)   : WS=GPIO12 / SCK=GPIO13 / SD=GPIO14
 *
 *  依赖库（Arduino 库管理器安装）：
 *    Adafruit VL53L0X
 *    Adafruit SSD1306 + Adafruit GFX
 *    ESP32Servo
 *    （灰度传感器为普通模拟量输入，无需额外库）
 *
 *  注意：不同库版本的 begin() 参数略有差异，若编译报错请按注释微调。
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
#define SERVO_PAN_PIN   5     // 水平舵机：旋转载片台
#define SERVO_TILT_PIN  6     // 俯仰舵机：标记头上下
#define BUZZER_PIN      7     // 有源蜂鸣器
#define MARK_LED_PIN    4     // 标记头 LED（可选）
#define GRAY_PIN        2     // 灰度传感器（模拟输入，如 TCRT5000 / 灰度模块）

// ---------------- 传感器对象 ----------------
#define OLED_ADDR 0x3C
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Adafruit_VL53L0X lox = Adafruit_VL53L0X();

// ---------------- 舵机 ----------------
Servo panServo;    // 水平（旋转载片台）
Servo tiltServo;   // 俯仰（标记头）

// ---------------- 阈值与参数（需现场标定） ----------------
#define WAFER_DIST_MM   60.0f   // 空载距离 > 阈值，放晶圆后距离 < 阈值
#define GRAY_THRESHOLD  2000    // 灰度黑白分界（12bit ADC 0~4095，需现场标定）
                                // 约定：晶圆为浅色(白)、不良标记为黑色(黑点)
                                //       读值 < 阈值 = 检测到黑色标记（若反了，改 > 号）
#define SCAN_STEP_DEG   2       // 扫描步进角度
#define SCAN_DELAY_MS   25      // 每步停留时间

// 舵机角度（按实物标定）
const int PAN_MIN   = 10;       // 载片台起始角度
const int PAN_MAX   = 170;      // 载片台结束角度
const int TILT_UP   = 20;       // 标记头抬起（远离晶圆）
const int TILT_DOWN = 70;       // 标记头下压（模拟打标）

// ---------------- 状态机 ----------------
enum State { IDLE, SCANNING, MARKING, DONE };
State state = IDLE;
unsigned long doneAtMs = 0;

// ---------------- 初始化 ----------------
void setup() {
  Serial.begin(115200);

  // 两路 I2C
  Wire.begin(I2C0_SDA, I2C0_SCL);
  Wire1.begin(I2C1_SDA, I2C1_SCL);

  // OLED
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed");
  }
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  showOLED("晶圆检测分选台", "请放置晶圆...");

  // VL53L0X（I2C1）—— 若报错可改为 lox.begin()
  if (!lox.begin(0x29, true, &Wire1)) {
    Serial.println("VL53L0X init failed");
  }

  // 灰度传感器（模拟输入，无需额外库）
  pinMode(GRAY_PIN, INPUT);

  // 舵机
  panServo.attach(SERVO_PAN_PIN);
  tiltServo.attach(SERVO_TILT_PIN);
  panServo.write(PAN_MIN);
  tiltServo.write(TILT_UP);

  // 蜂鸣器 / LED
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(MARK_LED_PIN, OUTPUT);
  digitalWrite(MARK_LED_PIN, LOW);

  Serial.println("Ready.");
}

// ---------------- 主循环 ----------------
void loop() {
  switch (state) {

    case IDLE:
      if (isWaferPlaced()) {
        state = SCANNING;
        showOLED("检测中...", "旋转扫描晶圆");
      }
      break;

    case SCANNING: {
      int foundAngle = -1;
      // 水平舵机 0°->180° 扫描，灰度传感器识别黑色标记
      for (int a = PAN_MIN; a <= PAN_MAX; a += SCAN_STEP_DEG) {
        panServo.write(a);
        delay(SCAN_DELAY_MS);
        if (isBlackMark()) {
          foundAngle = a;
          break;
        }
      }

      if (foundAngle >= 0) {
        // 检测到不良标记：停在标记角度，进入打标
        panServo.write(foundAngle);
        state = MARKING;
        showOLED("不合格 NG", "检测到黑色标记");
      } else {
        // 一整圈无标记：合格
        showOLED("合格 PASS", "无不良标记");
        beep(80);                       // 短鸣
        state = DONE;
        doneAtMs = millis();
      }
      break;
    }

    case MARKING:
      // 俯仰舵机下压，点亮标记 LED，模拟打标
      tiltServo.write(TILT_DOWN);
      digitalWrite(MARK_LED_PIN, HIGH);
      beep(300);                        // 长鸣提示
      delay(600);
      digitalWrite(MARK_LED_PIN, LOW);
      tiltServo.write(TILT_UP);
      state = DONE;
      doneAtMs = millis();
      break;

    case DONE:
      // 展示结果 2 秒后复位回待机
      if (millis() - doneAtMs > 2000) {
        panServo.write(PAN_MIN);
        tiltServo.write(TILT_UP);
        showOLED("晶圆检测分选台", "请放置晶圆...");
        state = IDLE;
      }
      break;
  }

  delay(50);
}

// ---------------- 功能函数 ----------------

// 是否放了晶圆（VL53L0X 距离 < 阈值）
bool isWaferPlaced() {
  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);          // false = 不打印调试信息
  if (measure.RangeStatus != 4) {            // 4 = 测量无效/超量程
    return measure.RangeMilliMeter < WAFER_DIST_MM;
  }
  return false;
}

// 是否检测到黑色标记（灰度传感器：黑=低电平，白=高电平）
bool isBlackMark() {
  int v = analogRead(GRAY_PIN);              // 12bit ADC，0~4095
  return v < GRAY_THRESHOLD;                 // 低于阈值 = 黑色标记（需现场标定）
}

// OLED 两行显示
void showOLED(const char *line1, const char *line2) {
  oled.clearDisplay();
  oled.setCursor(0, 8);
  oled.print(line1);
  oled.setCursor(0, 32);
  oled.print(line2);
  oled.display();
}

// 蜂鸣器提示
void beep(int ms) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}

/*
 * ------------------------------------------------------------
 *  可选增强：INMP441 语音唤醒（进阶，需额外库与唤醒词模型）
 * ------------------------------------------------------------
 *  1) 安装 I2S 库（如 esp32-i2s 或 Arduino-ESP32 自带 I2S），
 *  2) 用 Edge Impulse / DSpotter 等训练或下载唤醒词模型，
 *  3) 在 IDLE 状态里，把「isWaferPlaced()」之前加一层语音唤醒判断：
 *
 *    if (voiceWakeupDetected()) {
 *        showOLED("语音唤醒", "请放置晶圆");
 *        // 进入就绪态，等待放晶圆
 *    }
 *
 *  引脚：WS=GPIO12 / SCK=GPIO13 / SD=GPIO14（见上方定义）。
 * ------------------------------------------------------------
 */
