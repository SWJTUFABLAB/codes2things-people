#include <Arduino.h>
#include <Preferences.h>
#include "Weigh.h"
#include "Panel.h"

#ifndef CONFIG_IDF_TARGET_ESP32S2
#error "Choose LOLIN S2 Mini in Tools > Board"
#endif

constexpr int PIN_SDA = 33, PIN_SCL = 35;
constexpr int PIN_DT = 9, PIN_CLK = 11;
constexpr int PIN_OK = 7, PIN_POT = 5, PIN_KEY = 0, PIN_LED = 15;
constexpr int RESERVE_G = 10;
constexpr int DEFAULT_REF_G = 500;
// 这是软件提示线，不能防止机械过载。先核对量程，扣除托盘等自重。
constexpr int MAX_GROSS_G = 1500;

WeightWindow window;
Batch batch;
Panel oled;
Preferences prefs;
portMUX_TYPE pulseLock = portMUX_INITIALIZER_UNLOCKED;

struct Contact {
    int pin;
    bool state = false;
    bool last = false;
    uint32_t changed = 0;

    bool update(uint32_t now) {
        bool down = digitalRead(pin) == LOW || digitalRead(PIN_KEY) == LOW;
        if (down != last) {
            last = down;
            changed = now;
        }
        if (now - changed < 35 || state == last) return false;
        state = last;
        return true;
    }
};

Contact key{PIN_OK};
enum Stage { ZERO, REFERENCE, PAIR_EMPTY, PAIR_FULL, CORE, RUN, RELATIVE };
Stage stage = ZERO;
float baseline = 0, scale = 0, core = 0, pairEmpty = 0;
int reference = DEFAULT_REF_G, job = 78, fixedJob = 0;
uint32_t keyStart = 0, released = 0, lastData = 0, flashAt = 0;
bool connected = false, badRaw = false, hasScreen = false, hasPrefs = false;
const char *message = "";
uint32_t messageTime = 0;

void notify(const char *s) {
    message = s;
    messageTime = millis();
    Serial.println(s);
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
    badRaw = value <= -8388607 || value >= 8388607 || digitalRead(PIN_DT) == LOW;
    return true;
}

void readPot(uint32_t now) {
    static uint32_t tick = 0;
    static float avg = -1;
    if (now - tick < 15) return;
    tick = now;
    int adc = analogRead(PIN_POT);
    if (avg < 0) avg = adc;
    avg += (adc - avg) * 0.12f;
    float g = 1 + 199 * avg / 4095;
    if (fixedJob) job = fixedJob;
    else if (fabsf(g - job) > 0.75f) job = lroundf(g);
}

float gross() {
    if (!scale || !window.filled) return 0;
    return (window.mean() - baseline) / scale;
}

bool stable() {
    if (!connected || badRaw || millis()-lastData > 380 || key.state || millis() - released < 300) return false;
    return window.steady(stage == RELATIVE || stage == REFERENCE || stage == PAIR_EMPTY || stage == PAIR_FULL ? 0 : scale);
}

void relativeMode() {
    if (!stable()) { notify("WAIT STILL"); return; }
    baseline = window.mean();
    batch.clear();
    stage = RELATIVE;
    window.clear();
    notify("NO GRAMS");
}

void confirm() {
    if (!stable()) {
        notify("WAIT STILL");
        return;
    }
    float raw = window.mean();
    if (stage == ZERO) {
        baseline = raw;
        stage = scale ? CORE : REFERENCE;
        window.clear();
        notify("ZERO OK");
    } else if (stage == PAIR_EMPTY) {
        pairEmpty = raw;
        window.clear();
        stage = PAIR_FULL;
        notify("NOW FULL");
    } else if (stage == REFERENCE || stage == PAIR_FULL) {
        float start = stage == PAIR_FULL ? pairEmpty : baseline;
        float proposed = (raw - start) / reference;
        if (fabsf(raw - start) < 1000 || fabsf(proposed) < 1 ||
            window.span() > fabsf(proposed) * 2) {
            notify("REF ERROR");
            return;
        }
        if (stage == PAIR_FULL && ((pairEmpty - baseline) / proposed < 1 || (raw - baseline) / proposed > MAX_GROSS_G)) {
            notify("PAIR ERROR");
            return;
        }
        scale = proposed;
        bool saved = hasPrefs && prefs.putFloat("factor",scale) == sizeof(float);
        if (stage == PAIR_FULL) {
            core = (pairEmpty - baseline) / scale;
            stage = RUN;
            batch.clear();
        } else stage = CORE;
        window.clear();
        notify(saved ? "CAL OK" : "RAM ONLY");
    } else if (stage == CORE) {
        if (gross() < 1 || gross() > MAX_GROSS_G) {
            notify("CHECK CORE");
            return;
        }
        core = gross();
        batch.clear();
        stage = RUN;
        window.clear();
        notify("REMOVE");
    } else if ((stage == RUN && fabsf(gross()) <= 3) ||
               (stage == RELATIVE && fabsf(raw-baseline) <= 1000)) {
        batch.clear();
        notify("CLEARED");
    } else notify("UNLOAD");
}

void beginCalibration(bool pair, long grams) {
    if (stage == ZERO || stage == RELATIVE) {
        notify("ZERO FIRST");
        return;
    }
    if (grams < 1 || grams > MAX_GROSS_G) {
        notify("BAD MASS");
        return;
    }
    reference = grams;
    batch.clear();
    stage = pair ? PAIR_EMPTY : REFERENCE;
    window.clear();
    notify(pair ? "USE EMPTY" : "PLACE REF");
}

void command(const char *s) {
    long n;
    if (!strcmp(s,"ok")) confirm();
    else if (!strcmp(s,"rel")) relativeMode();
    else if (!strcmp(s,"zero")) {
        stage = ZERO;
        batch.clear();
        window.clear();
        notify("UNLOAD");
    } else if (sscanf(s,"cal %ld",&n) == 1) beginCalibration(false,n);
    else if (sscanf(s,"pair %ld",&n) == 1) beginCalibration(true,n);
    else if (sscanf(s,"tare %ld",&n) == 1 && n > 0 && n < MAX_GROSS_G &&
             scale && (stage == CORE || stage == RUN)) {
        core = n;
        batch.clear();
        stage = RUN;
        notify("TARE OK");
    } else if (!strcmp(s,"core") && scale && stage != ZERO && stage != RELATIVE) {
        batch.clear();
        stage = CORE;
        window.clear();
        notify("EMPTY REEL");
    } else if (!strcmp(s,"clear")) {
        batch.clear();
        notify("CLEARED");
    } else if (!strcmp(s,"pot")) fixedJob = 0;
    else if (sscanf(s,"job %ld",&n) == 1 && n >= 1 && n <= 200) fixedJob = n;
    else Serial.println("ok | rel | zero | cal 500 | pair 1000 | tare 180 | core | clear | job 78 | pot");
}

void readSerial() {
    static char line[48];
    static int len = 0;
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            if (len) {
                line[len] = 0;
                command(line);
                len = 0;
            }
        } else if (len < 47) line[len++] = c;
    }
}

void show(uint32_t now) {
    char title[24] = "YUJUAN S2", a[24] = "", b[24] = "", c[24] = "";
    const char *hint = stable() ? "TAP KEY" : "WAIT STILL";
    if (!connected || badRaw) {
        strcpy(a, badRaw ? "HX RANGE" : "HX TIMEOUT");
        strcpy(b,"CHECK CELL");
        strcpy(c,"DT9 CLK11");
    } else if (stage == RELATIVE) {
        strcpy(title,"REL ONLY - NO GRAMS");
        int best = batch.best(1);
        if (best < 0) strcpy(a,"COMPARE");
        else snprintf(a,sizeof a,"LIGHT %c",'A' + best);
        snprintf(b,sizeof b,"RAW %.0f",fabsf(window.mean()-baseline));
        if (!stable()) strcpy(c,"WAIT STILL");
        else if (batch.count == 3) strcpy(c,"FULL / TAP TO CLEAR");
        else if (!batch.armed) strcpy(c,"REMOVE");
        else snprintf(c,sizeof c,"PLACE %c",'A'+batch.count);
    } else if (stage == RUN) {
        snprintf(title,sizeof title,"JOB %dG +%d  %d/3",job,RESERVE_G,batch.count);
        int best = batch.best(job + RESERVE_G);
        if (!batch.count) strcpy(a,"READY");
        else if (best < 0) snprintf(a,sizeof a,"NEED +%dG",job + RESERVE_G - batch.largest());
        else snprintf(a,sizeof a,"USE %c %dG",'A'+best,batch.readings[best]-job);
        snprintf(b,sizeof b,"GROSS %.0fG",gross());
        if (gross() > MAX_GROSS_G) strcpy(c,"OVER LIMIT");
        else if (!stable()) strcpy(c,"WAIT STILL");
        else if (batch.count == 3) strcpy(c,"FULL / TAP TO CLEAR");
        else if (!batch.armed) strcpy(c,"REMOVE");
        else if (gross() > 3) strcpy(c,"CHECK CORE");
        else snprintf(c,sizeof c,"PLACE %c",'A'+batch.count);
    } else {
        if (stage == ZERO) { strcpy(a,"NO LOAD"); strcpy(b,"HOLD KEY 2S FOR REL"); }
        if (stage == REFERENCE) snprintf(a,sizeof a,"REF %dG",reference);
        if (stage == PAIR_EMPTY || stage == CORE) strcpy(a,"EMPTY REEL");
        if (stage == PAIR_FULL) snprintf(a,sizeof a,"FULL %dG",reference);
        if (stage == CORE) snprintf(b,sizeof b,"W %.1fG",gross());
        else if (stage != ZERO) snprintf(b,sizeof b,"RAW %.0f",window.mean());
        strcpy(c,hint);
    }
    if (connected && !badRaw && *message && now-messageTime < 1250) strcpy(c,message);
    if (hasScreen) {
        oled.line(0,title);
        oled.line(1,a);
        oled.line(2,b);
        oled.line(3,c);
        hasScreen = oled.flush();
    }
    static uint32_t report = 0;
    if (now-report >= 600 && Serial) {
        report = now;
        Serial.printf("%s | %s | %s | %s | raw %.0f span %ld k %.3f core %.1f key %d OLED %d\n",
            title,a,b,c,window.mean(),long(window.span()),scale,core,key.state,hasScreen);
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(PIN_LED,OUTPUT);
    pinMode(PIN_CLK,OUTPUT);
    digitalWrite(PIN_CLK,LOW);
    pinMode(PIN_DT,INPUT_PULLUP);
    pinMode(PIN_KEY,INPUT_PULLUP);
    pinMode(PIN_OK,INPUT_PULLUP);
    analogReadResolution(12);
    Wire.begin(PIN_SDA,PIN_SCL,400000);
    Wire.setTimeOut(30);
    hasScreen = oled.begin();
    hasPrefs = prefs.begin("yujuan",false);
    if (hasPrefs) scale = prefs.getFloat("factor",0);
    if (!isfinite(scale) || fabsf(scale) < 1) scale = 0;
}

void loop() {
    uint32_t now = millis();
    static uint32_t redraw = 0, retry = 0;
    static bool requested = false, requestRelative = false;
    if (key.update(now)) {
        if (key.state) { keyStart = now; requested = false; }
        else {
            released = now;
            requestRelative = now - keyStart >= 2000 && (stage == ZERO || stage == REFERENCE);
            requested = requestRelative || now - keyStart < 2000;
            window.clear();
        }
    }
    int32_t raw;
    if (readCell(raw)) {
        connected = true;
        lastData = now;
        if (badRaw) window.clear();
        else window.feed(raw,now);
    }
    if (now-lastData > 900) {
        connected = false;
        window.clear();
    }
    readPot(now);
    readSerial();
    if (requested && (stable() || now-released > 3500)) {
        requested = false;
        if (requestRelative) relativeMode();
        else confirm();
    }
    if (stage == RELATIVE && stable()) {
        float delta = fabsf(window.mean() - baseline);
        if (delta <= 1000) batch.armed = true;
        if (batch.armed && batch.count < 3 && delta > 2000) {
            batch.readings[batch.count++] = lroundf(delta);
            batch.armed = false;
            flashAt = now;
            Serial.printf("REL %c %ld counts (not grams)\n",'A'+batch.count-1,long(delta));
            notify("SAVED");
        }
    }
    if (stage == RUN && stable() && gross() <= MAX_GROSS_G) {
        if (batch.sample(gross(),core,gross()>3)) {
            flashAt = now;
            Serial.printf("SAVED %c %d g\n",'A'+batch.count-1,batch.readings[batch.count-1]);
            notify("SAVED");
        }
    }
    digitalWrite(PIN_LED, (flashAt && now-flashAt < 450) || ((!connected || badRaw) && (now/250)%2));
    if (!hasScreen && now-retry >= 4000) {
        retry = now;
        hasScreen = oled.begin();
    }
    if (now-redraw >= 200) {
        redraw = now;
        show(now);
    }
    delay(2);
}