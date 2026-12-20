#pragma once
#include <stdint.h>
#include <math.h>

struct WeightWindow {
    static const int size = 11;
    int32_t readings[size] = {};
    int filled = 0;
    int next = 0;
    uint32_t last = 0;

    void clear() {
        filled = 0;
        next = 0;
    }

    void feed(int32_t raw, uint32_t now) {
        if (filled && now - last < 85) return;
        if (filled && now - last > 380) clear();
        readings[next] = raw;
        next = (next + 1) % size;
        if (filled < size) ++filled;
        last = now;
    }

    int32_t span() const {
        if (!filled) return 0;
        int32_t low = readings[0], high = readings[0];
        for (int i = 1; i < filled; ++i) {
            if (readings[i] < low) low = readings[i];
            if (readings[i] > high) high = readings[i];
        }
        return high - low;
    }

    bool steady(float units) const {
        if (filled != size) return false;
        // 标定前只能用原始计数判断，标定后按 2 g 峰峰值判断。
        return span() <= (units == 0 ? 1000.0f : 2.0f * fabsf(units));
    }

    float mean() const {
        int32_t total = 0;
        for (int i = 0; i < filled; ++i) total += readings[i];
        return filled ? float(total) / filled : 0;
    }
};

struct Batch {
    int readings[3] = {};
    int count = 0;
    bool armed = false;

    void clear() {
        count = 0;
        armed = false;
    }

    bool sample(float gross, float core, bool seated) {
        if (!seated && fabsf(gross) <= 3) armed = true;
        if (!armed || count == 3 || !seated || gross < core + 1) return false;
        readings[count++] = int(floorf(gross - core));
        armed = false;
        return true;
    }

    int best(int required) const {
        int pick = -1;
        for (int i = 0; i < count; ++i) {
            if (readings[i] < required) continue;
            if (pick < 0 || readings[i] < readings[pick]) pick = i;
        }
        return pick;
    }

    int largest() const {
        int mass = 0;
        for (int i = 0; i < count; ++i) {
            if (readings[i] > mass) mass = readings[i];
        }
        return mass;
    }
};