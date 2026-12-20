// 01_blink_s2mini.ino
// 用途：确认 S2 Mini 能烧录、能运行、串口能出字。
// 板载 LED：LOLIN S2 Mini 的 LED_BUILTIN = GPIO15。
// 串口 115200。

void setup() {
  Serial.begin(115200);
  delay(800);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.println();
  Serial.println("SpinCoat Mini · S2 Mini blink");
  Serial.println("LED_BUILTIN blink every 500 ms");
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("LED ON");
  delay(500);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println("LED OFF");
  delay(500);
}
