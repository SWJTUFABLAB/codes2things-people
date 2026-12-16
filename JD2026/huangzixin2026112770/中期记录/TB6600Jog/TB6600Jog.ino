constexpr uint8_t pulsePin = 3;
constexpr uint8_t directionPin = 2;

void jog(bool direction) {
  digitalWrite(directionPin, direction ? HIGH : LOW);
  delay(2);
  for (int i = 0; i < 20; ++i) {
    digitalWrite(pulsePin, HIGH);
    delayMicroseconds(50);
    digitalWrite(pulsePin, LOW);
    delay(25);
  }
  Serial.println("DONE 20 PULSES");
}

void setup() {
  pinMode(pulsePin, OUTPUT);
  digitalWrite(pulsePin, LOW);
  pinMode(directionPin, OUTPUT);
  digitalWrite(directionPin, LOW);
  Serial.begin(115200);
}

void loop() {
  switch (Serial.read()) {
    case '?': Serial.println("TB6600_JOG READY"); break;
    case '+': jog(true); break;
    case '-': jog(false); break;
    default: delay(1);
  }
}
