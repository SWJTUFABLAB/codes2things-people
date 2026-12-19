/*
 * 幽灵夜灯 · 主控固件
 * 板子：ESP32-S2（LOLIN S2 Mini）
 * 功能：手指触碰外壳内壁的铝箔，在「全亮 → 呼吸 → 熄灭」三态间循环
 * 环境：Arduino IDE 2.x + esp32 core 3.x
 *
 * 接线见 docs/wiring.md，调试过程见 docs/debug-log.md
 */

#define PIN_LEFT    4     // 左窗 红灯
#define PIN_MIDDLE  6     // 中间主灯 绿灯，呼吸由它承担
#define PIN_RIGHT   10    // 右窗 蓝灯
#define PIN_TOUCH   13    // 铝箔感应面（引线焊在 GPIO13）

const uint32_t PWM_FREQ = 5000;      // 5 kHz，肉眼不闪
const uint8_t  PWM_BITS = 8;         // 0~255
const int      TOUCH_THRESHOLD = 55; // 本机实测：静置 88 左右，触碰降到 20 上下
const uint32_t DEBOUNCE_MS = 400;    // 两次判定之间的最小间隔
const uint32_t BREATH_MS   = 4000;   // 一次完整呼吸的时长
const uint32_t PRINT_MS    = 500;    // 串口打印节流，太密会刷屏看不清

enum Mode { MODE_ON, MODE_BREATH, MODE_OFF };
Mode mode = MODE_ON;

bool touching = false;
uint32_t lastTouchMs = 0;
uint32_t breathMs = 0;
uint32_t lastPrintMs = 0;

// core 3.x 里 ledcWrite 的第一个参数是引脚号，不是通道号
void applyStatic(uint8_t left, uint8_t middle, uint8_t right) {
  ledcWrite(PIN_LEFT, left);
  ledcWrite(PIN_MIDDLE, middle);
  ledcWrite(PIN_RIGHT, right);
}

void setup() {
  Serial.begin(115200);
  ledcAttach(PIN_LEFT, PWM_FREQ, PWM_BITS);
  ledcAttach(PIN_MIDDLE, PWM_FREQ, PWM_BITS);
  ledcAttach(PIN_RIGHT, PWM_FREQ, PWM_BITS);
  applyStatic(0, 0, 0);
  Serial.println("ghost lamp ready");
}

void nextMode() {
  mode = (Mode)((mode + 1) % 3);
  breathMs = millis();
}

void loop() {
  uint32_t now = millis();
  int tv = touchRead(PIN_TOUCH);

  // 读数低于阈值视为触碰；松开后要超过消抖时间才接受下一次
  if (tv < TOUCH_THRESHOLD) {
    if (!touching && now - lastTouchMs > DEBOUNCE_MS) {
      touching = true;
      lastTouchMs = now;
      nextMode();
    }
  } else {
    touching = false;
  }

  if (mode == MODE_ON) {
    applyStatic(255, 255, 255);
  } else if (mode == MODE_OFF) {
    applyStatic(0, 0, 0);
  } else {
    // 余弦曲线比线性更像呼吸：两端慢、中间快
    float phase = (float)((now - breathMs) % BREATH_MS) / BREATH_MS;
    float k = 0.5f - 0.5f * cos(phase * 2.0f * PI);
    uint8_t middle = 8 + (uint8_t)(k * 247.0f);
    uint8_t side = middle / 4;          // 两侧只做陪衬，避免糊成一片
    applyStatic(side, middle, side);
  }

  if (now - lastPrintMs > PRINT_MS) {
    lastPrintMs = now;
    Serial.printf("touch=%d mode=%d\n", tv, (int)mode);
  }
  delay(10);  // 触摸采样不必跑满，10 ms 足够
}
