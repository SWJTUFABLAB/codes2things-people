const int lightPin = 4;
int val;
void setup() {
  Serial.begin(115200);
}
void loop() {
  val = analogRead(lightPin);
  Serial.print("光敏值：");
  Serial.println(val);
  delay(300);
}