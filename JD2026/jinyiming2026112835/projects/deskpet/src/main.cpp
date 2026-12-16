#include <Wire.h>
#include <math.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <RoboEyesManager.h>
#include "PetVoicePlayer.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_MPU6050 mpu;
RoboEyesManager roboEyesManager(display);
PetVoicePlayer petVoice;

#define I2C_SDA_PIN 5
#define I2C_SCL_PIN 6
#define BUTTON_PIN 7
#define MIC_PIN 4
// GPIO4 is reserved for a future microphone. Without a wired microphone,
// analogRead(GPIO4) floats and can repeatedly reset the idle animation timer.
// Switch to 1 ONLY after an analog microphone is actually connected and tuned.
#define ENABLE_ANALOG_MIC 0

bool buttonPressed = false;
#if ENABLE_ANALOG_MIC
int micValue = 0;
#endif
float accelX = 0, accelY = 0, accelZ = 0;
float gyroX = 0, gyroY = 0, gyroZ = 0;
float temperature = 0;
bool mpuConnected = false;

bool isLifted = false;
bool isTilted = false;

// Motion detection is intentionally separated by event type so a shake
// cannot suppress left/right tilt and a tilt cannot suppress touch reactions.
unsigned long lastShakeTime = 0;
const unsigned long shakeCooldown = 1400;
const float shakeGyroThreshold = 6.80f;      // rad/s ≈ 106 deg/s
const float shakeAccelDeltaThreshold = 5.50f; // m/s², dynamic acceleration
const unsigned long shakeWindowMs = 560;
uint8_t shakeHits = 0;
unsigned long shakeWindowStart = 0;
float previousAccelMagnitude = 9.81f;

// Lift / drop confirmation.
unsigned long liftCandidateStart = 0;
bool liftCandidate = false;
const float liftAccelThreshold = 4.2f;
const unsigned long liftConfirmTime = 420;

// Left/right roll detector with hysteresis.
// A short tilt is enough to trigger; holding the same side does not spam.
const float tiltOnAngle = 14.0f;
const float tiltOffAngle = 8.0f;
int8_t tiltSide = 0; // -1 left, 0 neutral, +1 right
int8_t previousTiltSide = 0;
uint8_t tiltReversals = 0;
unsigned long lastTiltReversalAt = 0;
// If your physical MPU6050 is mounted mirrored, change this to -1.0f.
const float TILT_DIRECTION_SIGN = 1.0f;

void scanI2C() {
  byte error, address;
  int nDevices = 0;
  Serial.println("Scanning for I2C devices...");

  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
    if (error == 0) {
      Serial.print("I2C device found at 0x");
      if (address < 16) Serial.print("0");
      Serial.print(address, HEX);
      if (address == 0x3C || address == 0x3D) Serial.print(" (SSD1306 OLED)");
      else if (address == 0x68 || address == 0x69) Serial.print(" (MPU6050)");
      Serial.println();
      nDevices++;
    }
  }

  Serial.print("Found ");
  Serial.print(nDevices);
  Serial.println(" I2C device(s)\n");
}

void detectMotion() {
  const unsigned long now = millis();

  const float accelMagnitude = sqrtf(accelX * accelX + accelY * accelY + accelZ * accelZ);
  const float gyroMagnitude = sqrtf(gyroX * gyroX + gyroY * gyroY + gyroZ * gyroZ);

  // ---- Lift detection ----
  if (!isLifted) {
    if (accelMagnitude < liftAccelThreshold) {
      if (!liftCandidate) {
        liftCandidate = true;
        liftCandidateStart = now;
      } else if (now - liftCandidateStart >= liftConfirmTime) {
        isLifted = true;
        liftCandidate = false;
        roboEyesManager.isLifted();
      }
    } else {
      liftCandidate = false;
    }
  } else if (accelMagnitude > 9.2f) {
    isLifted = false;
    roboEyesManager.isPutDown();
  }

  // ---- Shake detection ----
  const float accelDelta = fabsf(accelMagnitude - previousAccelMagnitude);
  previousAccelMagnitude = accelMagnitude;

  if (shakeWindowStart == 0 || now - shakeWindowStart > shakeWindowMs) {
    shakeWindowStart = now;
    shakeHits = 0;
  }

  // A shake can be detected from either strong angular motion or a sharp
  // acceleration change. Requiring a burst of hits filters idle noise while
  // still catching normal hand shaking.
  if (gyroMagnitude > shakeGyroThreshold || accelDelta > shakeAccelDeltaThreshold) {
    if (shakeHits < 20) shakeHits++;
  }

  if (shakeHits >= 10 && now - lastShakeTime > shakeCooldown) {
    lastShakeTime = now;
    shakeHits = 0;
    roboEyesManager.isShaken();
  }

  // ---- Left/right tilt detection + continuous eye following ----
  // Use the accelerometer's lateral tilt for direction.  Unlike the old
  // one-shot RBE_E/RBE_W mapping, the manager now receives the actual angle
  // every frame and moves both eyes in the same physical direction.
  // Do not classify a frame as tilt while a strong shake burst is already
  // accumulating; this prevents shake from being hijacked by left/right follow.
  const bool strongShakeFrame = (gyroMagnitude > shakeGyroThreshold * 0.72f) ||
                                 (accelDelta > shakeAccelDeltaThreshold * 0.72f);
  const float yz = sqrtf(accelY * accelY + accelZ * accelZ);
  float signedTiltAngle = atan2f(accelX, yz) * 180.0f / PI;
  signedTiltAngle *= TILT_DIRECTION_SIGN;
  const float tiltAngle = fabsf(signedTiltAngle);

  if (!strongShakeFrame) {
  if (tiltSide == 0) {
    if (tiltAngle > tiltOnAngle && gyroMagnitude < 4.0f) {
      tiltSide = (signedTiltAngle < 0.0f) ? -1 : 1;
    }
  } else if (tiltAngle < tiltOffAngle) {
    tiltSide = 0;
  } else {
    const int8_t newSide = (signedTiltAngle < 0.0f) ? -1 : 1;
    // Count deliberate left<->right reversals. Several clean reversals in a
    // short period are treated as a playful dizzy event, not as anger.
    if (newSide != tiltSide) {
      tiltSide = newSide;
      const unsigned long since = now - lastTiltReversalAt;
      if (previousTiltSide != 0 && previousTiltSide != newSide && since < 1800UL) {
        if (tiltReversals < 10) tiltReversals++;
      } else {
        tiltReversals = 1;
      }
      previousTiltSide = newSide;
      lastTiltReversalAt = now;
      if (tiltReversals >= 4 && now - lastShakeTime > 1500UL) {
        lastShakeTime = now;
        tiltReversals = 0;
        roboEyesManager.isShaken();
      }
    }
  }

  } // !strongShakeFrame

  roboEyesManager.updateTiltFollow(signedTiltAngle, tiltSide);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n\n=== System Starting ===");

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(400000);
  Serial.println("I2C initialized on SDA=5, SCL=6");

  scanI2C();

  Serial.println("Initializing OLED...");
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;) {}
  }
  Serial.println("OLED initialized successfully");

  pinMode(BUTTON_PIN, INPUT_PULLDOWN);
#if ENABLE_ANALOG_MIC
  pinMode(MIC_PIN, INPUT);
#endif
  Serial.println("TTP223/input initialized on pin 7");

  Serial.println("Initializing MPU6050...");
  if (mpu.begin(0x68, &Wire)) {
    Serial.println("MPU6050 initialized successfully!");
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_1000_DEG);
    // 20 Hz keeps noise down while preserving quick hand motion.
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    mpuConnected = true;
  } else {
    Serial.println("MPU6050 not found - continuing without it");
    mpuConnected = false;
  }

  Serial.println("=== System Ready ===");
  roboEyesManager.begin(SCREEN_WIDTH, SCREEN_HEIGHT, 30);
  petVoice.begin();  // LittleFS WAV files + MAX98357A I2S audio task
}

void loop() {
  // TTP223 is active-high.  A short hardware debounce prevents contact noise
  // from becoming ghost presses while INPUT_PULLDOWN keeps the idle level solid.
  static bool touchRawLast = false;
  static bool touchStable = false;
  static unsigned long touchChangedAt = 0;
  const bool touchRaw = digitalRead(BUTTON_PIN);
  if (touchRaw != touchRawLast) {
    touchRawLast = touchRaw;
    touchChangedAt = millis();
  }
  if (millis() - touchChangedAt >= 8) touchStable = touchRaw;
  buttonPressed = touchStable;
#if ENABLE_ANALOG_MIC
  micValue = analogRead(MIC_PIN);
#endif

  if (mpuConnected) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    accelX = a.acceleration.x;
    accelY = a.acceleration.y;
    accelZ = a.acceleration.z;
    gyroX = g.gyro.x;
    gyroY = g.gyro.y;
    gyroZ = g.gyro.z;
    temperature = temp.temperature;
    detectMotion();
  }

  // Uncomment these three lines when tuning physical motion thresholds.
  // Serial.printf("ax=%.2f ay=%.2f az=%.2f | gx=%.2f gy=%.2f gz=%.2f\n",
  //               accelX, accelY, accelZ, gyroX, gyroY, gyroZ);

  // INPUTS FIRST: a real touch/motion event gets priority over idle animation.
  // This prevents idle eye movement from visually competing with a trigger.
  if (buttonPressed) roboEyesManager.isButtonPressed();
  else roboEyesManager.touchReleased();

  // Kept for compatibility with the original project. INMP441 will later
  // replace this analog trigger with proper I2S microphone processing.
#if ENABLE_ANALOG_MIC
  if (micValue > 2900) roboEyesManager.isMicTriggered();
#endif

  // Render AFTER all sensor callbacks so triggered expressions win this frame.
  roboEyesManager.update();
  const uint8_t mood = roboEyesManager.takeVoiceMood();
  if (mood) petVoice.playMood(mood);
  // Sound plays in a separate FreeRTOS task; no update() needed here.
}
