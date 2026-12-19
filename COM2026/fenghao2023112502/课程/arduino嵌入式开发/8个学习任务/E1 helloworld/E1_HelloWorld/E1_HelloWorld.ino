/*
 * 实验 E1：Hello World（串口通信入门）
 * 课程：《从代码到实物》—— Arduino 嵌入式开发
 * 适配开发板：Wemos Lolin S2 Mini (ESP32-S2)
 *
 * 【Arduino IDE 配置要点】
 * 1. 开发板选择：LOLIN S2 Mini
 * 2. 串口输出必开：Tools -> USB CDC On Boot -> Enabled
 * 3. 下载模式（首次或无法识别端口时）：按住板载 0 键 -> 短按 RST 键 -> 听到提示音后松开 0 键
 * 4. 串口监视器波特率设为 115200
 *
 * 【其他板子适配说明】
 * - 合宙 ESP32-C3 (AirM2M_CORE_ESP32C3)：开启 USB CDC On Boot 或通过 CH343 串口直接查看
 * - 合宙 ESP32-S3 (ESP32S3 Dev Module)：板载 CH343P 串口芯片，USB CDC On Boot 选 Disabled
 */

unsigned long messageCount = 0;

void setup() {
  // 初始化串口通信，波特率 115200 bps
  Serial.begin(115200);

  // 等待 USB CDC 虚拟串口就绪（避免刚上电时前几条输出被错过）
  delay(1500);

  Serial.println("==========================================");
  Serial.println("  Hello World! 欢迎来到《从代码到实物》");
  Serial.println("  Board : Wemos Lolin S2 Mini (ESP32-S2)");
  Serial.print("  Chip  : ");
  Serial.println(ESP.getChipModel());
  Serial.print("  CPU   : ");
  Serial.print(ESP.getCpuFreqMHz());
  Serial.println(" MHz");
  Serial.println("  提示：在串口输入框发送任意文字可测试回显");
  Serial.println("==========================================");
}

void loop() {
  // 1. 接收电脑串口发来的指令并回显（双向通信验证）
  if (Serial.available() > 0) {
    String incoming = Serial.readStringUntil('\n');
    incoming.trim();
    if (incoming.length() > 0) {
      Serial.print("[Echo 收到指令] -> ");
      Serial.println(incoming);
    }
  }

  // 2. 每隔 1 秒向串口发送一次心跳问候
  static unsigned long lastPrintMs = 0;
  unsigned long now = millis();
  if (now - lastPrintMs >= 1000) {
    lastPrintMs = now;
    messageCount++;
    Serial.print("Hello World from ESP32-S2! #");
    Serial.print(messageCount);
    Serial.print("  (运行时间: ");
    Serial.print(now / 1000.0, 1);
    Serial.println(" s)");
  }
}
