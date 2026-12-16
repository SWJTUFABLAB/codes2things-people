/* ESP32 LED blink - digitalWrite experiment
 * Based on bloomlj's example, adapted to ESP32-S2 Mini GPIO40.
 */
#define LEDPIN 40

void setup() {
  pinMode(LEDPIN, OUTPUT);
}

void loop() {
  digitalWrite(LEDPIN, HIGH);
  delay(100);
  digitalWrite(LEDPIN, LOW);
  delay(100);
}
