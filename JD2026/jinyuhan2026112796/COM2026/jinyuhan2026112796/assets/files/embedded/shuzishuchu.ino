#define APIN 40

void setup() {
  // put your setup code here, to run once:
  analogWriteResolution(APIN,10);
}

void loop() {
  // put your main code here, to run repeatedly:
  analogWrite(APIN,1023);
  delay(100);
  analogWrite(APIN,512);
  delay(100);
  analogWrite(APIN,256);
  delay(100);
  analogWrite(APIN,128);
  delay(100);
  analogWrite(APIN,32);
  delay(100);
}
