void setup() {
  // put your setup code here, to run once:
  //打开串口，波特率115200
  Serial.begin(115200); 
}

void loop() {
  // put your main code here, to run repeatedly:
  Serial.println("Hello world");
  delay(500);
  Serial.println("Hello world again");
  delay(500);
}
   