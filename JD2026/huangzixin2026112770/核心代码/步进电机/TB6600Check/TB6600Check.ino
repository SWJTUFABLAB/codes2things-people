constexpr int pulse=3, dir=2, key=0;
int n=0;
void setup(){
  pinMode(pulse,OUTPUT); digitalWrite(pulse,LOW);
  pinMode(dir,OUTPUT); digitalWrite(dir,HIGH);
  pinMode(key,INPUT_PULLUP); Serial.begin(115200);
}
void loop(){
  int c=Serial.read();
  if(c=='?') Serial.printf("CHECK key=%d usb=%d last=%d\n",digitalRead(key),int(bool(Serial)),n);
  if(c=='T'){
    Serial.printf("TEST key=%d usb=%d\n",digitalRead(key),int(bool(Serial)));
    if(!digitalRead(key) || !Serial) return;
    n=0;
    while(n<80 && digitalRead(key) && Serial){
      digitalWrite(pulse,HIGH); delayMicroseconds(50);
      digitalWrite(pulse,LOW); ++n; delay(25);
    }
    Serial.printf("END pulses=%d\n",n);
  }
  delay(1);
}
