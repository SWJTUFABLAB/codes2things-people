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

    float trimmed(int start, int n, int32_t *spread = nullptr) const {
        int32_t values[size];
        int32_t total = 0;
        for (int i = 0; i < n; ++i) {
            int32_t x = readings[(start + i) % size];
            total += x;
            int j = i;
            while (j > 0 && x < values[j-1]) {
                values[j] = values[j-1];
                --j;
            }
            values[j] = x;
        }
        if (n < 5) return n ? float(total) / n : 0;
        if (spread) *spread = values[n-2] - values[1];
        return float(total - values[0] - values[n-1]) / (n-2);
    }

    float mean() const {
        return trimmed(0,filled);
    }

    bool steady(float units) const {
        if (filled != size) return false;
        float limit = units == 0 ? 1500.0f : 6.0f * fabsf(units);
        int32_t spread = 0;
        float center = trimmed(next,size,&spread);
        if (spread > limit) return false;
        // 刚放盘或取盘时，最新读数不能当作离群点丢掉。
        if (fabsf(readings[(next+size-1)%size] - center) > limit) return false;
        float drift = trimmed(next+6,5) - trimmed(next,5);
        return fabsf(drift) <= limit / 2;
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

