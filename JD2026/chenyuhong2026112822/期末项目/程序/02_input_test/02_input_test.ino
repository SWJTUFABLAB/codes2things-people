// 02_input_test.ino
// SpinCoat Mini · 5 个轻触键 + 电位器测试（S2 Mini）
//
// 接线：
//   上  键 -> GPIO 1   （另一脚 GND）
//   下  键 -> GPIO 2
//   左  键 -> GPIO 3
//   右  键 -> GPIO 17
//   OK 键 -> GPIO 18
//   电位器 滑臂 -> GPIO 4；两端 3V3 / GND
// 串口 115200。

const int KEY_PINS[5] = {1, 2, 3, 17, 18};
const char* KEY_NAMES[5] = {"上 (1)", "下 (2)", "左 (3)", "右 (17)", "OK (18)"};
const int POT_PIN = 4;

bool lastKey[5] = {false, false, false, false, false};
int lastPot = -1;

void setup() {
  Serial.begin(115200);
  delay(800);

  for (int i = 0; i < 5; i++) {
    pinMode(KEY_PINS[i], INPUT_PULLUP);
  }

  // ESP32-S2 ADC 默认 13 位（0~8191）；这里固定 12 位（0~4095）。
  analogReadResolution(12);
  analogSetPinAttenuation(POT_PIN, ADC_11db);

  Serial.println();
  Serial.println("================================");
  Serial.println(" SpinCoat Mini 输入测试");
  Serial.println(" 按 5 个键，转动电位器");
  Serial.println("================================");
}

void loop() {
  for (int i = 0; i < 5; i++) {
    bool pressed = (digitalRead(KEY_PINS[i]) == LOW);
    if (pressed != lastKey[i]) {
      lastKey[i] = pressed;
      delay(20);
      if (pressed) {
        Serial.print("按下  ");
      } else {
        Serial.print("松开  ");
      }
      Serial.println(KEY_NAMES[i]);
    }
  }

  int pot = analogRead(POT_PIN);
  if (abs(pot - lastPot) > 20) {
    lastPot = pot;
    Serial.print("电位器 = ");
    Serial.print(pot);
    Serial.print("   (");
    Serial.print((int)((long)pot * 100 / 4095));
    Serial.println("%)");
  }

  delay(10);
}
