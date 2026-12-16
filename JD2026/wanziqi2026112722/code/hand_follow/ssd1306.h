// ============================================================
//  ssd1306.h  —  极简 SSD1306 128x64 I2C 驱动 + 绘图工具
//  不依赖任何第三方库（只用 Arduino 自带 Wire），可直接烧录。
//  硬件：OLED 0.96 寸，SSD1306，I2C 地址一般 0x3C（少数 0x3D）
// ============================================================
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "font8x8.h"

#define OLED_W 128
#define OLED_H 64
#define OLED_PAGES (OLED_H / 8)

class Display {
 public:
  uint8_t addr = 0x3C;

  bool begin(uint8_t sda, uint8_t scl, uint8_t i2cAddr = 0x3C) {
    addr = i2cAddr;
    Wire.begin(sda, scl);
    Wire.setClock(400000);
    delay(60);
    if (!probe()) {
      if (addr == 0x3C) {
        addr = 0x3D;
        if (!probe()) return false;
      } else {
        return false;
      }
    }
    static const uint8_t initSeq[] = {
        0xAE,        // display off
        0xD5, 0x80,  // clock div
        0xA8, 0x3F,  // multiplex 64
        0xD3, 0x00,  // display offset
        0x40,        // start line 0
        0x8D, 0x14,  // charge pump on
        0x20, 0x00,  // horizontal addressing
        0xA1,        // seg remap
        0xC8,        // com scan dec
        0xDA, 0x12,  // com pins
        0x81, 0x8F,  // contrast
        0xD9, 0xF1,  // precharge
        0xDB, 0x40,  // vcomh
        0xA4,        // display follows RAM
        0xA6,        // normal (not inverted)
        0x2E,        // no scroll
        0xAF         // display on
    };
    for (uint8_t i = 0; i < sizeof(initSeq); i++) cmd(initSeq[i]);
    clear();
    flush();
    return true;
  }

  void clear() { memset(buf, 0, sizeof(buf)); }

  void flush() {
    for (uint8_t page = 0; page < OLED_PAGES; page++) {
      cmd(0xB0 | page);
      cmd(0x00);
      cmd(0x10);
      const uint8_t *p = buf + page * OLED_W;
      for (uint8_t off = 0; off < OLED_W; off += 64) {
        Wire.beginTransmission(addr);
        Wire.write(0x40);
        for (uint8_t i = 0; i < 64; i++) Wire.write(p[off + i]);
        Wire.endTransmission();
      }
    }
  }

  inline void pixel(int16_t x, int16_t y, bool on = true) {
    if (x < 0 || y < 0 || x >= OLED_W || y >= OLED_H) return;
    uint8_t *b = &buf[(y >> 3) * OLED_W + x];
    if (on) *b |= (1 << (y & 7));
    else *b &= ~(1 << (y & 7));
  }

  void hline(int16_t x, int16_t y, int16_t w, bool on = true) {
    for (int16_t i = 0; i < w; i++) pixel(x + i, y, on);
  }
  void vline(int16_t x, int16_t y, int16_t h, bool on = true) {
    for (int16_t i = 0; i < h; i++) pixel(x, y + i, on);
  }
  void rect(int16_t x, int16_t y, int16_t w, int16_t h, bool on = true) {
    hline(x, y, w, on);
    hline(x, y + h - 1, w, on);
    vline(x, y, h, on);
    vline(x + w - 1, y, h, on);
  }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, bool on = true) {
    for (int16_t j = 0; j < h; j++) {
      int16_t yy = y + j;
      if (yy < 0 || yy >= OLED_H) continue;
      for (int16_t i = 0; i < w; i++) pixel(x + i, yy, on);
    }
  }
  void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, bool on = true) {
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    fillRect(x + r, y, w - 2 * r, h, on);
    fillRect(x, y + r, r, h - 2 * r, on);
    fillRect(x + w - r, y + r, r, h - 2 * r, on);
    fillCircle(x + r, y + r, r, on);
    fillCircle(x + w - 1 - r, y + r, r, on);
    fillCircle(x + r, y + h - 1 - r, r, on);
    fillCircle(x + w - 1 - r, y + h - 1 - r, r, on);
  }
  void circle(int16_t cx, int16_t cy, int16_t r, bool on = true) {
    int16_t x = r, y = 0, err = 1 - r;
    while (x >= y) {
      pixel(cx + x, cy + y, on); pixel(cx + y, cy + x, on);
      pixel(cx - y, cy + x, on); pixel(cx - x, cy + y, on);
      pixel(cx - x, cy - y, on); pixel(cx - y, cy - x, on);
      pixel(cx + y, cy - x, on); pixel(cx + x, cy - y, on);
      y++;
      if (err < 0) err += 2 * y + 1;
      else { x--; err += 2 * (y - x) + 1; }
    }
  }
  void fillCircle(int16_t cx, int16_t cy, int16_t r, bool on = true) {
    for (int16_t y = -r; y <= r; y++)
      for (int16_t x = -r; x <= r; x++)
        if (x * x + y * y <= r * r) pixel(cx + x, cy + y, on);
  }
  void line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, bool on = true) {
    int16_t dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int16_t dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy;
    while (true) {
      pixel(x0, y0, on);
      if (x0 == x1 && y0 == y1) break;
      int16_t e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  }
  void thickLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t t, bool on = true) {
    for (uint8_t i = 0; i < t; i++) line(x0, y0 + i, x1, y1 + i, on);
  }

  // 8x8 字体，每个字符占 8x8（自动转大写，屏幕小写看不清）
  void char8(int16_t x, int16_t y, char c, uint8_t scale = 1, bool on = true) {
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c < 32 || c > 127) return;
    const uint8_t *g = FONT8X8[(uint8_t)(c - 32)];
    for (uint8_t row = 0; row < 8; row++) {
      uint8_t bits = g[row];
      for (uint8_t col = 0; col < 8; col++) {
        if (bits & (1 << (7 - col))) {
          if (scale == 1) pixel(x + col, y + row, on);
          else fillRect(x + col * scale, y + row * scale, scale, scale, on);
        }
      }
    }
  }
  void text8(int16_t x, int16_t y, const char *s, uint8_t scale = 1, bool on = true) {
    int16_t cx = x;
    while (*s) {
      char8(cx, y, *s, scale, on);
      cx += 8 * scale;
      if (cx > OLED_W - 8 * scale) break;
      s++;
    }
  }
  int16_t textWidth(const char *s, uint8_t scale = 1) { return strlen(s) * 8 * scale; }
  void textCenter(int16_t y, const char *s, uint8_t scale = 1, bool on = true) {
    int16_t w = textWidth(s, scale);
    int16_t x = (OLED_W - w) / 2;
    if (x < 0) x = 0;
    text8(x, y, s, scale, on);
  }

  uint8_t buf[OLED_W * OLED_PAGES];

 private:
  void cmd(uint8_t c) {
    Wire.beginTransmission(addr);
    Wire.write(0x00);
    Wire.write(c);
    Wire.endTransmission();
  }
  void cmd2(uint8_t a, uint8_t b) {
    Wire.beginTransmission(addr);
    Wire.write(0x00);
    Wire.write(a);
    Wire.write(b);
    Wire.endTransmission();
  }
  bool probe() {
    Wire.beginTransmission(addr);
    Wire.write(0x00);
    return Wire.endTransmission() == 0;
  }
};
