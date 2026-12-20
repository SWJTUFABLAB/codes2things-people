#pragma once
#include "Weigh.h"
#include <stdio.h>
#include <string.h>

// 0 是复用系数，-1 是用空盘和标称净料 1 kg 的满盘做差。
constexpr int refs[] = {50, 100, 200, 250, 300, 500, 1000, -1, 0};
constexpr int reserveG = 10;
constexpr int maxGross = 1500;
constexpr uint32_t longMs = 2000;

struct SwitchInput {
    bool down = false;
    bool last = false;
    uint32_t changed = 0;

    bool edge(bool input, uint32_t now) {
        if (input != last) {
            changed = now;
            last = input;
        }
        if (now - changed < 35 || input == down) return false;
        down = input;
        return true;
    }
};

enum Page { EMPTY_BED, REF_PICK, REMOVE_REF, EMPTY_REEL, PAIR_REMOVE, PAIR_FULL, WEIGHING };

struct Station {
    SwitchInput button, seat;
    WeightWindow samples;
    Batch batch;
    Page page = EMPTY_BED;
    bool smart = true;
    bool pending = false;
    bool wantSave = false;
    bool freshFactor = false;
    bool online = false;
    bool rangeError = false;
    float saved = 0, factor = 0, baseline = 0, tare = 0, pairRaw = 0;
    uint32_t pressed = 0, released = 0, announced = 0;
    const char *notice = "";
    int percent = 0, job = 1, option = 4;
    int lastSlot = -1;

    void tell(const char *text, uint32_t now) {
        notice = text;
        announced = now;
    }

    void go(Page next) {
        page = next;
        pending = false;
        samples.clear();
        notice = "";
    }

    void toggle() {
        smart = !smart;
        batch.clear();
        factor = baseline = tare = pairRaw = 0;
        freshFactor = false;
        lastSlot = -1;
        go(EMPTY_BED);
    }

    void dial(float fraction) {
        percent = lroundf(fraction * 100);
        float g = 1 + fraction * 199;
        if (fabsf(g - job) > 0.75f) job = lroundf(g);
        if (pending || button.down || button.last) return;
        // 留一点回差，免得在两个档位的分界处来回跳。
        float pos = fraction * 9;
        if (pos < option - 0.07f || pos >= option + 1.07f)
            option = pos >= 9 ? 8 : int(pos);
    }

    float grams() const {
        if (!factor || !samples.filled) return 0;
        float g = (samples.mean() - baseline) / factor;
        return fabsf(g)<0.05f ? 0 : g;
    }

    float delta() const {
        return fabsf(samples.mean() - baseline);
    }

    bool stable() const {
        if (!online || rangeError || button.down || button.last) return false;
        if (seat.last != seat.down) return false;
        bool calibrated = smart && factor != 0;
        return samples.steady(calibrated ? factor : 0);
    }

    bool unloaded() const {
        if (seat.down) return false;
        return smart && factor ? fabsf(grams()) <= 3 : delta() <= 1000;
    }

    bool reference(float start, int mass, uint32_t now) {
        float signal = samples.mean() - start;
        float k = signal / mass;
        if (fabsf(signal) < 2000 || fabsf(k) < 1) {
            tell("REF TOO SMALL", now);
            return false;
        }
        if (!samples.steady(k)) {
            tell("REF NOISY - RETRY", now);
            return false;
        }
        if (page == PAIR_FULL) {
            float empty = (pairRaw - baseline) / k;
            if (empty < 1 || empty + mass > maxGross) {
                tell("CHECK PAIR", now);
                return false;
            }
            tare = empty;
        }
        factor = k;
        freshFactor = true;
        return true;
    }

    void startBatch() {
        batch.clear();
        wantSave = freshFactor;
        freshFactor = false;
        go(WEIGHING);
    }

    void confirm(uint32_t now) {
        pending = false;
        if (page == EMPTY_BED) {
            if (seat.down) {
                tell("RELEASE SWITCH",now);
                return;
            }
            baseline = samples.mean();
            if (smart) go(REF_PICK);
            else {
                startBatch();
                batch.armed = true;
            }
        } else if (page == REF_PICK) {
            int ref = refs[option];
            if (ref == 0) {
                if (!saved) tell("NO SAVED CAL",now);
                else if (!unloaded()) tell("REMOVE LOAD",now);
                else {
                    factor = saved;
                    go(EMPTY_REEL);
                }
            } else if (ref < 0) {
                if (!seat.down || delta() < 2000) {
                    tell("SEAT EMPTY REEL",now);
                    return;
                }
                pairRaw = samples.mean();
                go(PAIR_REMOVE);
            } else if (reference(baseline,ref,now)) {
                go(REMOVE_REF);
            }
        } else if (page == EMPTY_REEL) {
            if (!seat.down) tell("SW 0 - ALIGN RIM",now);
            else if (grams() < 1 || grams() > maxGross) tell("CHECK REEL",now);
            else {
                tare = grams();
                startBatch();
            }
        } else if (page == PAIR_FULL) {
            if (!seat.down) tell("SW 0 - ALIGN RIM",now);
            else if (reference(pairRaw,1000,now)) startBatch();
        } else if (page == WEIGHING) {
            if (!unloaded()) tell("UNLOAD FIRST",now);
            else {
                batch.clear();
                tell("CLEARED",now);
            }
        }
    }

    void inputs(bool keyLow, bool switchLow, uint32_t now) {
        if (seat.edge(switchLow,now)) {
            samples.clear();
            if (pending) {
                pending = false;
                tell("SW CHANGED - RETRY",now);
            }
        }
        if (!button.edge(keyLow,now)) return;
        if (button.down) {
            pressed = now;
            notice = "";
            pending = false;
            return;
        }
        // 松手后只派发一次动作。长按切换后不会再触发确认。
        if (now - pressed >= longMs) {
            toggle();
            return;
        }
        if (page == REMOVE_REF || page == PAIR_REMOVE) return;
        if (!online || rangeError) return;
        released = now;
        samples.clear();
        pending = true;
    }

    void update(uint32_t now) {
        if (!online || rangeError) {
            pending = false;
            samples.clear();
            return;
        }
        if (pending) {
            if (now - released > 10000) {
                pending = false;
                tell("UNSTABLE - RETRY",now);
            } else if (stable()) confirm(now);
            return;
        }
        if (!stable()) return;
        if (page == REMOVE_REF || page == PAIR_REMOVE) {
            if (unloaded()) go(page == REMOVE_REF ? EMPTY_REEL : PAIR_FULL);
            return;
        }
        if (page != WEIGHING || batch.count == 3) return;
        int before = batch.count;
        if (smart) {
            if (grams() <= maxGross) batch.sample(grams(),tare,seat.down);
        } else {
            if (unloaded()) batch.armed = true;
            if (batch.armed && seat.down && delta() > 2000) {
                batch.readings[batch.count++] = lroundf(delta());
                batch.armed = false;
            }
        }
        if (before != batch.count) {
            lastSlot = batch.count - 1;
            if (batch.count == 3) notice = "";
            else tell(lastSlot == 0 ? "SAVED A" : "SAVED B",now);
        }
    }
};

struct Display {
    char row[4][32] = {};

    void batchView(const Station &s) {
        const Batch &b = s.batch;
        int best = b.best(s.smart ? s.job + reserveG : 1);
        const bool full = b.count == 3;
        if (s.smart) {
            snprintf(row[0],32,"JOB %dG +%d  %d/3",s.job,reserveG,b.count);
            float gross = s.grams();
            float net = gross - s.tare;
            // 三卷已存好，实时采样只用于超限报警和空台清除。
            const bool preview = !full && !s.unloaded();
            if (!full && (!s.samples.filled || gross > maxGross || gross < -3)) {
                strcpy(row[1],"NET --");
            } else if (preview) {
                if (net < -3) strcpy(row[1],"NET --");
                else snprintf(row[1],32,"NET %dG",net > 0 ? int(floorf(net)) : 0);
            } else if (best >= 0) {
                snprintf(row[1],32,"%c NET %dG",'A'+best,b.readings[best]);
            } else if (b.count) {
                snprintf(row[1],32,"MAX %dG",b.largest());
            } else strcpy(row[1],"NET --");

            if (!full && gross > maxGross) strcpy(row[2],"REMOVE LOAD");
            else if (!full && gross < -3) strcpy(row[2],"CHECK ZERO");
            else if (preview && !s.seat.down)
                snprintf(row[2],32,"GROSS %.0fG SW 0",gross);
            else if (preview && s.seat.down && net < -3) strcpy(row[2],"CHECK TARE");
            else if (!b.count) strcpy(row[2],"NO SAVED REEL");
            else if (best < 0) snprintf(row[2],32,"NEED +%dG",s.job+reserveG-b.largest());
            else snprintf(row[2],32,"USE %c LEFT %dG",'A'+best,b.readings[best]-s.job);
        } else {
            if (full) snprintf(row[0],32,"REL POT %d/100 3/3",s.percent);
            else snprintf(row[0],32,"REL POT %d/100 SW %d",s.percent,s.seat.down);
            if (best < 0) strcpy(row[1],"COMPARE");
            else snprintf(row[1],32,"LIGHT %c",'A'+best);
            if (full || (s.unloaded() && s.stable() && b.count)) {
                int slot = s.percent<34 ? 0 : (s.percent<67 ? 1 : 2);
                if (slot<b.count) snprintf(row[2],32,"%c %d CNT",'A'+slot,b.readings[slot]);
                else snprintf(row[2],32,"%c EMPTY",'A'+slot);
            } else snprintf(row[2],32,"RAW %.0f",s.delta());
        }
        if (s.smart && s.grams()>maxGross) strcpy(row[3],"OVER LIMIT");
        else if (full && s.smart)
            snprintf(row[3],32,"A%dG B%dG C%dG",b.readings[0],b.readings[1],b.readings[2]);
        else if (full) strcpy(row[3],"FULL - TAP 0 CLEAR");
        else if (s.smart && !s.seat.down && !s.unloaded()) {
            if (s.grams() < s.tare - 3) strcpy(row[3],"CHECK TARE / SW 0");
            else strcpy(row[3],"PREVIEW - ALIGN RIM");
        }
        else if (!s.stable()) strcpy(row[3],"WAIT STILL");
        else if (!s.unloaded() && !b.armed) strcpy(row[3],"REMOVE");
        else if (!s.seat.down && !s.unloaded()) strcpy(row[3],"SW 0 - ALIGN RIM");
        else if (s.seat.down) strcpy(row[3],s.smart ? "CHECK TARE" : "LOAD TOO SMALL");
        else snprintf(row[3],32,"PLACE %c",'A'+b.count);
    }

    void render(const Station &s, uint32_t now) {
        memset(row,0,sizeof row);
        const char *mode = s.smart ? "SMART" : "REL";
        snprintf(row[0],32,"%s - HOLD 0 MODE",mode);
        snprintf(row[2],32,"POT %d/100 SW %d",s.percent,s.seat.down);
        strcpy(row[3],"TAP 0 OK");
        if (!s.online || s.rangeError) {
            strcpy(row[1],s.rangeError ? "HX RANGE" : "HX TIMEOUT");
            strcpy(row[3],"CHECK DT9 CLK11");
        } else if (s.page == EMPTY_BED) {
            strcpy(row[1],"EMPTY BED");
            if (s.seat.down) strcpy(row[3],"RELEASE SWITCH");
            else strcpy(row[3],"TAP 0 ZERO");
        } else if (s.page == REF_PICK) {
            strcpy(row[0],"SMART - DIAL REF");
            int ref = refs[s.option];
            if (ref>0) {
                snprintf(row[1],32,"REF %dG",ref);
                snprintf(row[2],32,"CHANGE %.0f CNT",s.delta());
                if (s.delta()<2000) strcpy(row[3],"PLACE REF");
            } else if (ref<0) {
                strcpy(row[1],"PAIR 1KG");
                strcpy(row[2],"EMPTY REEL FIRST");
                if (!s.seat.down) strcpy(row[3],"SW 0 - ALIGN RIM");
            } else {
                strcpy(row[1],"USE SAVED");
                strcpy(row[2],s.saved ? "KEEP BED EMPTY" : "NO SAVED CAL");
                if (!s.saved) strcpy(row[3],"TURN DIAL");
            }
        } else if (s.page == REMOVE_REF || s.page == PAIR_REMOVE) {
            strcpy(row[1],s.page==REMOVE_REF ? "EMPTY REEL" : "PAIR 1KG");
            strcpy(row[2],s.page==REMOVE_REF ? "REMOVE REF FIRST" : "REMOVE EMPTY REEL");
            strcpy(row[3],"WAIT FOR ZERO");
        } else if (s.page == EMPTY_REEL) {
            strcpy(row[1],"EMPTY REEL");
            snprintf(row[2],32,"%.1fG SW %d",s.grams(),s.seat.down);
            if (!s.seat.down) strcpy(row[3],"PLACE EMPTY REEL");
            else if (s.samples.filled == WeightWindow::size && (s.grams()<1 || s.grams()>maxGross))
                strcpy(row[3],"CHECK REEL 1-1500G");
        } else if (s.page == PAIR_FULL) {
            strcpy(row[1],"FULL 1000G");
            strcpy(row[2],"NET 1KG SAME REEL");
            if (!s.seat.down) strcpy(row[3],"SW 0 - ALIGN RIM");
        } else batchView(s);

        if (s.notice[0] && now-s.announced < 2000 && s.online && !s.rangeError)
            strcpy(row[3],s.notice);
        if (s.pending) {
            unsigned left = 10 - (now - s.released) / 1000;
            snprintf(row[3],32,"KEEP STILL %uS",left);
        }
        if (s.button.down) {
            if (now-s.pressed>=longMs)
                strcpy(row[3],s.smart ? "RELEASE FOR REL" : "RELEASE FOR SMART");
            else strcpy(row[3],"KEY 0 - HOLD FOR MODE");
        }
    }
};

