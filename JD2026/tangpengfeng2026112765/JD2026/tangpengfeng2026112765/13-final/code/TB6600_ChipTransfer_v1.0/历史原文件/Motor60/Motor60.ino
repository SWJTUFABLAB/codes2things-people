constexpr int PUL=3, DIR=2;
constexpr unsigned halfPeriodUs=1250; // 60 rpm at 400 pulses/rev
void setup(){
  pinMode(PUL,OUTPUT);
  pinMode(DIR,OUTPUT);
  digitalWrite(DIR,HIGH); // LOW reverses direction
  digitalWrite(PUL,LOW);
  delay(1000);
}
void loop(){
  digitalWrite(PUL,HIGH);
  delayMicroseconds(halfPeriodUs);
  digitalWrite(PUL,LOW);
  delayMicroseconds(halfPeriodUs);
}
