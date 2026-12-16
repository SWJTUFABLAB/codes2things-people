/* E1: HelloWorld
 * 串口打印Hello World
 * 波特率：115200
 */
void setup() {
  Serial.begin(115200);
  while (!Serial);
}

void loop() {
  Serial.println("Hello World!");
  delay(1000);
}