/*esp32 led blink 
*/
#define APIN 40
void setup() {
  // put your setup code here, to run once:
  analogWriteResolution(APIN,10);
  analogWrite(APIN,64);
}

void loop() {
  analogWrite(APIN,768);
  delay(100);
  analogWrite(APIN,512);
  delay(100);
  analogWrite(APIN,256);
  delay(100);
  analogWrite(APIN,128);
  delay(100);
  analogWrite(APIN,64);
  delay(100);

}
