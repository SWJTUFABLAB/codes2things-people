// 中期创客项目：ESP32 + 0.96 寸 OLED 显示日期、时间与天气图标
// 编译环境：Arduino IDE / PlatformIO，开发板选择 ESP32 系列
// 依赖库：Adafruit GFX Library、Adafruit SSD1306
// 接线：OLED SDA -> GPIO8，SCL -> GPIO9，VCC -> 3V3，GND -> GND
// 注意：WiFi 名称与密码已用占位符替换，运行前请填入自己的网络信息

#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>

const char* WIFI_SSID = "你的WiFi名称";
const char* WIFI_PASS = "你的WiFi密码";

#define I2C_SDA 8
#define I2C_SCL 9
#define OLED_ADDR 0x3C        // 黑屏改成 0x3D

Adafruit_SSD1306 oled(128, 64, &Wire, -1);

uint8_t animFrame = 0;
unsigned long lastAnim = 0;
unsigned long lastWifiTry = 0;
int wifiFails = 0;
int curHour = 12;

/* ---------------- WiFi（非阻塞） ---------------- */
void beginWiFi(bool withDns) {
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_STA);
  if (withDns) {
    WiFi.config(IPAddress(0,0,0,0), IPAddress(0,0,0,0), IPAddress(0,0,0,0),
                IPAddress(223,5,5,5), IPAddress(119,29,29,29));
  }
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  lastWifiTry = millis();
}

void serviceWiFi() {
  if (WiFi.status() == WL_CONNECTED) { wifiFails = 0; return; }
  if (millis() - lastWifiTry > 20000) {
    wifiFails++;
    beginWiFi(wifiFails >= 2);
  }
}

/* ---------------- 图标 ---------------- */
void drawSun(int cx, int cy, int r, int f) {
  oled.fillCircle(cx, cy, r, SSD1306_WHITE);
  for (int i = 0; i < 8; i++) {
    float a = (f * 6 + i * 45) * PI / 180.0;      // 光线旋转
    int x1 = cx + (int)(cos(a) * (r + 2));
    int y1 = cy + (int)(sin(a) * (r + 2));
    int x2 = cx + (int)(cos(a) * (r + 5));
    int y2 = cy + (int)(sin(a) * (r + 5));
    oled.drawLine(x1, y1, x2, y2, SSD1306_WHITE);
  }
}

void drawMoon(int cx, int cy, int f) {
  oled.fillCircle(cx, cy, 8, SSD1306_WHITE);
  oled.fillCircle(cx + 4, cy - 3, 7, SSD1306_BLACK);   // 挖出月牙

  const int sx[3] = { -12, 11, -9 };
  const int sy[3] = {  -7, -8,  9 };
  for (int i = 0; i < 3; i++) {
    if ((f + i * 17) % 45 < 25) {                      // 星星闪烁
      int x = cx + sx[i], y = cy + sy[i];
      oled.drawPixel(x, y, SSD1306_WHITE);
      oled.drawPixel(x - 1, y, SSD1306_WHITE);
      oled.drawPixel(x + 1, y, SSD1306_WHITE);
      oled.drawPixel(x, y - 1, SSD1306_WHITE);
      oled.drawPixel(x, y + 1, SSD1306_WHITE);
    }
  }
}

/* ---------------- 界面 ---------------- */
void drawScreen(struct tm &t, bool ok) {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);

  char hm[6] = "--:--";
  char ss[3] = "--";
  char ds[12] = "----.--.--";
  int  wd = 0;

  if (ok) {
    strftime(hm, sizeof(hm), "%H:%M", &t);
    strftime(ss, sizeof(ss), "%S",  &t);
    strftime(ds, sizeof(ds), "%Y-%m-%d", &t);
    wd = (t.tm_wday == 0) ? 7 : t.tm_wday;
    curHour = t.tm_hour;
  }

  // ── 第 1 行：时间 0~90px，秒 96~120px
  oled.setTextSize(3);
  oled.setCursor(0, 0);
  oled.print(hm);

  oled.setTextSize(2);
  oled.setCursor(96, 5);
  oled.print(ss);

  // ── 第 2 行：日期 0~60px，星期 64~82px
  oled.setTextSize(1);
  oled.setCursor(0, 27);
  oled.print(ds);

  oled.setCursor(64, 27);
  oled.print("WK");
  oled.print(wd);

  // ── 第 3 行：图标靠左，竖直范围 37~59px
  if (curHour >= 6 && curHour < 19) drawSun(15, 48, 6, animFrame);
  else                              drawMoon(15, 48, animFrame);

  // ── 右下角 WiFi 状态（可删）
  oled.setCursor(100, 54);
  oled.print(WiFi.status() == WL_CONNECTED ? "OK" : "--");
}

/* ---------------- 主程序 ---------------- */
void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.begin(I2C_SDA, I2C_SCL);

  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed");
    while (true) delay(1000);
  }
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print("Booting...");
  oled.display();

  beginWiFi(false);
  configTime(8 * 3600, 0, "ntp.aliyun.com", "pool.ntp.org");
}

void loop() {
  serviceWiFi();

  struct tm t;
  bool ok = getLocalTime(&t, 10);

  if (millis() - lastAnim >= 160) {     // 约 6 帧/秒
    lastAnim = millis();
    animFrame++;
    drawScreen(t, ok);
    oled.display();
  }
}
