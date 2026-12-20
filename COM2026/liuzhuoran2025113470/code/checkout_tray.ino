#include <Adafruit_NeoPixel.h>

#define LED_PIN     18
#define BUZZER_PIN  10

// 灯珠数量（按实际）
#define RING_NUM    8              // 环形灯 8 颗
#define BAR_NUM     8              // 灯条 8 颗
#define LED_TOTAL   (BAR_NUM + RING_NUM)   // 共 16 颗，串在一条数据线上

Adafruit_NeoPixel pixels(LED_TOTAL, LED_PIN, NEO_GRB + NEO_KHZ800);

// 4 个开关：GPIO1 / GPIO2 / GPIO4 / GPIO5
const int slotPins[4] = {1, 2, 4, 5};
bool slotIn[4];

unsigned long lastBlink = 0;
bool blinkOn = false;

void setup() {
  for (int i = 0; i < 4; i++) {
    pinMode(slotPins[i], INPUT_PULLUP);
  }
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);

  pixels.begin();
  pixels.setBrightness(60);
  pixels.clear();
  pixels.show();
}

void loop() {
  // 逻辑（按你确认的）：开关按下=有东西压着=忘带；弹起=空槽=带齐了
  int missing = 0;               // 忘带的件数
  for (int i = 0; i < 4; i++) {
    slotIn[i] = !digitalRead(slotPins[i]);
    if (slotIn[i]) missing++;    // 有东西压着 = 还没拿走 = 缺
  }
  bool allReady = (missing == 0); // 全空 = 带齐

  // 没带齐时才闪烁
  if (!allReady && millis() - lastBlink >= 300) {
    lastBlink = millis();
    blinkOn = !blinkOn;
  }

  pixels.clear();

  // 灯条 8 颗：每 2 颗对应一个格子（0-1钥匙 / 2-3卡片 / 4-5耳机 / 6-7水杯）
  for (int i = 0; i < 4; i++) {
    for (int k = 0; k < 2; k++) {
      int idx = i * 2 + k;
      if (slotIn[i]) {           // 这个格子有东西 = 忘带
        if (blinkOn) pixels.setPixelColor(idx, pixels.Color(255, 0, 0)); // 红闪
      } else {                   // 已拿走 = 带齐
        pixels.setPixelColor(idx, pixels.Color(0, 255, 0));              // 绿常亮
      }
    }
  }

  // 环形灯 8 颗：整体状态
  for (int i = BAR_NUM; i < LED_TOTAL; i++) {
    if (allReady) {
      pixels.setPixelColor(i, pixels.Color(0, 255, 0));       // 全带齐 = 绿常亮
    } else if (blinkOn) {
      pixels.setPixelColor(i, pixels.Color(255, 0, 0));       // 有遗漏 = 红闪
    }
  }

  pixels.show();

  // 蜂鸣器：还有东西忘带就响
  if (!allReady && blinkOn) {
    tone(BUZZER_PIN, 1200);
  } else {
    noTone(BUZZER_PIN);
  }
}
