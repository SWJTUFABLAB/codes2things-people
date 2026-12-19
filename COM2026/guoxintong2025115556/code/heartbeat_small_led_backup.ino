/*
 * ============================================================
 *  中期项目：心率驱动的呼吸灯 —— 外接普通 LED 版
 *  主控：LOLIN ESP32-S2 Mini（紫色小板）
 *  传感器：MAX30102 心率/血氧模块（I2C，4 根线，接线保持现状）
 *  灯：外接普通 LED（一蓝一红那种，两根脚）
 *
 *  巧妙之处：LED 负极不接拥挤的 GND 排，而是接一个设为低电平的 GPIO
 *  —— 这样两根线都插在空的 GPIO 孔，彻底绕开 GND 孔不够用的问题
 *
 *  接线（见 code/README.md）：
 *    LED 长脚(正极) -> 串 220Ω 电阻 -> GPIO2 （板丝印 2/3 那对）
 *    LED 短脚(负极) -> GPIO4 （板丝印 4/5 那对，输出低电平当负极）
 *
 *  效果：手指放在传感器上 -> 每感到一次脉搏 -> LED 亮一下再缓缓熄灭
 * ============================================================
 */

#include <Arduino.h>
#include <Wire.h>

// ---------- 引脚：传感器那 4 根线保持你现在接好的样子 ----------
#define PIN_SDA    33       // 传感器 SDA -> GPIO33（板上丝印 33/34）
#define PIN_SCL    35       // 传感器 SCL -> GPIO35（板上丝印 35/36）
#define LED_PIN    2        // LED 正极（长脚）经电阻接这里
#define LED_GND    4        // LED 负极（短脚）接这里，程序设为低电平

#define MAX_ADDR   0x57     // MAX30102 固定地址

// ---------- 可调参数：效果不明显时调这几个数 ----------
const int  IR_MIN       = 20000;   // IR 低于此值 = 没放手指
const int  BEAT_RISE    = 8000;    // 比平均值高出多少算一次脉搏（太大=不亮，太小=乱亮）
const int  BEAT_GAP_MS  = 350;     // 两次心跳的最小间隔，防止一次跳算成好几次
const int  FADE_STEP    = 6;       // 每轮亮度下降多少（越小熄灭越慢）

// ---------- 内部变量（不用改）----------
const int W = 20;
long buf[W];
int bi = 0;
bool bufFull = false;
unsigned long lastBeat = 0;
unsigned long lastReport = 0;
int flash = 0;

void maxWrite(byte reg, byte val) {
  Wire.beginTransmission(MAX_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

byte maxPartID() {
  Wire.beginTransmission(MAX_ADDR);
  Wire.write(0xFF);
  Wire.endTransmission(false);
  Wire.requestFrom(MAX_ADDR, (uint8_t)1);
  return Wire.available() ? Wire.read() : 0;
}

long readIR() {
  Wire.beginTransmission(MAX_ADDR);
  Wire.write(0x07);                 // FIFO_DATA
  Wire.endTransmission(false);
  Wire.requestFrom(MAX_ADDR, (uint8_t)6);
  if (Wire.available() < 6) return 0;
  Wire.read(); Wire.read(); Wire.read();   // 丢掉 RED 三字节
  long ir = ((long)Wire.read() << 16) | ((long)Wire.read() << 8) | Wire.read();
  return ir & 0x3FFFF;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  pinMode(LED_PIN, OUTPUT);
  pinMode(LED_GND, OUTPUT);
  digitalWrite(LED_GND, LOW);       // 这根脚当"负极"，一直是低电平
  analogWrite(LED_PIN, 0);          // 灯先灭

  byte id = maxPartID();
  Serial.print("MAX30102 Part ID = 0x");
  Serial.println(id, HEX);
  if (id != 0x15) {
    Serial.println("没找到传感器！检查：VIN->3V3, SDA->33, SCL->35, GND->GND");
  }

  maxWrite(0x09, 0x03);   // 开红光+红外 LED
  maxWrite(0x0A, 0x2F);   // LED 电流
  maxWrite(0x08, 0x4F);   // FIFO：平均 4 次
  maxWrite(0x0D, 0x03);   // 连续采样模式

  Serial.println("就绪，把手指轻轻按在传感器窗口上，小灯会跟着心跳闪。");
}

void loop() {
  long ir = readIR();
  unsigned long now = millis();

  buf[bi] = ir;
  bi = (bi + 1) % W;
  if (!bufFull && bi == 0) bufFull = true;

  if (bufFull && ir > IR_MIN) {
    long sum = 0;
    for (int i = 0; i < W; i++) sum += buf[i];
    long avg = sum / W;
    if (ir > avg + BEAT_RISE && now - lastBeat > BEAT_GAP_MS) {
      lastBeat = now;
      flash = 255;                  // 检测到一次心跳 -> 灯亮起
      Serial.println("检测到一次心跳");
    }
  }

  if (flash > 0) flash -= FADE_STEP;   // 缓缓熄灭，形成"呼吸"感
  analogWrite(LED_PIN, flash);         // 呼吸亮度

  if (now - lastReport > 5000) {
    lastReport = now;
    if (ir <= IR_MIN) Serial.println("提示：还没检测到手指，把手指放到传感器上");
  }

  delay(8);
}
