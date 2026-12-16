#define BUTTONPIN 40

int in;


void setup() {
  // put your setup code here, to run once:
  pinMode(BUTTONPIN,INPUT);
  Serial.begin(9600);
}

void loop() {
  // put your main code here, to run repeatedly:
  in = digitalRead(BUTTONPIN);
  Serial.println(in);
  delay(100);
}
