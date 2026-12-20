constexpr int pulsePin = 3;
constexpr int dirPin = 2;
constexpr int buttonPin = 0;

// Return true once per press, after the contact has settled.
bool pressed() {
  static int previous = HIGH;
  static int stable = HIGH;
  static unsigned long changed = 0;
  int sample = digitalRead(buttonPin);
  if (sample != previous) {
    previous = sample;
    changed = millis();
  }
  if (sample == stable || millis() - changed < 25) return false;
  stable = sample;
  return stable == LOW;
}

bool runStage(unsigned durationMs, unsigned periodUs) {
  unsigned long start = millis();
  while (millis() - start < durationMs) {
    if (pressed()) return false;
    if (periodUs == 0) {
      delay(1);
      continue;
    }
    unsigned long tick = micros();
    digitalWrite(pulsePin, HIGH);
    delayMicroseconds(50);
    digitalWrite(pulsePin, LOW);
    while (micros() - tick < periodUs) {
      if (pressed()) return false;
      delay(1);
    }
  }
  return true;
}

void setup() {
  pinMode(pulsePin, OUTPUT);
  digitalWrite(pulsePin, LOW);
  pinMode(dirPin, OUTPUT);
  digitalWrite(dirPin, HIGH);
  pinMode(buttonPin, INPUT_PULLUP);
  Serial.begin(115200);
  while (digitalRead(buttonPin) == LOW) delay(1);
}

void loop() {
  if (Serial.read() == '?') Serial.println("TB6600_BUTTON READY");
  if (pressed() && runStage(30000, 25000) && runStage(4000, 0)) {
    runStage(10000, 10000);
  }
  delay(1);
}
