#define APIN 4
int in;
void setup(){
  Serial.begin(115200);
  analogReadResolution(12);
}
void loop(){
  in = analogRead(APIN);
  Serial.println(in);
  delay(100);
}