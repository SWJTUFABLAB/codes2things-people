constexpr int stepPin=3, dirPin=2, stopPin=0;
constexpr unsigned targetHz=4000;
void setup(){
  pinMode(stepPin,OUTPUT); digitalWrite(stepPin,LOW);
  pinMode(dirPin,OUTPUT); digitalWrite(dirPin,HIGH);
  pinMode(stopPin,INPUT_PULLUP);
  Serial.begin(115200);
}
void runRamp(){
  unsigned long start=micros(),next=start,count=0,held=0;
  bool stopped=false;
  for(;;){
    if(!digitalRead(stopPin) || !Serial || Serial.available()){stopped=true;break;}
    unsigned long now=micros();
    unsigned long elapsed=now-start;
    if(elapsed>=19000000UL) break;
    if((long)(now-next)<0) continue;
    unsigned long ramp=min(elapsed,19000000UL-elapsed);
    unsigned hz=40+(targetHz-40.0)*min(ramp,8000000UL)/8000000.0;
    digitalWrite(stepPin,HIGH);
    delayMicroseconds(20);
    digitalWrite(stepPin,LOW);
    ++count;
    if(ramp>=8000000UL) ++held;
    next+=1000000UL/hz;
    if((long)(micros()-next)>=0) next=micros()+1000000UL/hz;
  }
  Serial.printf("END stop=%d pulses=%lu plateau=%lu\n",stopped,count,held);
}
void loop(){
  int c=Serial.read();
  if(c=='?') Serial.printf("HOLD600 key=%d usb=%d\n",digitalRead(stopPin),int(bool(Serial)));
  if(c=='H' && digitalRead(stopPin) && Serial) runRamp();
  delay(1);
}




