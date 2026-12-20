#include <Adafruit_NeoPixel.h>
#include <U8g2lib.h>

// ========== 引脚定义 ==========
#define LED_PIN     18
#define BUZZER_PIN  10

// ========== 灯珠数量配置 ==========
#define RING_NUM    8              // 环形灯实际 8 颗（你原来写 12，已改）
#define BAR_NUM     8              // 灯条固定 8 颗
#define LED_TOTAL   (BAR_NUM + RING_NUM)   // 共 16 颗，串在一条数据线上

Adafruit_NeoPixel pixels(LED_TOTAL, LED_PIN, NEO_GRB + NEO_KHZ800);

// ========== OLED 屏幕配置 ==========
// SCL=GPIO9, SDA=GPIO8（软件 I2C）
U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(
  U8G2_R0,
  /* clock=*/ 9,
  /* data=*/ 8,
  /* reset=*/ U8X8_PIN_NONE
);

// ========== 4 个槽位 ==========
const int slotPins[4] = {1, 2, 4, 5};
const char* slotNames[4] = {"KEY ", "CARD", "BUDS", "CUP "};
bool slotIn[4];

// ========== 计时变量 ==========
unsigned long lastBlinkMs = 0;
unsigned long lastScreenMs = 0;
bool blinkOn = false;

void setup() {
  Serial.begin(115200);

  // 开关初始化
  for (int i = 0; i < 4; i++) {
    pinMode(slotPins[i], INPUT_PULLUP);
  }
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);

  // 灯初始化
  pixels.begin();
  pixels.setBrightness(60);
  pixels.clear();
  pixels.show();

  // OLED 初始化
  u8g2.begin();
  u8g2.setFont(u8g2_font_6x10_tr);
}

void loop() {
  int missingCount = 0;

  // 读取 4 个开关：按下=有东西压着=忘带；弹起=空槽=带齐了
  for (int i = 0; i < 4; i++) {
    slotIn[i] = !digitalRead(slotPins[i]);
    if (slotIn[i]) missingCount++;   // 有东西压着 = 还没拿走 = 缺
  }

  bool allReady = (missingCount == 0);  // 全空 = 带齐

  // 报警闪烁节拍：300ms 翻转
  if (!allReady && millis() - lastBlinkMs >= 300) {
    lastBlinkMs = millis();
    blinkOn = !blinkOn;
  }

  // 刷新灯光和蜂鸣器
  renderLights(allReady, blinkOn);
  renderBuzzer(allReady, blinkOn);

  // 每 200ms 刷新一次屏幕
  if (millis() - lastScreenMs >= 200) {
    lastScreenMs = millis();
    updateScreen(missingCount, allReady);
  }
}

// ========== 灯光渲染 ==========
void renderLights(bool allReady, bool blinkPhase) {
  pixels.clear();

  // 灯条 8 颗：每 2 颗对应一个格子（0-1钥匙 / 2-3卡片 / 4-5耳机 / 6-7水杯）
  for (int i = 0; i < 4; i++) {
    for (int k = 0; k < 2; k++) {
      int idx = i * 2 + k;
      if (slotIn[i]) {                     // 这个格子有东西 = 忘带
        if (blinkPhase) pixels.setPixelColor(idx, pixels.Color(255, 0, 0)); // 红闪
      } else {                             // 空槽 = 带齐
        pixels.setPixelColor(idx, pixels.Color(0, 255, 0));                 // 绿常亮
      }
    }
  }

  // 环形灯：整体状态
  for (int i = BAR_NUM; i < LED_TOTAL; i++) {
    if (allReady) {
      pixels.setPixelColor(i, pixels.Color(0, 255, 0));       // 全带齐 = 绿常亮
    } else if (blinkPhase) {
      pixels.setPixelColor(i, pixels.Color(255, 0, 0));       // 有遗漏 = 红闪
    }
  }

  pixels.show();
}

// ========== 蜂鸣器控制 ==========
void renderBuzzer(bool allReady, bool blinkPhase) {
  if (allReady) {
    noTone(BUZZER_PIN);
  } else if (blinkPhase) {
    tone(BUZZER_PIN, 1200);
  } else {
    noTone(BUZZER_PIN);
  }
}

// ========== 屏幕显示 ==========
void updateScreen(int missing, bool allReady) {
  u8g2.clearBuffer();

  // 标题
  u8g2.drawStr(0, 10, "GoTray Check");
  u8g2.drawLine(0, 13, 127, 13);

  // 4 个槽位状态
  for (int i = 0; i < 4; i++) {
    int y = 25 + i * 10;
    u8g2.drawStr(0, y, slotNames[i]);

    if (slotIn[i]) {
      u8g2.drawStr(70, y, "MISS");   // 有东西压着 = 还没拿 = 缺
    } else {
      u8g2.drawStr(70, y, "OK");     // 空槽 = 已带走
    }
  }

  // 底部状态
  u8g2.drawLine(0, 53, 127, 53);
  if (allReady) {
    u8g2.drawStr(0, 63, "ALL READY");
  } else {
    u8g2.drawStr(0, 63, "MISSING: ");
    u8g2.setCursor(55, 63);
    u8g2.print(missing);
  }

  u8g2.sendBuffer();
}
