/*
 * Cyber Aquarium - ESP32-S2 Mini + 0.96" 128x64 SSD1306 OLED (I2C)
 *
 * Wiring seen in the reference photos:
 *   OLED GND -> S2 Mini GND   (left edge, 2nd pin, outer row)
 *   OLED VDD -> S2 Mini 3V3   (right edge, 1st pin, outer row)
 *   OLED SCK -> GPIO 33       (left edge, 5th pin, outer row)
 *   OLED SDA -> GPIO 35       (left edge, 6th pin, outer row)
 *
 * NOTE: SDA is on GPIO35 and SCL is on GPIO33.  This is the reverse of the
 * common "SDA=33, SCL=35" convention; the pins below match the photographed
 * wiring.  setup() also probes the bus and, if no SSD1306 answers, retries once
 * with the two signal pins exchanged, which makes a hand-made Dupont loom more
 * forgiving.
 *
 * Libraries (Arduino IDE Library Manager):
 *   - Adafruit SSD1306
 *   - Adafruit GFX Library
 *   (Adafruit BusIO is installed automatically as a dependency)
 *
 * Board: LOLIN S2 Mini  (or ESP32S2 Dev Module, USB CDC On Boot: Enabled)
 *
 * Controls:
 *   BOOT button (GPIO0) : short press -> next state, stops the auto demo
 *   Serial @ 115200     : IDLE / THINK / WAIT / DONE / ERROR / NEXT / DEMO / HOLD
 *                         STOP / HELP / STATUS
 *
 * The 0.96" panel is monochrome and only 128x64.  It cannot reproduce the
 * colour 240x240 TFT from the video, so this sketch keeps the same idea:
 * ASCII neon fish, bubbles, swaying seaweed, sparkles and the five statuses
 * (idle / thinking / waiting / done / error), scaled down for the OLED.
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

// ---------------------------------------------------------------------------
// User configuration
// ---------------------------------------------------------------------------
#define I2C_SDA_PIN       35
#define I2C_SCL_PIN       33
#define OLED_I2C_ADDR     0x3C
#define I2C_CLOCK_HZ      400000UL

#define SCREEN_W          128
#define SCREEN_H          64
#define FRAME_MS          33          // ~30 FPS, limited by the 400 kHz I2C bus
#define SCREEN_ROTATION   0           // 0..3; use 2 if the picture is upside down

#define ONBOARD_LED_PIN   15          // active-high LED on the LOLIN S2 Mini
#define BOOT_BUTTON_PIN   0           // BOOT button, active-low

// 1 = show all five states automatically after power-up (nice for a first test)
// 0 = stay in IDLE until a serial command or the BOOT button changes the state
#define AUTO_DEMO_AT_BOOT 1

// ---------------------------------------------------------------------------
// Display
// ---------------------------------------------------------------------------
Adafruit_SSD1306 oled(SCREEN_W, SCREEN_H, &Wire, -1);

// ---------------------------------------------------------------------------
// States and text
// ---------------------------------------------------------------------------
enum FishState : uint8_t {
  ST_IDLE = 0,
  ST_THINK,
  ST_WAIT,
  ST_DONE,
  ST_ERROR,
  ST_COUNT
};

const char *const kStateNames[ST_COUNT] = {
  "IDLE", "THINK", "WAIT", "DONE", "ERROR"
};

// The labels come straight from the reference video's five status cards.
const char *const kStateLabels[ST_COUNT] = {
  "", "thinking...", "hey?hey?", "done!", "oops!!!"
};

const uint16_t kDemoDurationMs[ST_COUNT] = {
  9000,   // idle
  9000,   // thinking...
  6500,   // hey?hey?
  6500,   // done!
  4500    // oops!!!
};

// ---------------------------------------------------------------------------
// Small 8x8 icon for the "done" fish (ASCII "v" is used for everything else)
// ---------------------------------------------------------------------------
static const uint8_t kCheckIcon[8] PROGMEM = {
  0x00, // ........
  0x01, // .......#
  0x03, // ......##
  0x06, // .....###
  0x8C, // #...##..
  0xD8, // ##.##...
  0x70, // .###....
  0x20  // ..#.....
};

// ---------------------------------------------------------------------------
// Fish tokens
// ---------------------------------------------------------------------------
enum Token : uint8_t {
  TOK_O = 0,
  TOK_SPIN,
  TOK_QUESTION,
  TOK_CHECK,
  TOK_BANG,
  TOK_STAR
};

static const char kSpinner[4] = { '|', '/', '-', '\\' };

// Fish drawing is built from 7 "characters":
//   left  : < o ))) ><
//   right : >< ((( o >
// The token gets an 8-pixel-wide slot so the check bitmap fits.
const int8_t kFishWidth = 43;

struct Fish {
  float x;
  int8_t laneY;
  int8_t dir;              // +1 = swimming right, -1 = swimming left
  uint8_t ambientToken;    // used for the two decorative fish
  uint8_t phase;           // de-synchronises vertical bobbing
};

Fish fishes[3] = {
  { 76.0f,  5, -1, TOK_O,    0 },  // top decorative fish
  { 31.0f, 26, +1, TOK_O,    1 },  // hero fish: follows the current state
  { 18.0f, 47, -1, TOK_STAR, 2 }   // bottom decorative fish
};

// ---------------------------------------------------------------------------
// Bubbles
// ---------------------------------------------------------------------------
struct Bubble {
  float x;
  float y;
  float vy;      // pixels / second, upward
  float phase;
  uint8_t radius;
};

const uint8_t kBubbleCount = 10;
Bubble bubbles[kBubbleCount];

// ---------------------------------------------------------------------------
// Animation state
// ---------------------------------------------------------------------------
uint8_t fishState = ST_IDLE;
bool demoMode = (AUTO_DEMO_AT_BOOT != 0);
uint32_t stateStartedAt = 0;
uint32_t lastFrameAt = 0;
float animTime = 0.0f;             // seconds since boot, for animation
uint32_t rngState = 0x9E3779B9u;

String serialLine;

// ---------------------------------------------------------------------------
// Tiny deterministic PRNG (the sketch never needs cryptographic randomness)
// ---------------------------------------------------------------------------
uint32_t nextRandom() {
  uint32_t x = rngState;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  rngState = x;
  return x;
}

float randomUnit() {
  return (nextRandom() & 0xFFFFu) / 65535.0f;
}

// ---------------------------------------------------------------------------
// State helpers
// ---------------------------------------------------------------------------
Token tokenForState(uint8_t state) {
  switch (state) {
    case ST_THINK: return TOK_SPIN;
    case ST_WAIT:  return TOK_QUESTION;
    case ST_DONE:  return TOK_CHECK;
    case ST_ERROR: return TOK_BANG;
    default:       return TOK_O;
  }
}

float heroSpeedForState(uint8_t state) {
  switch (state) {
    case ST_THINK: return 11.0f;
    case ST_WAIT:  return 0.0f;
    case ST_DONE:  return 40.0f;
    case ST_ERROR: return 0.0f;
    default:       return 24.0f;
  }
}

void printHelp() {
  Serial.println(F("Cyber Aquarium commands:"));
  Serial.println(F("  IDLE | THINK | WAIT | DONE | ERROR"));
  Serial.println(F("  NEXT   - next state and stop the demo"));
  Serial.println(F("  DEMO   - restart the auto demo"));
  Serial.println(F("  HOLD   - stop the demo and keep the current state"));
  Serial.println(F("  STATUS - show current state"));
}

void setState(uint8_t newState, bool byDemo) {
  if (newState >= ST_COUNT) newState = ST_IDLE;
  fishState = newState;
  stateStartedAt = millis();
  if (!byDemo) demoMode = false;

  if (Serial) {
    Serial.print(F("state="));
    Serial.print(kStateNames[fishState]);
    Serial.print(F(" demo="));
    Serial.println(demoMode ? F("on") : F("off"));
  }
}

void handleCommand(String command) {
  command.trim();
  command.toUpperCase();
  if (command.length() == 0) return;

  if (command == "IDLE") {
    setState(ST_IDLE, false);
  } else if (command == "THINK" || command == "THINKING") {
    setState(ST_THINK, false);
  } else if (command == "WAIT" || command == "WAITING") {
    setState(ST_WAIT, false);
  } else if (command == "DONE") {
    setState(ST_DONE, false);
  } else if (command == "ERROR" || command == "OOPS") {
    setState(ST_ERROR, false);
  } else if (command == "NEXT") {
    setState((fishState + 1) % ST_COUNT, false);
  } else if (command == "DEMO") {
    demoMode = true;
    setState(ST_IDLE, true);
  } else if (command == "HOLD" || command == "STOP") {
    demoMode = false;
    stateStartedAt = millis();
    if (Serial) Serial.println(F("demo=off"));
  } else if (command == "STATUS") {
    if (Serial) {
      Serial.print(F("state="));
      Serial.print(kStateNames[fishState]);
      Serial.print(F(" demo="));
      Serial.println(demoMode ? F("on") : F("off"));
    }
  } else if (command == "HELP" || command == "?") {
    printHelp();
  } else if (command.length() == 1 && command[0] >= '0' && command[0] <= '4') {
    setState((uint8_t)(command[0] - '0'), false);
  } else {
    if (Serial) {
      Serial.print(F("unknown command: "));
      Serial.println(command);
      printHelp();
    }
  }
}

void readSerialCommands() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (serialLine.length() > 0) {
        handleCommand(serialLine);
        serialLine = "";
      }
    } else if (c >= 32 && c <= 126 && serialLine.length() < 24) {
      serialLine += c;
    }
  }
}

// Returns true once per short press (active-low, debounced).
bool bootButtonPressed() {
  static bool lastReading = false;
  static uint32_t lastChangeAt = 0;

  bool reading = (digitalRead(BOOT_BUTTON_PIN) == LOW);
  if (reading != lastReading && (millis() - lastChangeAt) > 35) {
    lastReading = reading;
    lastChangeAt = millis();
    if (reading) return true;
  }
  return false;
}

// ---------------------------------------------------------------------------
// Drawing primitives
// ---------------------------------------------------------------------------
void drawPlus(int x, int y, int radius) {
  oled.drawFastHLine(x - radius, y, radius * 2 + 1, SSD1306_WHITE);
  oled.drawFastVLine(x, y - radius, radius * 2 + 1, SSD1306_WHITE);
}

void drawToken(int x, int y, Token token, char spinnerChar) {
  if (token == TOK_CHECK) {
    oled.drawBitmap(x, y, kCheckIcon, 8, 8, SSD1306_WHITE);
    return;
  }

  char c = 'o';
  switch (token) {
    case TOK_SPIN:     c = spinnerChar; break;
    case TOK_QUESTION: c = '?';         break;
    case TOK_BANG:     c = '!';         break;
    case TOK_STAR:     c = '*';         break;
    default:           c = 'o';         break;
  }

  oled.setCursor(x + 1, y);
  oled.write(c);
}

// Draws one 43-pixel-wide ASCII fish.  (x,y) is the top-left corner.
void drawFish(int x, int y, bool facingRight, Token token, char spinnerChar) {
  if (facingRight) {
    oled.setCursor(x, y);
    oled.print(F("><((("));
    drawToken(x + 30, y, token, spinnerChar);
    oled.setCursor(x + 38, y);
    oled.write('>');
  } else {
    oled.setCursor(x, y);
    oled.write('<');
    drawToken(x + 6, y, token, spinnerChar);
    oled.setCursor(x + 14, y);
    oled.print(F(")))><"));
  }
}

void drawCenteredLabel(int centerX, int y, const char *text) {
  int width = (int)strlen(text) * 6 - 1;
  int x = centerX - width / 2;
  if (x < 1) x = 1;
  if (x + width > SCREEN_W - 1) x = SCREEN_W - 1 - width;
  if (y < 0) y = 0;

  oled.setCursor(x, y);
  oled.print(text);
}

// Swaying seaweed.  Each plant is a single-pixel wavy stem with tiny leaves.
void drawPlant(int baseX, int height, float phase, bool flowers) {
  int lastX = baseX;
  int lastY = SCREEN_H - 1;

  for (int i = 0; i < height; ++i) {
    int y = SCREEN_H - 1 - i;
    float sway = sinf(animTime * 2.0f + i * 0.33f + phase) * 2.0f;
    int x = baseX + (int)lroundf(sway);
    if (x < 1) x = 1;
    if (x > SCREEN_W - 2) x = SCREEN_W - 2;

    if (i > 0) {
      oled.drawLine(lastX, lastY, x, y, SSD1306_WHITE);
    } else {
      oled.drawPixel(x, y, SSD1306_WHITE);
    }

    if (i % 5 == 2) {
      oled.drawPixel(x - 1, y, SSD1306_WHITE);
      oled.drawPixel(x + 1, y, SSD1306_WHITE);
    }

    lastX = x;
    lastY = y;

    if (i == height - 1) {
      if (flowers) {
        drawPlus(x, y, 1);
      } else {
        oled.drawPixel(x, y - 1, SSD1306_WHITE);
      }
    }
  }
}

void drawPlants() {
  bool flowers = (fishState == ST_DONE);
  drawPlant(6, 24, 0.2f, flowers);
  drawPlant(13, 16, 1.7f, flowers);
  drawPlant(116, 21, 3.1f, flowers);
  drawPlant(123, 13, 4.4f, flowers);
}

void resetBubble(Bubble &bubble, bool fromBottom) {
  bubble.x = randomUnit() * SCREEN_W;
  bubble.y = fromBottom ? (SCREEN_H + randomUnit() * 8.0f)
                        : (randomUnit() * SCREEN_H);
  bubble.vy = 9.0f + randomUnit() * 20.0f;
  bubble.phase = randomUnit() * 6.2831853f;
  bubble.radius = (nextRandom() % 3 == 0) ? 2 : 1;
}

void initBubbles() {
  for (uint8_t i = 0; i < kBubbleCount; ++i) {
    resetBubble(bubbles[i], false);
  }
}

void updateBubbles(float dt) {
  for (uint8_t i = 0; i < kBubbleCount; ++i) {
    Bubble &bubble = bubbles[i];
    bubble.y -= bubble.vy * dt;
    bubble.x += sinf(animTime * 1.4f + bubble.phase) * 4.0f * dt;

    if (bubble.x < 2.0f) bubble.x = 2.0f;
    if (bubble.x > SCREEN_W - 3.0f) bubble.x = SCREEN_W - 3.0f;
    if (bubble.y < -3.0f) {
      resetBubble(bubble, true);
    }
  }
}

void drawBubbles() {
  for (uint8_t i = 0; i < kBubbleCount; ++i) {
    const Bubble &bubble = bubbles[i];
    oled.drawCircle((int)lroundf(bubble.x), (int)lroundf(bubble.y),
                    bubble.radius, SSD1306_WHITE);
  }
}

// A handful of twinkling specks all over the water.
const uint8_t kSparkX[] = { 11, 37, 63, 89, 105, 24, 72, 120 };
const uint8_t kSparkY[] = {  2, 21,  6, 38,   8, 57, 59,  44 };
const uint8_t kSparkCount = sizeof(kSparkX) / sizeof(kSparkX[0]);

void drawAmbientSparkles() {
  float threshold = (fishState == ST_DONE) ? 0.05f : 0.55f;

  for (uint8_t i = 0; i < kSparkCount; ++i) {
    float twinkle = sinf(animTime * 2.7f + i * 1.9f);
    if (twinkle > threshold) {
      int radius = ((i % 3) == 0) ? 1 : 0;
      drawPlus(kSparkX[i], kSparkY[i], radius);
    }
  }
}

// Effects around the hero fish for each active state.
void drawStateEffects(int heroX, int heroY, int heroDir) {
  int cx = heroX + 21;
  int cy = heroY + 3;

  if (fishState == ST_THINK) {
    // Small idea particles orbiting the fish.
    for (int i = 0; i < 6; ++i) {
      float angle = animTime * 2.1f + i * 1.0471976f;
      int x = cx + (int)lroundf(cosf(angle) * 22.0f);
      int y = cy + (int)lroundf(sinf(angle) * 9.0f);
      if ((i % 2) == 0) {
        drawPlus(x, y, 0);
      } else {
        oled.drawPixel(x, y, SSD1306_WHITE);
      }
    }
  } else if (fishState == ST_DONE) {
    // Celebration sparkles and tiny flower-like bursts.
    for (int i = 0; i < 5; ++i) {
      float angle = animTime * 0.9f + i * 1.2566371f;
      int x = cx + (int)lroundf(cosf(angle) * 25.0f);
      int y = cy + (int)lroundf(sinf(angle) * 11.0f);
      if (sinf(animTime * 5.0f + i * 1.7f) > 0.1f) {
        drawPlus(x, y, 1);
      }
    }
  } else if (fishState == ST_ERROR) {
    // A few broken horizontal scan lines at the screen edges.
    int tick = (int)(animTime * 12.0f);
    for (int i = 0; i < 3; ++i) {
      int y = (tick * 29 + i * 23 + 9) % SCREEN_H;
      int len = 4 + ((tick * 13 + i * 7) % 8);
      if (i == 0) {
        oled.fillRect(0, y, len, 1, SSD1306_WHITE);
      } else if (i == 1) {
        oled.fillRect(SCREEN_W - len, y, len, 1, SSD1306_WHITE);
      } else {
        int x = (tick * 17 + 31) % (SCREEN_W - len);
        oled.fillRect(x, y, len, 1, SSD1306_WHITE);
      }
    }
  }

  // heroDir is currently unused for effects, but keep it in the signature so
  // it is easy to add head-facing effects later.
  (void)heroDir;
}

// Advance the hero and the two decorative fish.
void updateFish(float dt) {
  for (uint8_t i = 0; i < 3; ++i) {
    Fish &fish = fishes[i];

    float speed;
    if (i == 1) {
      speed = heroSpeedForState(fishState);
    } else if (i == 0) {
      speed = 16.0f;
    } else {
      speed = 11.0f;
    }

    fish.x += speed * fish.dir * dt;

    if (fish.x <= 0.0f) {
      fish.x = 0.0f;
      fish.dir = +1;
    } else if (fish.x >= (SCREEN_W - kFishWidth)) {
      fish.x = SCREEN_W - kFishWidth;
      fish.dir = -1;
    }
  }
}

// ---------------------------------------------------------------------------
// Frame rendering
// ---------------------------------------------------------------------------
void renderFrame() {
  oled.clearDisplay();

  // A one-pixel horizontal shake for the error state.
  int glitch = 0;
  if (fishState == ST_ERROR) {
    glitch = ((int)(animTime * 1000.0f) / 70) % 3 - 1;
  }

  int heroX = (int)lroundf(fishes[1].x) + glitch;
  int heroY = fishes[1].laneY
              + (int)lroundf(sinf(animTime * 1.5f + fishes[1].phase) * 1.1f);
  int heroDir = fishes[1].dir;

  drawPlants();
  drawAmbientSparkles();
  drawBubbles();
  drawStateEffects(heroX, heroY, heroDir);

  char spinnerChar = kSpinner[((int)(animTime * 10.0f)) & 3];

  for (uint8_t i = 0; i < 3; ++i) {
    const Fish &fish = fishes[i];
    int x = (int)lroundf(fish.x);
    if (i == 1) x += glitch;
    int y = fish.laneY
            + (int)lroundf(sinf(animTime * 1.5f + fish.phase) * 1.1f);

    Token token = (i == 1) ? tokenForState(fishState)
                           : (Token)fish.ambientToken;

    drawFish(x, y, fish.dir > 0, token, spinnerChar);
  }

  const char *label = kStateLabels[fishState];
  if (label[0] != '\0') {
    drawCenteredLabel(heroX + 21, heroY - 11, label);
  }

  oled.display();
}

void updateStatusLed() {
  bool on = false;

  switch (fishState) {
    case ST_THINK:
      on = ((millis() / 120) & 1) != 0;
      break;
    case ST_WAIT:
      on = ((millis() / 500) & 1) != 0;
      break;
    case ST_DONE:
      on = true;
      break;
    case ST_ERROR:
      on = ((millis() / 80) & 1) != 0;
      break;
    default:
      on = false;
      break;
  }

  digitalWrite(ONBOARD_LED_PIN, on ? HIGH : LOW);
}

// Probe the two addresses used by SSD1306 modules.  Adafruit_SSD1306::begin()
// does not actually verify that a device acknowledged, so this check is done
// explicitly.
uint8_t probeDisplayAddress() {
  if (OLED_I2C_ADDR != 0x3D) {
    Wire.beginTransmission(OLED_I2C_ADDR);
    if (Wire.endTransmission() == 0) return OLED_I2C_ADDR;
  }
  Wire.beginTransmission(0x3D);
  if (Wire.endTransmission() == 0) return 0x3D;
  return 0;
}

bool startDisplay(int sdaPin, int sclPin, uint8_t &addressOut) {
  Wire.begin(sdaPin, sclPin);
  Wire.setClock(I2C_CLOCK_HZ);
  delay(20);

  uint8_t address = probeDisplayAddress();
  if (address == 0) return false;

  addressOut = address;
  // periphBegin = false: keep the custom SDA/SCL pins configured above.
  return oled.begin(SSD1306_SWITCHCAPVCC, address, true, false);
}

// ---------------------------------------------------------------------------
// Arduino entry points
// ---------------------------------------------------------------------------
void setup() {
  pinMode(ONBOARD_LED_PIN, OUTPUT);
  digitalWrite(ONBOARD_LED_PIN, LOW);
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

  Serial.begin(115200);
  rngState = (uint32_t)millis() ^ 0xA5C3F19Bu;
  if (rngState == 0) rngState = 0x9E3779B9u;

  // First try the pin order seen in the photos: SDA=35, SCL=33.  If the two
  // signal wires happen to be reversed, try the other order too.  This is safe
  // because both pins are ordinary 3.3 V GPIOs, and it makes the sketch much
  // friendlier while checking a hand-made Dupont wiring loom.
  uint8_t displayAddress = 0;
  bool found = startDisplay(I2C_SDA_PIN, I2C_SCL_PIN, displayAddress);

  if (!found) {
    Wire.end();
    found = startDisplay(I2C_SCL_PIN, I2C_SDA_PIN, displayAddress);
    if (found) {
      Serial.println(F("OLED found with SDA and SCL reversed."));
    }
  }

  if (!found) {
    Serial.println(F("SSD1306 not found at 0x3C/0x3D."));
    Serial.println(F("Check: OLED VDD->3V3, GND->GND,"));
    Serial.println(F("       SDA->GPIO35, SCK/SCL->GPIO33."));
    Serial.println(F("Also check that all four Dupont wires are actually seated."));
    for (;;) {
      digitalWrite(ONBOARD_LED_PIN, !digitalRead(ONBOARD_LED_PIN));
      delay(150);
    }
  }

  Serial.print(F("OLED OK at 0x"));
  Serial.println(displayAddress, HEX);

  oled.setRotation(SCREEN_ROTATION);
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextWrap(false);
  oled.display();

  initBubbles();

  stateStartedAt = millis();
  lastFrameAt = millis();

  Serial.println();
  Serial.println(F("Cyber Aquarium ready."));
  printHelp();
}

void loop() {
  readSerialCommands();

  if (bootButtonPressed()) {
    setState((fishState + 1) % ST_COUNT, false);
  }

  uint32_t now = millis();

  if (demoMode && (now - stateStartedAt) >= kDemoDurationMs[fishState]) {
    setState((fishState + 1) % ST_COUNT, true);
  }

  if ((now - lastFrameAt) >= FRAME_MS) {
    uint32_t elapsed = now - lastFrameAt;
    lastFrameAt = now;

    // Clamp long pauses (e.g. after opening a serial port) so fish do not jump.
    float dt = elapsed / 1000.0f;
    if (dt > 0.10f) dt = 0.10f;

    animTime += dt;
    updateFish(dt);
    updateBubbles(dt);
    renderFrame();
  }

  updateStatusLed();
}