/*
 * B 端 · 第 1 步：点亮 OLED，显示 Hello 并画一条线
 * 开发板：LOLIN / WEMOS S2 Mini（ESP32-S2）
 * 屏幕：0.96 寸 I2C OLED，SSD1306 驱动，128x64，默认地址 0x3C
 * 库：Adafruit SSD1306 + Adafruit GFX（本机 Arduino IDE 已安装）
 *
 * 接线（和本机已有 OLED 草图一致）：
 *   OLED VCC -> S2 Mini 3V3
 *   OLED GND -> S2 Mini GND
 *   OLED SDA -> GPIO33（丝印 33）
 *   OLED SCL -> GPIO35（丝印 35）
 *
 * 打开串口监视器 115200，可看到 I2C 扫描结果和初始化日志。
 * 屏幕应显示大号 "Hello B!"、一行小字和一条带端点的水平线。
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- 接线 / 屏幕参数 ----------------
static const int PIN_OLED_SDA = 33;
static const int PIN_OLED_SCL = 35;
static const uint32_t OLED_I2C_HZ = 400000;
static const uint8_t OLED_I2C_ADDR = 0x3C;
static const int SCREEN_W = 128;
static const int SCREEN_H = 64;

// 使用 400 kHz 的 I2C，并在传输时保持 400 kHz（构造函数的后两个参数）。
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1, 400000UL, 400000UL);

static bool deviceResponds(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission(true) == 0;
}

static int scanI2C() {
  int count = 0;
  for (uint8_t address = 1; address < 127; address++) {
    if (deviceResponds(address)) {
      char line[40];
      snprintf(line, sizeof(line), "I2C scan: device found at 0x%02X", address);
      Serial.println(line);
      count++;
    }
  }
  if (count == 0) Serial.println("I2C scan: no device responded.");
  return count;
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  delay(1000);  // 给 USB 串口枚举时间；OLED 的画面不受影响

  Serial.println();
  Serial.println("BOOT: B side step 1 | OLED Hello + line");
  Serial.printf("I2C: SDA=GPIO%d SCL=GPIO%d @ %lu Hz\n", PIN_OLED_SDA, PIN_OLED_SCL, (unsigned long)OLED_I2C_HZ);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL, OLED_I2C_HZ);
  Wire.setTimeOut(50);
  delay(100);

  scanI2C();

  // 没插屏或线松了：每秒提示一次并重试，不假装成功。
  while (!deviceResponds(OLED_I2C_ADDR)) {
    Serial.printf("ERROR: no OLED ACK at 0x%02X. Check VCC=3V3, GND, SDA=33, SCL=35.\n", OLED_I2C_ADDR);
    delay(1000);
    scanI2C();
  }

  // periphBegin=false：Wire 已经用上面的引脚和 400 kHz 初始化好了，不让库重置它。
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR, true, false)) {
    Serial.println("ERROR: SSD1306 allocation failed.");
    while (true) delay(1000);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);

  // 细边框
  display.drawRoundRect(1, 1, SCREEN_W - 2, SCREEN_H - 2, 7, SSD1306_WHITE);

  // 大号标题：8 个字符 × 12 像素 = 96 像素宽，居中放在 x=16。
  display.setTextSize(2);
  display.setCursor(16, 11);
  display.print(F("Hello B!"));

  // 小字说明：14 个字符 × 6 像素 = 84 像素宽。
  display.setTextSize(1);
  display.setCursor(22, 34);
  display.print(F("OLED 128x64 OK"));

  // 一条实在的线：从 x=14 到 x=113，y=48，两端各加一个小圆点。
  display.drawLine(14, 48, 113, 48, SSD1306_WHITE);
  display.fillCircle(14, 48, 1, SSD1306_WHITE);
  display.fillCircle(113, 48, 1, SSD1306_WHITE);

  display.display();

  Serial.printf("STATUS: OLED init OK at 0x%02X. You should see Hello B! and a horizontal line.\n", OLED_I2C_ADDR);
  Serial.println("NEXT: if this works, upload B_Cube_Static.");
}

void loop() {
  // 静态画面由 OLED 自己保持，不需要反复刷新。
  delay(1000);
}
