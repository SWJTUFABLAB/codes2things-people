/*
 * 实验 E4：模拟输出 —— PWM 呼吸灯 (Analog Write / Fading LED)
 * 课程：《从代码到实物》—— Arduino 嵌入式开发
 * 适配开发板：Wemos Lolin S2 Mini (ESP32-S2)
 *
 * 【原理解析】
 * - 单片机数字引脚只能输出 0V 或 3.3V，通过 PWM（脉冲宽度调制）高速开关
 *   改变占空比（Duty Cycle, 0~255），利用人眼视觉暂留实现平滑亮度渐变。
 * - Arduino-ESP32 2.x 与 3.x 均原生支持 analogWrite(pin, value)。
 * - 打开 Arduino IDE「工具 -> 串口绘图仪 (Serial Plotter)」可实时观察呼吸波形。
 */

constexpr int LED_PIN = 15;      // Lolin S2 Mini 内置 LED 引脚（亦可在 GPIO 12 外接 LED）
constexpr int FADE_STEP = 5;     // 每次变化的占空比步长
constexpr int FRAME_DELAY = 20;  // 每步延时 20ms，单次完整呼吸约 2 秒

int brightness = 0;              // 当前亮度值：0 (熄灭) ~ 255 (最亮)
int fadeDirection = FADE_STEP;   // 递增 (+5) 或递减 (-5)

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LED_PIN, OUTPUT);
  Serial.println("[E4] PWM 呼吸灯实验启动 (GPIO 15)");
}

void loop() {
  // 写入 PWM 占空比（8 位分辨率：0 ~ 255）
  analogWrite(LED_PIN, brightness);

  // 串口绘图仪友好格式：可直接绘制三角呼吸曲线
  Serial.print("Brightness:");
  Serial.println(brightness);

  // 更新下一帧亮度并在边界处反转方向
  brightness += fadeDirection;
  if (brightness <= 0) {
    brightness = 0;
    fadeDirection = FADE_STEP;
    delay(120); // 在最暗处短暂停顿，呼吸节奏更自然
  } else if (brightness >= 255) {
    brightness = 255;
    fadeDirection = -FADE_STEP;
    delay(80);  // 在最亮处短暂停顿
  }

  delay(FRAME_DELAY);
}
