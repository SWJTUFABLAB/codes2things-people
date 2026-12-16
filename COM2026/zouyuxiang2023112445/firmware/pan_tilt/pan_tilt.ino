// ===================== H5 舵机驱动测试（pan/tilt） =====================
// board: ESP32-S3-CAM N16R8  serial 115200 (COM9, USB CDC On Boot MUST be Disabled)
// wiring: pan orange=GPIO40, tilt orange=GPIO41, brown=GND (common w/ board), red=ext 5V
//
// serial commands:
//   a        auto sweep
//   s        stop + center
//   d        power off (ledcDetach)
//   e        power on
//   p<deg>   set pan (clamped 30-150)
//   t<deg>   set tilt (clamped 60-120)
//   m        3-point test for current meter
//
// limits from active-perception spec (pan 30-150 = +-60, tilt 60-120 = +-30).
// limits protect plastic gears - clamped inside functions.

static const int PIN_PAN = 40;
static const int PIN_TILT = 41;

static const float PAN_MIN = 30, PAN_MAX = 150;
static const float TILT_MIN = 60, TILT_MAX = 120;

static const uint32_t SERVO_FREQ = 50;      // 50Hz
static const uint32_t SERVO_RES = 16;       // 16bit，duty 0~65535

bool powered = true;
bool sweeping = false;
unsigned long t0 = 0;

float pan = 90, tilt = 90;   // 当前角度，上电回中位

int dutyOf(float deg) {
  // 0.5ms(0°)~2.5ms(180°)，周期 20ms
  int us = 500 + (int)(constrain(deg, 0.0f, 180.0f) / 180.0f * 2000.0f);
  return (long)us * 65535 / 20000;
}

void writeServos() {
  float p = constrain(pan, PAN_MIN, PAN_MAX);   // 硬钳位
  float t = constrain(tilt, TILT_MIN, TILT_MAX);
  ledcWrite(PIN_PAN, dutyOf(p));
  ledcWrite(PIN_TILT, dutyOf(t));
}

void setPan(float d)  { pan = constrain(d, PAN_MIN, PAN_MAX);  writeServos();
                        Serial.printf("[pan] %.1f\n", pan); }
void setTilt(float d) { tilt = constrain(d, TILT_MIN, TILT_MAX); writeServos();
                        Serial.printf("[tilt] %.1f\n", tilt); }

void powerOn() {
  ledcAttach(PIN_PAN, SERVO_FREQ, SERVO_RES);
  ledcAttach(PIN_TILT, SERVO_FREQ, SERVO_RES);
  pan = 90; tilt = 90;
  writeServos();
  powered = true; sweeping = false;
  Serial.println("power ON, center 90/90");
}

void powerOff() {
  ledcDetach(PIN_PAN);
  ledcDetach(PIN_TILT);
  powered = false; sweeping = false;
  Serial.println("power OFF (ledcDetach, move by hand)");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("===== H5 pan/tilt servo test =====");
  Serial.println("pan=GPIO40 tilt=GPIO41 50Hz 0.5-2.5ms lim pan30-150 tilt60-120");
  Serial.println("cmd: a=sweep s=stop d=off e=on p<deg> t<deg> m=current-test");
  powerOn();
  t0 = millis();
}

// 3-point test sequence
// 每点停 1.5s，配合万用表读电流
float seq[] = {90, PAN_MIN, 90, PAN_MAX, 90};
float tseq[] = {90, TILT_MIN, 90, TILT_MAX, 90};
int seqIdx = 0, seqPhase = 0;
unsigned long seqT = 0;
bool seqRunning = false;

void seqStep() {
  if (millis() - seqT < 1500) return;
  seqT = millis();
  if (seqIdx >= 5) { seqRunning = false; Serial.println("3-point test done"); return; }
  if (seqPhase == 0) { setPan(seq[seqIdx]); seqPhase = 1; }
  else               { setTilt(tseq[seqIdx]); seqPhase = 0; seqIdx++; }
}

// triangle 0->1->0, period = 2*period s
float tri(float period, float t) {
  float ph = fmodf(t / period, 2.0f);
  return ph < 1.0f ? ph : 2.0f - ph;
}

void loop() {
  // sweep: pan 16s full-travel, tilt 32s
  if (sweeping && powered) {
    float t = (millis() - t0) / 1000.0f;
    pan  = PAN_MIN  + (PAN_MAX  - PAN_MIN)  * tri(8.0f,  t);
    tilt = TILT_MIN + (TILT_MAX - TILT_MIN) * tri(16.0f, t);
    writeServos();
  }
  if (seqRunning) seqStep();

  // 串口命令
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'a') { if (!powered) powerOn(); sweeping = true; t0 = millis();
                    Serial.println("sweep ON"); }
    else if (c == 's') { sweeping = false; powerOn(); }
    else if (c == 'd') powerOff();
    else if (c == 'e') powerOn();
    else if (c == 'm') { if (!powered) powerOn();
                         sweeping = false; seqIdx = 0; seqPhase = 0;
                         seqT = millis(); seqRunning = true;
                         Serial.println("3-point current test: center-pan-tilt-center"); }
    else if (c == 'p' || c == 't') {
      float d = Serial.parseFloat();
      if (!powered) powerOn();
      if (c == 'p') setPan(d); else setTilt(d);
    }
  }
  delay(5);
}
