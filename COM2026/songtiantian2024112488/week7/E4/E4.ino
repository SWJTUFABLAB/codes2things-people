#define LEDPIN 4
int brightness = 0;
int fadeStep = 5;

void setup() {
  pinMode(LEDPIN, OUTPUT);
}

void loop() {
  analogWrite(LEDPIN, brightness);
  brightness = brightness + fadeStep;

  if (brightness <= 0 || brightness >= 255) {
    fadeStep = -fadeStep;
  }
  delay(30);
}