#pragma once

// Small, dependency-free SSD1306 (128x64 or 128x32) text display.
// It uses only Wire from the ESP32 Arduino core. Text is ASCII, upper-case.

#include <Arduino.h>
#include <Wire.h>

class OledMini {
 public:
  bool begin(uint8_t height = 64, uint8_t address = 0x3C, TwoWire &wire = Wire) {
    wire_ = &wire;
    address_ = address;
    height_ = (height == 32) ? 32 : 64;
    ready_ = false;
    memset(framebuffer_, 0, sizeof(framebuffer_));

    if (!command(0xAE)) return false;             // display off
    if (!command(0xD5, 0x80)) return false;       // clock divide
    if (!command(0xA8, height_ == 32 ? 0x1F : 0x3F)) return false;
    if (!command(0xD3, 0x00)) return false;       // no vertical offset
    if (!command(0x40)) return false;             // start line 0
    if (!command(0x8D, 0x14)) return false;       // internal charge pump on
    if (!command(0x20, 0x00)) return false;       // horizontal addressing
    if (!command(0xA1)) return false;             // segment remap
    if (!command(0xC8)) return false;             // COM scan descending
    if (!command(0xDA, 0x12)) return false;       // COM pins for 128x64/128x32
    if (!command(0x81, 0xCF)) return false;       // contrast
    if (!command(0xD9, 0xF1)) return false;       // pre-charge
    if (!command(0xDB, 0x40)) return false;       // VCOMH
    if (!command(0xA4)) return false;             // display follows RAM
    if (!command(0xA6)) return false;             // normal, not inverted
    if (!command(0xAF)) return false;             // display on
    ready_ = true;
    clear();
    return ready_;
  }

  bool ready() const { return ready_; }

  void clear() {
    if (!ready_) return;
    memset(framebuffer_, 0, sizeof(framebuffer_));
    flush();
  }

  // row 0..3 for a 128x64 panel; row 0..1 for a 128x32 panel.
  // A row occupies one 8-pixel page; the following page is left blank.
  void printLine(uint8_t row, const char *text) {
    if (!ready_ || text == nullptr) return;
    const uint8_t rows = height_ / 16;
    if (row >= rows) return;
    const uint8_t page = row * 2;
    uint8_t *line = framebuffer_ + page * 128;
    memset(line, 0, 128);
    uint8_t column = 0;
    while (*text && column + 3 <= 128) {
      const Glyph *glyph = findGlyph(*text++);
      for (uint8_t y = 0; y < 5; ++y) {
        const uint8_t bits = glyph->rows[y];
        for (uint8_t x = 0; x < 3; ++x) {
          if (bits & (1U << (2 - x))) line[column + x] |= (1U << y);
        }
      }
      column += 4;
    }
  }

  void flush() {
    if (!ready_ || wire_ == nullptr) return;
    const uint8_t pages = height_ / 8;
    for (uint8_t page = 0; page < pages; ++page) {
      if (!command((uint8_t)(0xB0 | page))) break;
      if (!command(0x00)) break;
      if (!command(0x10)) break;
      const uint8_t *data = framebuffer_ + page * 128;
      for (uint8_t offset = 0; offset < 128; offset += 16) {
        wire_->beginTransmission(address_);
        wire_->write(0x40);  // data stream
        for (uint8_t i = 0; i < 16; ++i) wire_->write(data[offset + i]);
        wire_->endTransmission();
      }
    }
  }

 private:
  struct Glyph {
    char ch;
    uint8_t rows[5];
  };

  // Compact 3x5 font, sufficient for status text. Unknown characters become '?'.
  static const Glyph *font() {
    static const Glyph FONT[] = {
        {' ', {0b000, 0b000, 0b000, 0b000, 0b000}},
        {'0', {0b111, 0b101, 0b101, 0b101, 0b111}},
        {'1', {0b010, 0b110, 0b010, 0b010, 0b111}},
        {'2', {0b111, 0b001, 0b111, 0b100, 0b111}},
        {'3', {0b111, 0b001, 0b111, 0b001, 0b111}},
        {'4', {0b101, 0b101, 0b111, 0b001, 0b001}},
        {'5', {0b111, 0b100, 0b111, 0b001, 0b111}},
        {'6', {0b111, 0b100, 0b111, 0b101, 0b111}},
        {'7', {0b111, 0b001, 0b010, 0b010, 0b010}},
        {'8', {0b111, 0b101, 0b111, 0b101, 0b111}},
        {'9', {0b111, 0b101, 0b111, 0b001, 0b111}},
        {'A', {0b010, 0b101, 0b111, 0b101, 0b101}},
        {'B', {0b110, 0b101, 0b110, 0b101, 0b110}},
        {'C', {0b011, 0b100, 0b100, 0b100, 0b011}},
        {'D', {0b110, 0b101, 0b101, 0b101, 0b110}},
        {'E', {0b111, 0b100, 0b110, 0b100, 0b111}},
        {'F', {0b111, 0b100, 0b110, 0b100, 0b100}},
        {'G', {0b011, 0b100, 0b101, 0b101, 0b011}},
        {'H', {0b101, 0b101, 0b111, 0b101, 0b101}},
        {'I', {0b111, 0b010, 0b010, 0b010, 0b111}},
        {'J', {0b001, 0b001, 0b001, 0b101, 0b010}},
        {'K', {0b101, 0b101, 0b110, 0b101, 0b101}},
        {'L', {0b100, 0b100, 0b100, 0b100, 0b111}},
        {'M', {0b101, 0b111, 0b111, 0b101, 0b101}},
        {'N', {0b101, 0b111, 0b111, 0b111, 0b101}},
        {'O', {0b111, 0b101, 0b101, 0b101, 0b111}},
        {'P', {0b110, 0b101, 0b110, 0b100, 0b100}},
        {'Q', {0b010, 0b101, 0b101, 0b111, 0b011}},
        {'R', {0b110, 0b101, 0b110, 0b101, 0b101}},
        {'S', {0b011, 0b100, 0b010, 0b001, 0b110}},
        {'T', {0b111, 0b010, 0b010, 0b010, 0b010}},
        {'U', {0b101, 0b101, 0b101, 0b101, 0b111}},
        {'V', {0b101, 0b101, 0b101, 0b101, 0b010}},
        {'W', {0b101, 0b101, 0b111, 0b111, 0b101}},
        {'X', {0b101, 0b101, 0b010, 0b101, 0b101}},
        {'Y', {0b101, 0b101, 0b010, 0b010, 0b010}},
        {'Z', {0b111, 0b001, 0b010, 0b100, 0b111}},
        {':', {0b000, 0b010, 0b000, 0b010, 0b000}},
        {'-', {0b000, 0b000, 0b111, 0b000, 0b000}},
        {'.', {0b000, 0b000, 0b000, 0b000, 0b010}},
        {'/', {0b001, 0b001, 0b010, 0b100, 0b100}},
        {'%', {0b101, 0b001, 0b010, 0b100, 0b101}},
        {'+', {0b000, 0b010, 0b111, 0b010, 0b000}},
        {'?', {0b110, 0b001, 0b010, 0b000, 0b010}},
        {'!', {0b010, 0b010, 0b010, 0b000, 0b010}},
        {'=', {0b000, 0b111, 0b000, 0b111, 0b000}},
    };
    return FONT;
  }

  static const Glyph *findGlyph(char c) {
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    const Glyph *table = font();
    const size_t count = 46;
    for (size_t i = 0; i < count; ++i) {
      if (table[i].ch == c) return &table[i];
    }
    return &table[43];  // '?'
  }

  bool command(uint8_t a) {
    wire_->beginTransmission(address_);
    wire_->write(0x00);  // command stream
    wire_->write(a);
    return wire_->endTransmission() == 0;
  }

  bool command(uint8_t a, uint8_t b) {
    wire_->beginTransmission(address_);
    wire_->write(0x00);
    wire_->write(a);
    wire_->write(b);
    return wire_->endTransmission() == 0;
  }

  TwoWire *wire_ = nullptr;
  uint8_t address_ = 0x3C;
  uint8_t height_ = 64;
  bool ready_ = false;
  uint8_t framebuffer_[8 * 128] = {};
};
