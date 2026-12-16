constexpr int stepPin = 3;
constexpr int dirPin = 2;

void runTimed(unsigned seconds, unsigned periodUs) {
  digitalWrite(dirPin, HIGH);
  delay(2);
  unsigned long start = micros();
  unsigned pulses = 0;
  unsigned long lastHeartbeat = millis();
  while (micros() - start < seconds * 1000000UL) {
    int command = Serial.read();
    if (command == '.') lastHeartbeat = millis();
    if (command == '!' || millis() - lastHeartbeat > 1500) {
      Serial.println("STOPPED");
      return;
    }
    unsigned long tick = micros();
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(50);
    digitalWrite(stepPin, LOW);
    ++pulses;
    while (micros() - tick < periodUs) delay(1);
  }
  Serial.printf("DONE %us %u pulses\n", seconds, pulses);
}

void setup() {
  pinMode(stepPin, OUTPUT);
  digitalWrite(stepPin, LOW);
  pinMode(dirPin, OUTPUT);
  digitalWrite(dirPin, LOW);
  Serial.begin(115200);
}

void loop() {
  switch (Serial.read()) {
    case '?': Serial.println("TB6600_TIMED_V2 READY"); break;
    case 'L': runTimed(30, 25000); break;
    case 'H': runTimed(10, 10000); break;
    default: delay(1);
  }
}
