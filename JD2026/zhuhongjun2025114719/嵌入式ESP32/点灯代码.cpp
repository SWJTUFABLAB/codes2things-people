#define LED 40
void setup() {
  Serial.begin(115200);
  pinMode(LED, OUTPUT);
  Serial.println("Hello, Wild IDE!");
}

void loop() {
  digitalWrite(LED, HIGH);
  delay(500);
  digitalWrite(LED, LOW);
  delay(500);
}
