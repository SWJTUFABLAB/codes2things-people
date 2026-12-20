#pragma once
#include <Wire.h>

// 128x64 单色屏。照片不能确认主控型号，若确认是 SH1106，改为 true。
constexpr bool SH1106_PANEL = false;

class Panel {
    uint8_t addr = 0;
    uint8_t frame[1024] = {};
    uint8_t sent[1024] = {};
    bool first = true;

    bool writeBlock(uint8_t mode, const uint8_t *data, size_t len) {
        Wire.beginTransmission(addr);
        Wire.write(mode);
        Wire.write(data, len);
        return Wire.endTransmission() == 0;
    }

    void draw(int x, int y, char c, int zoom) {
        static const char keys[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-+.:/? ";
        static const uint8_t glyph[][5] = {
            {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
            {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
            {54,73,73,73,54},{6,73,73,41,30},
            {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
            {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
            {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
            {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
            {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
            {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
            {3,4,120,4,3},{97,81,73,69,67},
            {8,8,8,8,8},{8,8,62,8,8},{0,96,96,0,0},{0,54,54,0,0},
            {32,16,8,4,2},{2,1,81,9,6},{0,0,0,0,0}
        };
        const char *key = strchr(keys, c);
        if (!key) return;
        for (int col = 0; col < 5 * zoom; ++col) {
            for (int row = 0; row < 7 * zoom; ++row) {
                if (!(glyph[key - keys][col / zoom] & (1 << (row / zoom)))) continue;
                int py = y + row;
                frame[py / 8 * 128 + x + col] |= 1 << (py % 8);
            }
        }
    }

public:
    bool begin() {
        for (uint8_t i = 0x3c; i <= 0x3d; ++i) {
            Wire.beginTransmission(i);
            if (Wire.endTransmission() == 0) {
                addr = i;
                break;
            }
        }
        if (!addr) return false;
        const uint8_t init[] = {
            0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0xa1,0xc8,0xda,0x12,
            0x81,0x88,0xd9,0xf1,0xdb,0x40,0xa4,0xa6
        };
        const uint8_t ssd[] = {0x8d,0x14,0x20,0x02,0xaf};
        const uint8_t sh[] = {0xad,0x8b,0xaf};
        if (!writeBlock(0,init,sizeof init)) return false;
        first = true;
        if (SH1106_PANEL) return writeBlock(0,sh,sizeof sh);
        return writeBlock(0,ssd,sizeof ssd);
    }

    void line(int row, const char *text) {
        memset(frame + row * 256, 0, 256);
        int zoom = strlen(text) <= 10 ? 2 : 1;
        int x = 1;
        while (*text && x + zoom * 5 <= 128) {
            draw(x, row * 16 + (zoom == 1 ? 4 : 1), *text++, zoom);
            x += zoom * 6;
        }
    }

    bool flush() {
        for (int page = 0; page < 8; ++page) {
            int off = page * 128;
            if (!first && !memcmp(frame + off,sent + off,128)) continue;
            uint8_t cmd[] = {uint8_t(0xb0 + page),uint8_t(SH1106_PANEL ? 2 : 0),0x10};
            if (!writeBlock(0,cmd,3)) return false;
            for (int i = 0; i < 128; i += 16) {
                if (!writeBlock(0x40,frame + off + i,16)) return false;
            }
            memcpy(sent + off,frame + off,128);
        }
        first = false;
        return true;
    }
};

