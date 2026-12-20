#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>
#include "Station.h"
#include "Panel.h"

#ifndef CONFIG_IDF_TARGET_ESP32S2
#error "Choose LOLIN S2 Mini in Tools > Board"
#endif

constexpr int PIN_SDA = 33, PIN_SCL = 35;
constexpr int PIN_DT = 9, PIN_CLK = 11;
constexpr int PIN_SEAT = 7, PIN_POT = 5, PIN_KEY = 0, PIN_LED = 15;

Station station;
Display screen;
Panel oled;
Preferences prefs;
portMUX_TYPE pulseLock = portMUX_INITIALIZER_UNLOCKED;
bool hasScreen = false, hasPrefs = false;
uint32_t lastData = 0, flashAt = 0;
int potAdc = 0;

const char *resetName() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON: return "POWER ON";
        case ESP_RST_EXT: return "EXTERNAL";
        case ESP_RST_SW: return "SOFTWARE";
        case ESP_RST_BROWNOUT: return "BROWNOUT";
        case ESP_RST_PANIC: return "PANIC";
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT: return "WATCHDOG";
        default: return "OTHER";
    }
}

bool readCell(int32_t &value) {
    if (digitalRead(PIN_DT)) return false;
    uint32_t word = 0;
    // 24 位有符号数加第 25 个脉冲，选择下一次 A 通道 128 倍增益。
    // USB 中断若延长 SCK 高电平，HX711 会进入掉电模式。
    portENTER_CRITICAL(&pulseLock);
    for (int i = 0; i < 25; ++i) {
        digitalWrite(PIN_CLK,HIGH);
        delayMicroseconds(1);
        if (i < 24) word = (word << 1) | digitalRead(PIN_DT);
        digitalWrite(PIN_CLK,LOW);
        delayMicroseconds(1);
    }
    portEXIT_CRITICAL(&pulseLock);
    value = int32_t(word ^ 0x800000) - 0x800000;
    station.rangeError = value <= -8388607 || value >= 8388607 || digitalRead(PIN_DT) == LOW;
    return true;
}


void readDial(uint32_t now) {
    static uint32_t sampled = 0;
    static float adc = -1;
    if (now-sampled < 15) return;
    sampled = now;
    potAdc = analogRead(PIN_POT);
    if (adc < 0) adc = potAdc;
    adc += (potAdc-adc)*0.15f;
    station.dial(adc / 4095);
}

void show(uint32_t now) {
    static uint32_t retry = 0, report = 0;
    if (!hasScreen && now-retry >= 4000) {
        retry = now;
        hasScreen = oled.begin();
    }
    screen.render(station,now);
    if (hasScreen) {
        for (int i=0; i<4; i++) oled.line(i,screen.row[i]);
        hasScreen = oled.flush();
    }
    if (now-report >= 600 && Serial) {
        report = now;
        Serial.printf("V3.3 up %lu reset %s | %s | %s | %s | %s | raw %.0f span %ld k %.3f core %.1f seat %d key0 %d ADC5 %d OLED %d\n",
            (unsigned long)(now/1000),resetName(),screen.row[0],screen.row[1],screen.row[2],screen.row[3],
            station.samples.mean(),long(station.samples.span()),station.factor,station.tare,
            station.seat.down,station.button.down,potAdc,hasScreen);
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(PIN_LED,OUTPUT);
    pinMode(PIN_CLK,OUTPUT);
    digitalWrite(PIN_CLK,LOW);
    pinMode(PIN_DT,INPUT_PULLUP);
    pinMode(PIN_KEY,INPUT_PULLUP);
    pinMode(PIN_SEAT,INPUT_PULLUP);
    analogReadResolution(12);
    Wire.begin(PIN_SDA,PIN_SCL,400000);
    Wire.setTimeOut(30);
    hasScreen = oled.begin();
    hasPrefs = prefs.begin("yujuan",false);
    if (hasPrefs) station.saved = prefs.getFloat("factor",0);
    if (!isfinite(station.saved) || fabsf(station.saved)<1) station.saved=0;
    if (hasScreen) {
        oled.line(0,"YUJUAN V3.3");
        oled.line(1,"BOOT");
        oled.line(2,resetName());
        oled.line(3,"USE 0 NOT RST");
        hasScreen = oled.flush();
    }
    delay(1300);
}

void loop() {
    static uint32_t redraw = 0;
    uint32_t now = millis();
    int32_t raw;
    if (readCell(raw)) {
        lastData = now;
        station.online = true;
        if (!station.rangeError) station.samples.feed(raw,now);
    }
    if (now-lastData > 900) station.online = false;
    readDial(now);
    bool wasDown = station.button.down;
    bool wasSeated = station.seat.down;
    station.inputs(digitalRead(PIN_KEY)==LOW,digitalRead(PIN_SEAT)==LOW,now);
    if (wasDown != station.button.down || wasSeated != station.seat.down) {
        redraw = now-150;
        if (Serial) Serial.printf("key0 %d seat %d\n",station.button.down,station.seat.down);
    }

    station.update(now);
    if (station.wantSave) {
        station.wantSave = false;
        station.saved = station.factor;
        bool stored = hasPrefs && prefs.putFloat("factor",station.factor) == sizeof(float);
        station.tell(stored ? "CAL OK - REMOVE" : "RAM ONLY - REMOVE",now);
    }
    if (station.lastSlot>=0) {
        int i = station.lastSlot;
        station.lastSlot = -1;
        flashAt = now;
        if (i == 2) redraw = now-150;
        if (Serial) Serial.printf("SAVED %c %d %s\n",'A'+i,station.batch.readings[i],station.smart ? "g" : "counts");
    }
    bool fault = !station.online || station.rangeError;
    digitalWrite(PIN_LED,station.button.down || (flashAt && now-flashAt<450) || (fault && (now/250)%2));
    if (now-redraw >= 150) {
        redraw = now;
        show(now);
    }
    delay(2);
}
