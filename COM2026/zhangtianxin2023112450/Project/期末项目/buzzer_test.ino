/*
 * 蜂鸣器自检：判断“不响”是接线问题还是有源/无源问题
 * 接线不动：蜂鸣器仍接在 S8050 上，GPIO16 经 10kΩ 到 B 极
 *
 * 用法：Arduino IDE 打开这个文件，板子选 LOLIN S2 Mini，直接“上传”，
 *       然后点右上角“串口监视器”（115200），听声音。
 *
 *   A 阶段：GPIO16 输出直流高电平 ×5（有源蜂鸣器应该“嘀——”响）
 *   B 阶段：GPIO16 输出 2.7 kHz 方波 ×5（无源蜂鸣器才会响）
 *
 * 结论：
 *   A 响                -> 有源蜂鸣器，接线没问题
 *   A 不响、B 响        -> 无源蜂鸣器：主程序把 BUZZER_PASSIVE 改成 1 再上传
 *   A、B 都不响         -> 接线 / 三极管 / 蜂鸣器本体的问题（看老师回复里的检查项）
 *
 * 想再测一遍：按一下板子上的 RST 键，或拔插一次 USB。
 */

#include <Arduino.h>

#define BUZZER_PIN 16

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("=== 蜂鸣器自检 ==="));

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  delay(500);

  Serial.println(F("A 阶段：直流高电平 x5（有源蜂鸣器该响）"));
  for (int i = 0; i < 5; i++) {
    digitalWrite(BUZZER_PIN, HIGH); delay(300);
    digitalWrite(BUZZER_PIN, LOW);  delay(300);
  }

  Serial.println(F("B 阶段：2.7 kHz 方波 x5（无源蜂鸣器该响）"));
  for (int i = 0; i < 5; i++) {
    tone(BUZZER_PIN, 2700); delay(300);
    noTone(BUZZER_PIN);     delay(300);
  }

  Serial.println(F("自检结束："));
  Serial.println(F("  A 响            -> 有源蜂鸣器，接线没问题"));
  Serial.println(F("  A 不响、B 响    -> 无源蜂鸣器，把主程序的 BUZZER_PASSIVE 改成 1"));
  Serial.println(F("  A、B 都不响     -> 接线/三极管/蜂鸣器本体问题"));
  Serial.println(F("按 RST 键可再测一遍"));
}

void loop() {
}