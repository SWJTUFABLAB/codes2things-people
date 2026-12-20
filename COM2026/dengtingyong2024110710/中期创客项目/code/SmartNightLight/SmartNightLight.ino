const int LED_PIN = 16;
const int LIGHT_PIN = 5;
const int LIGHT_ON = 1500;
const int LIGHT_OFF = 1800;
bool ledOn = false;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(LIGHT_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(LIGHT_PIN, ADC_11db);
  digitalWrite(LED_PIN, LOW);
}

// 连续采样20次并取平均值
int readLight() {
  long sum = 0;
  for (int i = 0; i < 20; i++) {
    sum += analogRead(LIGHT_PIN);
    delay(5);
  }
  return sum / 20;
}

void loop() {
  int lightValue = readLight();
  if (lightValue <= LIGHT_ON) {
    ledOn = true;
  } else if (lightValue >= LIGHT_OFF) {
    ledOn = false;
  }
  digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
  Serial.print("Light: ");
  Serial.print(lightValue);
  Serial.print(" | LED: ");
  Serial.println(ledOn ? "ON" : "OFF");
  delay(50);
}
