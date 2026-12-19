/*
 * 实验 E5：模拟输入 —— 光敏电阻感受光线 (Analog Read / LDR Sensor)
 * 课程：《从代码到实物》—— Arduino 嵌入式开发
 * 适配开发板：Wemos Lolin S2 Mini (ESP32-S2)
 *
 * 【硬件接线（分压采样电路）】
 * - 3.3V ---> 5516 光敏电阻 (LDR) ---> 采样节点 (接 GPIO 4) ---> 10kΩ 定值电阻 ---> GND
 * - 原理：光照越强，5516 光敏电阻阻值越小（可低至几 kΩ），采样节点电压越高；
 *         用手遮挡或变暗时，光敏电阻阻值增大（可达数百 kΩ），采样节点电压越低。
 * - 注：GPIO 4 属于 ESP32-S2 的 ADC1 通道 (ADC1_CH3)，后续开启 WiFi 时也不冲突。
 *
 * 【扩展联动】
 * - 同时联动板载 LED (GPIO 15)：环境越暗，LED 越亮（简易自动小夜灯）。
 */

constexpr int LDR_PIN = 4;        // 模拟输入引脚：GPIO 4 (ADC1_CH3)
constexpr int LED_PIN = 15;       // 板载 LED：GPIO 15 (用于光控联动演示)
constexpr int SAMPLE_COUNT = 8;   // 均值滤波采样次数，降低跳动

void setup() {
  Serial.begin(115200);
  delay(1000);

  // ESP32-S2 默认 12 位 ADC（量程 0 ~ 4095，对应约 0 ~ 3300 mV）
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db); // 扩展测量量程至满偏 3.3V

  pinMode(LDR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);

  Serial.println("[E5] 光敏电阻模拟输入实验启动 (ADC: GPIO 4)");
}

void loop() {
  // 连续采样取平均，平滑环境光抖动
  long adcSum = 0;
  long mvSum = 0;
  for (int i = 0; i < SAMPLE_COUNT; i++) {
    adcSum += analogRead(LDR_PIN);
    mvSum += analogReadMilliVolts(LDR_PIN);
    delay(5);
  }

  int adcValue = adcSum / SAMPLE_COUNT;      // 0 ~ 4095
  int voltageMv = mvSum / SAMPLE_COUNT;      // 校准后的毫伏值 (mV)
  int lightPercent = map(adcValue, 0, 4095, 0, 100);

  // 自动夜灯效果：光线越暗 (adcValue 越小)，LED 亮度越高
  int ledPwm = map(constrain(adcValue, 200, 3800), 200, 3800, 255, 0);
  analogWrite(LED_PIN, ledPwm);

  // 输出详细读数（同时兼容串口绘图仪）
  Serial.print("ADC:");
  Serial.print(adcValue);
  Serial.print(",Voltage_mV:");
  Serial.print(voltageMv);
  Serial.print(",LightPct:");
  Serial.print(lightPercent);
  Serial.print(",NightLED_PWM:");
  Serial.println(ledPwm);

  delay(200);
}
