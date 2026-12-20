/*
 * 无源蜂鸣器扫频：找出你这只蜂鸣器真正最响的频率
 * 接线不用动（GPIO16 -> 4×10k -> S8050 的 B；蜂鸣器 + -> 5V，− -> C）
 *
 * 用法：上传后开串口监视器 115200，听每一段，记下最响的那个频率，
 *       填回主程序的 TONE_DING / TONE_DONG / TONE_KNOCK 再上传。
 */

#include <Arduino.h>

#define BUZZER_PIN 16

const uint16_t FREQS[] = {3600, 3800, 3900, 4000, 4100, 4200, 4400};
const uint8_t  N = sizeof(FREQS) / sizeof(FREQS[0]);

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("=== 蜂鸣器扫频（每段 0.6 秒，听哪段最响）==="));
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  delay(300);
}

void loop() {
  for (uint8_t i = 0; i < N; i++) {
    Serial.print(F("频率 "));
    Serial.print(FREQS[i]);
    Serial.println(F(" Hz"));
    tone(BUZZER_PIN, FREQS[i]);
    delay(600);
    noTone(BUZZER_PIN);
    delay(250);
  }
  Serial.println(F("--- 一轮结束，3 秒后下一轮 ---"));
  delay(3000);
}