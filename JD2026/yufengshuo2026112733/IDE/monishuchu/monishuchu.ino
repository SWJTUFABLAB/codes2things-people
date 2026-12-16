#define BUTTONPIN 40

int in;

void setup(){
  pinMode(BUTTONPIN,INPUT);
  Serial.begin(9600);
}

void loop(){
  in = digitalRead(BUTTONPIN);
  Serial.println(in);
  delay(100);
}