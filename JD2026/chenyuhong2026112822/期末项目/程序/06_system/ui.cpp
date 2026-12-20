#include "ui.h"

#if FEATURE_TFT
#include <SPI.h>
#include <Adafruit_ST7735.h>
static Adafruit_ST7735 tft(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
#endif

#define UI_BLACK  0x0000
#define UI_WHITE  0xFFFF
#define UI_GRAY   0x8410
#define UI_GREEN  0x07E0
#define UI_YELLOW 0xFFE0
#define UI_CYAN   0x07FF
#define UI_RED    0xF800

static uint16_t actualColor(const UiModel& m) {
  if (m.state == ST_ESTOP) return UI_RED;
  if (m.targetRpm > 0) {
    float diff = fabsf((float)m.actualRpm - (float)m.targetRpm);
    float tol = (float)m.targetRpm * 0.05f;
    if (tol < 20.0f) tol = 20.0f;
    return (diff <= tol) ? UI_GREEN : UI_YELLOW;
  }
  return (m.actualRpm > 0) ? UI_YELLOW : UI_WHITE;
}

static uint16_t stateColor(SystemState s) {
  switch (s) {
    case ST_ESTOP:  return UI_RED;
    case ST_DONE:   return UI_GREEN;
    case ST_IDLE:   return UI_WHITE;
    case ST_MANUAL: return UI_YELLOW;
    default:        return UI_CYAN;
  }
}

void Ui::begin() {
#if FEATURE_TFT
  // LOLIN S2 Mini 默认 SPI 是 SCK=7/MOSI=11；这里必须用屏幕实际接的 9/10。
  SPI.begin(PIN_TFT_SCK, PIN_TFT_MISO, PIN_TFT_MOSI, -1);
#if TFT_TAB == 1
  tft.initR(INITR_BLACKTAB);
#elif TFT_TAB == 2
  tft.initR(INITR_REDTAB);
#elif TFT_TAB == 3
  tft.initR(INITR_GREENTAB);
#else
#error "TFT_TAB 只能是 1/2/3"
#endif
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(UI_BLACK);
  tft.setTextWrap(false);

  tft.setTextColor(UI_WHITE, UI_BLACK);
  tft.setTextSize(2);
  tft.setCursor(2, 38);
  tft.print("SpinCoat");
  tft.setTextColor(UI_CYAN, UI_BLACK);
  tft.setTextSize(1);
  tft.setCursor(2, 66);
  tft.print("S2 Mini  system");
  tft.setCursor(2, 78);
  tft.print("Booting...");
#endif
}

void Ui::setPage(uint8_t page) {
  page_ = page % 2;
}

void Ui::drawHeader(const char* title, uint8_t pageNo) {
#if FEATURE_TFT
  tft.fillRect(0, 0, 160, 11, UI_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(UI_WHITE, UI_BLACK);
  tft.setCursor(2, 1);
  tft.print(title);
  tft.setCursor(132, 1);
  tft.print((unsigned int)pageNo);
  tft.print('/');
  tft.print(2);
  tft.drawFastHLine(0, 11, 160, UI_GRAY);
#else
  (void)title;
  (void)pageNo;
#endif
}

void Ui::drawRunStatic() {
#if FEATURE_TFT
  drawHeader("SpinCoat", 1);
  tft.setTextSize(1);
  tft.setTextColor(UI_GRAY, UI_BLACK);
  tft.setCursor(2, 14);
  tft.print("RPM");
  tft.setCursor(98, 14);
  tft.print("TGT");
  tft.setCursor(2, 116);
  tft.print("L/R:page  OK:run/stop");
#endif
}

void Ui::drawRun(const UiModel& m) {
#if FEATURE_TFT
  char buf[32];

  tft.fillRect(0, 22, 94, 26, UI_BLACK);
  tft.setTextSize(3);
  tft.setTextColor(actualColor(m), UI_BLACK);
  tft.setCursor(2, 24);
  tft.print((unsigned int)m.actualRpm);

  tft.fillRect(94, 22, 66, 18, UI_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(UI_WHITE, UI_BLACK);
  tft.setCursor(96, 24);
  tft.print((unsigned int)m.targetRpm);

  tft.fillRect(94, 42, 66, 10, UI_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(m.autoMode ? UI_CYAN : UI_YELLOW, UI_BLACK);
  tft.setCursor(96, 43);
  tft.print(m.autoMode ? "AUTO" : "MAN");

  tft.fillRect(0, 52, 120, 18, UI_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(stateColor(m.state), UI_BLACK);
  tft.setCursor(2, 54);
  if (m.state == ST_ESTOP) {
    tft.print(m.estopActive ? "ESTOP" : "ESTOP REL");
  } else {
    tft.print(stateName(m.state));
  }

  tft.fillRect(0, 72, 158, 10, UI_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(UI_WHITE, UI_BLACK);
  if (m.state == ST_ESTOP) {
    tft.setCursor(2, 73);
    tft.print(m.estopActive ? "E-STOP ACTIVE" : "RELEASE + OK");
  } else if (m.state == ST_SPIN1) {
    snprintf(buf, sizeof(buf), "T+%lu/%us", (unsigned long)(m.stateElapsedMs / 1000UL), (unsigned)m.t1Sec);
    tft.setCursor(2, 73);
    tft.print(buf);
  } else if (m.state == ST_SPIN2) {
    snprintf(buf, sizeof(buf), "T+%lu/%us", (unsigned long)(m.stateElapsedMs / 1000UL), (unsigned)m.t2Sec);
    tft.setCursor(2, 73);
    tft.print(buf);
  } else {
    snprintf(buf, sizeof(buf), "T+%lus", (unsigned long)(m.stateElapsedMs / 1000UL));
    tft.setCursor(2, 73);
    tft.print(buf);
  }

  tft.fillRect(0, 86, 158, 10, UI_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(UI_WHITE, UI_BLACK);
  snprintf(buf, sizeof(buf), "P1 %u  P2 %u", (unsigned)m.p1Rpm, (unsigned)m.p2Rpm);
  tft.setCursor(2, 87);
  tft.print(buf);

  tft.fillRect(0, 98, 158, 10, UI_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(UI_GRAY, UI_BLACK);
  snprintf(buf, sizeof(buf), "POT %u/4095", (unsigned)m.potRaw);
  tft.setCursor(2, 99);
  tft.print(buf);
#endif
}

void Ui::drawSetStatic() {
#if FEATURE_TFT
  drawHeader("SET", 2);
  const char* labels[] = {"P1 rpm", "P2 rpm", "T1 s", "T2 s", "MODE"};
  tft.setTextSize(1);
  for (uint8_t i = 0; i < 5; i++) {
    tft.setTextColor(UI_GRAY, UI_BLACK);
    tft.setCursor(14, 18 + i * 19);
    tft.print(labels[i]);
  }
  tft.setCursor(2, 116);
  tft.print("UP/DN sel L/R adj OK back");
#endif
}

void Ui::drawSet(const UiModel& m) {
#if FEATURE_TFT
  for (uint8_t i = 0; i < 4; i++) {
    int16_t y = 18 + i * 19;
    uint16_t vals[4] = {m.p1Rpm, m.p2Rpm, m.t1Sec, m.t2Sec};
    tft.fillRect(96, y, 62, 18, UI_BLACK);
    tft.setTextSize(2);
    tft.setTextColor(UI_WHITE, UI_BLACK);
    tft.setCursor(100, y);
    tft.print((unsigned)vals[i]);
  }

  int16_t my = 18 + 4 * 19;
  tft.fillRect(96, my, 62, 18, UI_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(m.autoMode ? UI_CYAN : UI_YELLOW, UI_BLACK);
  tft.setCursor(100, my);
  tft.print(m.autoMode ? "AUTO" : "MAN");

  tft.fillRect(0, 14, 12, 100, UI_BLACK);
  uint8_t sel = m.selectedField % 5;
  tft.setTextSize(2);
  tft.setTextColor(UI_CYAN, UI_BLACK);
  tft.setCursor(2, 18 + sel * 19);
  tft.print(">");
#endif
}

void Ui::update(const UiModel& m) {
#if FEATURE_TFT
  if (page_ != lastPage_) {
    lastPage_ = page_;
    tft.fillScreen(UI_BLACK);
    if (page_ == 0) {
      drawRunStatic();
    } else {
      drawSetStatic();
    }
  }
  if (page_ == 0) {
    drawRun(m);
  } else {
    drawSet(m);
  }
#else
  (void)m;
#endif
}
