/* =============================================================================
 * EC11 旋转编码器 + 低电平触发有源蜂鸣器 联合诊断（不读 MPU6050，不驱动 OLED）
 * 开发板：Arduino IDE 选 LOLIN S2 Mini；串口监视器 115200。
 *
 * 用途：主程序里编码器转不动阈值、蜂鸣器又不响时，单独验证两个外设的接线与模块。
 *
 * 接线（与主程序一致）：
 *   蜂鸣器：GND→GND，I/O→GPIO10，VCC→3V3（低电平触发；空闲 HIGH，LOW 响）
 *   编码器：GND→GND，VCC→3V3，A→GPIO16，B→GPIO17
 *   编码器的 S（按压开关）可选接 GPIO21；不接不影响本诊断。
 *
 * 上电后行为：
 *   1) 蜂鸣器短响 300ms：应该听到“滴”一声，串口打印 [BUZZ] ON / OFF。
 *      ——这是不依赖传感器、阈值和倾角的纯硬件自检。
 *   2) 慢慢旋转编码器，每识别到一次有效计数，蜂鸣器短叫约 25ms，
 *      串口打印 [TURN] clicks=... delta=... edgesA=... edgesB=... invalid=...
 *   3) 不旋转时每秒打印 [IDLE] A=.. B=.. SW=.. clicks=.. edgesA=.. edgesB=.. invalid=..
 *      正常静止时 A=1、B=1（模块和芯片内部上拉为高）。
 *
 * 怎么判断：
 *   - 上电没有“滴”：蜂鸣器接线/供电/模块问题，或引脚不是 GPIO10（先查这个，不涉及代码算法）。
 *   - 有“滴”，但旋转时 edgesA/edgesB 不增加、clicks 不变：编码器供电/接线/引脚或模块问题。
 *   - edges 增加但 clicks 最终不累计、invalid 增加：A/B 接错（只接了一相或接成开关脚）、共地不良。
 *   - clicks 有 ± 变化、蜂鸣器随旋转“嘀嘀”响：两个模块都正常，问题在程序版本或主程序参数。
 *   - 若只能单向计数：A/B 之一接触不良，或 A/B 对调测方向。
 *
 * 说明：诊断期间屏幕保持上一幅画面不动是正常的，因为本程序故意不刷新 OLED。
 *       若不想听连续按键声，可以拔掉蜂鸣器 I/O，只看串口计数。
 * ========================================================================== */

#include <Wire.h>

#define PIN_ENC_A             16
#define PIN_ENC_B             17
#define PIN_ENC_SW            21
#define BUZZER_PIN            10
#define BUZZER_ON_LEVEL       LOW    // 实物：低电平触发有源蜂鸣器
#define BUZZER_IDLE_LEVEL     HIGH

#define HEARTBEAT_MS          1000UL
#define CLICK_BEEP_MS         25

volatile int32_t  encoderClicks = 0;
volatile uint8_t  encLastState  = 0;
volatile uint32_t isrCalls      = 0;
volatile uint32_t edgeA         = 0;
volatile uint32_t edgeB         = 0;
volatile uint32_t invalidJumps  = 0;

// 四状态查表，与主程序、EC11_Test 相同
DRAM_ATTR static const int8_t ENC_TABLE[16] = {
  //                 本次: 00  01  10  11
  /* 上次 00 */           0, -1,  1,  0,
  /* 上次 01 */           1,  0,  0, -1,
  /* 上次 10 */          -1,  0,  0,  1,
  /* 上次 11 */           0,  1, -1,  0
};

static inline uint8_t encReadState(void) {
  return (uint8_t)((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B));
}

// 中断里只读引脚、统计边沿、查表，不打印
static void IRAM_ATTR encoderISR(void) {
  uint8_t prev = encLastState;
  uint8_t curr = encReadState();
  uint8_t changed = prev ^ curr;

  isrCalls = isrCalls + 1;
  if (changed & 0x02) edgeA = edgeA + 1;
  if (changed & 0x01) edgeB = edgeB + 1;

  int8_t delta = ENC_TABLE[(uint8_t)((prev << 2) | curr)];
  encoderClicks += delta;
  if ((curr != prev) && (delta == 0)) invalidJumps = invalidJumps + 1;

  encLastState = curr;
}

static void buzzerOn(bool on) {
  digitalWrite(BUZZER_PIN, on ? BUZZER_ON_LEVEL : BUZZER_IDLE_LEVEL);
}

static void printSnapshot(const char *tag, int32_t prevClicks, uint32_t prevA, uint32_t prevB) {
  noInterrupts();
  int32_t  clicks = encoderClicks;
  uint32_t calls  = isrCalls;
  uint32_t aEdges = edgeA;
  uint32_t bEdges = edgeB;
  uint32_t bad    = invalidJumps;
  interrupts();

  Serial.printf("[%s] clicks=%ld (delta=%+ld) edgesA=%lu (+%lu) edgesB=%lu (+%lu) "
                "invalid=%lu isr=%lu A=%d B=%d SW=%d\n",
                tag,
                (long)clicks, (long)(clicks - prevClicks),
                (unsigned long)aEdges, (unsigned long)(aEdges - prevA),
                (unsigned long)bEdges, (unsigned long)(bEdges - prevB),
                (unsigned long)bad, (unsigned long)calls,
                (encReadState() >> 1) & 1,
                encReadState() & 1,
                digitalRead(PIN_ENC_SW));
}

void setup() {
  // 先把蜂鸣器锁存为静音再设为输出，避免上电误响
  digitalWrite(BUZZER_PIN, BUZZER_IDLE_LEVEL);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, BUZZER_IDLE_LEVEL);

  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);

  Serial.begin(115200);
  delay(800);   // 给 USB CDC 串口枚举/打开时间

  encLastState = encReadState();
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), encoderISR, CHANGE);

  Serial.println();
  Serial.println("=== EC11 + Buzzer diagnostic (no MPU6050 / no OLED update) ===");
  Serial.println("Encoder: A=GPIO16 B=GPIO17 SW=GPIO21(optional); Buzzer: GPIO10 active LOW");
  Serial.println("[BOOT] 正常静止时应看到 A=1 B=1；若 A/B 一直为 0，检查 VCC/GND/接线。");
  printSnapshot("BOOT", 0, 0, 0);

  // 纯硬件蜂鸣器自检：不依赖传感器、阈值或主程序状态机
  Serial.print("[BUZZ] self-test ON 300 ms... ");
  buzzerOn(true);
  delay(300);
  buzzerOn(false);
  Serial.println("OFF. 听到一声短鸣=蜂鸣器及GPIO10工作正常；没听到请检查模块接线/供电/极性。");

  Serial.println("现在请慢慢旋转编码器：每识别到一次有效计数会短鸣并打印 [TURN]。");
}

void loop() {
  static int32_t  lastClicks  = 0;
  static uint32_t lastEdgeA   = 0;
  static uint32_t lastEdgeB   = 0;
  static uint8_t  lastSw      = HIGH;
  static uint32_t lastHeartbeat = 0;

  uint32_t nowMs = millis();

  noInterrupts();
  int32_t  clicks = encoderClicks;
  uint32_t aEdges = edgeA;
  uint32_t bEdges = edgeB;
  interrupts();

  // 只要原始边沿或解码计数变了就报告，能看到“有边沿但不累计”的故障
  if ((clicks != lastClicks) || (aEdges != lastEdgeA) || (bEdges != lastEdgeB)) {
    printSnapshot("TURN", lastClicks, lastEdgeA, lastEdgeB);

    if (clicks != lastClicks) {
      // 每识别到一个有效计数短鸣一下，用耳朵确认编码器->蜂鸣器联动
      buzzerOn(true);
      delay(CLICK_BEEP_MS);
      buzzerOn(false);
    }

    lastClicks = clicks;
    lastEdgeA = aEdges;
    lastEdgeB = bEdges;
  }

  uint8_t sw = digitalRead(PIN_ENC_SW);
  if (sw != lastSw) {
    Serial.printf("[SW] %s (SW=%d)%s\n", (sw == LOW) ? "pressed" : "released", sw,
                  (PIN_ENC_SW == 21) ? "  (只接四线时 SW 应保持 1)" : "");
    lastSw = sw;
  }

  if ((uint32_t)(nowMs - lastHeartbeat) >= HEARTBEAT_MS) {
    lastHeartbeat = nowMs;
    printSnapshot("IDLE", lastClicks, lastEdgeA, lastEdgeB);
  }

  delay(1);
}
