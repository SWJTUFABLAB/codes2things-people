/*
 * B 端最终版：OLED 线框立方体，跟着 A 的实际 CSV 数据转动
 * ------------------------------------------------------------------
 * 开发板：LOLIN / WEMOS S2 Mini（ESP32-S2）+ SSD1306 128x64 I2C OLED
 * 库：Adafruit SSD1306 + Adafruit GFX（已安装，无需另装）
 *
 * B 端接线（5 根线）：
 *   OLED VCC -> 3V3         OLED GND -> GND
 *   OLED SDA -> GPIO33      OLED SCL -> GPIO35
 *   A 的 CSV 输出 TX -> B 的 GPIO18 (UART1 RX)     两块板还要共地 GND-GND
 *
 * A 的数据格式（来自 C:\Users\zheng\Downloads\MPU6050_Attitude.ino）：
 *   Serial, 115200 baud, 8N1, 约 50 Hz，每行一条 5 列 CSV：
 *       t_ms,roll,pitch,yaw,zoom
 *       123456,12.34,-5.67,0.12,1.00
 *   - roll ：绕 X 轴横滚角（度）
 *   - pitch：绕 Y 轴俯仰角（度）
 *   - yaw  ：绕 Z 轴相对偏航角（度）
 *   - zoom ：EC11 编码器控制的缩放倍数（0.2..5.0）
 *   A 的启动日志、中文提示、CSV 表头、可能出现的 #ENC 诊断行全部忽略；
 *   B 只接受以数字开头的 "t_ms,roll,pitch,yaw,zoom" 数据行。
 *
 * A 的数据怎么到 B（两种接法，B 自动接收，无需改代码）：
 *   接法 1（硬件 UART）：A 的 MPU6050_Attitude.ino 只往 Serial 输出。
 *     ESP32S2 Dev Module 在 USB CDC On Boot = Disabled（默认）时，Serial 就是
 *     UART0：TX=GPIO43。把 A 的 TX(43) 接到 B 的 GPIO18，再接好 GND 共地即可。
 *   接法 2（电脑转发）：两块板都只插 USB 时，用 tools/bridge_serial.ps1 把
 *     A 的 USB 串口里数字开头的 CSV 行原样转发到 B 的 USB 串口；B 也会解析
 *     从 USB CDC (Serial) 收到的 CSV。详见 B_README.md。
 *   如果 A 的板型没有引出 UART0 TX，也可以让 A 把同一行 CSV 从某个空闲 GPIO
 *   的硬件 UART TX 输出（3.3V），接到 B 的 GPIO18。
 *
 * 立方体怎么动（A 的 4 个姿态/缩放量都用上）：
 *   8 个顶点 (±1, ±1, ±1) -> 12 条边。
 *   1) 先绕 Z 轴转 yaw（A 的陀螺 Z 积分，对应手里把板子绕自身法线转）；
 *   2) 再绕 X 轴转 roll；
 *   3) 再绕 Y 轴转 pitch；
 *   4) 透视投影到 128x64：左边 82 像素是 3D 视窗，右边 46 像素是数值栏。
 *   四步都按右手定则取正，和 A 的公式一致。变换顺序写成矩阵是：
 *       Ry(pitch) * Rx(roll) * Rz(yaw) * v
 *
 *   zoom：通过有效焦距缩放盒子。为避免 A 的 zoom=5 时盒子完全撑出 82x64 视窗，
 *   焦距 = min(58 * zoom^0.42, 80)。zoom=1 时焦距 58；zoom≈2.15 以后到达上限
 *   80（此时任意姿态仍完整留在 3D 视窗内），HUD 仍显示 A 发来的真实 zoom 数值。
 *
 * 平滑与刷新：
 *   A 约 50 Hz 给目标值；B 目标约 40 FPS 刷新，并对 roll/pitch/yaw/zoom 做
 *   短时间平滑跟随，画面连续不跳。实际刷新耗时受 400 kHz I2C 全屏写入限制。
 *
 * 没有 A 信号时：
 *   默认先进入 DEMO（屏幕显示空心点 + "DEMO"），用合成角度和缩放让立方体
 *   缓慢摆动，方便单独测试 B。收到有效 A CSV 的瞬间自动切成实心点 + "A OK"；
 *   超过 1.2 秒没有新 CSV 又回到 DEMO。DEMO 不是 A 的数据。
 *   不想自动演示，把 DEMO_IF_NO_ANGLE 改为 false，屏幕会显示 WAIT / NO A。
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// ======================= 用户可调参数 =======================
// --- OLED：和本机已有 OLED 草图保持一致 ---
static const int PIN_OLED_SDA = 33;
static const int PIN_OLED_SCL = 35;
static const uint32_t OLED_I2C_HZ = 400000;
static const uint8_t OLED_I2C_ADDR = 0x3C;
static const int SCREEN_W = 128;
static const int SCREEN_H = 64;

// --- 接收 A：A 的 UART TX（ESP32S2 Dev Module 默认 UART0 TX=GPIO43）接 B 的 GPIO18 ---
static const int PIN_ANGLE_RX = 18;
static const uint32_t ANGLE_BAUD = 115200;  // 与 A 的 Serial.begin(115200) 一致

// --- 3D 显示参数（初学阶段不建议改） ---
static const float CUBE_CENTER_X = 40.0f;       // 3D 视窗中心（左边 82 像素区域）
static const float CUBE_CENTER_Y = 33.0f;
static const float CAMERA_DIST = 5.0f;          // 相机到立方体中心的距离（半边长=1）
static const float CAMERA_BASE_FOCAL = 58.0f;   // zoom=1.00 时的焦距（像素）
static const float CAMERA_MAX_FOCAL = 80.0f;    // 上限：任意姿态都不会画出 82x64 视窗
static const float ZOOM_FOCAL_EXPONENT = 0.42f; // zoom 对焦距的压缩指数

// --- 方向微调：和 A 的公式一致时保持 +1；若只想反向显示某个轴再改成 -1 ---
static const float PITCH_SIGN = +1.0f;
static const float ROLL_SIGN = +1.0f;
static const float YAW_SIGN = +1.0f;

// --- 跟随与超时 ---
static const float FOLLOW_TAU_S = 0.045f;       // 显示值跟随时间常数，让 50 Hz 数据看起来顺滑
static const uint32_t FRAME_INTERVAL_MS = 25;   // 目标约 40 FPS；OLED 实际耗时可能略长
static const uint32_t DATA_TIMEOUT_MS = 1200;   // 超过这么久没有一条有效 CSV => A 断线

// --- 没有 A 时的自检演示（所有目标值都由本地合成，不冒充 A 数据） ---
static const bool DEMO_IF_NO_ANGLE = true;      // false = 只显示 A，不再自动演示
static const uint32_t DEMO_START_DELAY_MS = 600;
static const float DEMO_PITCH_AMP = 26.0f;      // 度
static const float DEMO_ROLL_AMP = 20.0f;
static const float DEMO_YAW_AMP = 42.0f;
// 所有演示频率都是 2*pi/8 的整数倍 -> 每 8 秒无缝循环一次。
static const float DEMO_PITCH_RATE = 1.5708f;   // 弧度/秒，周期 4 s
static const float DEMO_ROLL_RATE = 0.7854f;    // 弧度/秒，周期 8 s
static const float DEMO_YAW_RATE = 0.7854f;     // 弧度/秒，周期 8 s
static const float DEMO_ROLL_PHASE = -0.4f;     // 让三个角度错开，不在同一时刻到最大
static const float DEMO_YAW_PHASE = 1.2f;
static const float DEMO_ZOOM_BASE = 1.0f;
static const float DEMO_ZOOM_AMP = 0.18f;
static const float DEMO_ZOOM_RATE = 1.5708f;    // 周期 4 s，与 pitch 同步缩放

// ======================= OLED =======================
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1, 400000UL, 400000UL);

// ======================= 立方体：8 个顶点、12 条边 =======================
// 中心在原点，边长 2。顶点 0..3 在 z=-1 面，4..7 在 z=+1 面。
static const float CUBE_VERTICES[8][3] = {
  {-1.0f, -1.0f, -1.0f},  // 0
  {+1.0f, -1.0f, -1.0f},  // 1
  {+1.0f, +1.0f, -1.0f},  // 2
  {-1.0f, +1.0f, -1.0f},  // 3
  {-1.0f, -1.0f, +1.0f},  // 4
  {+1.0f, -1.0f, +1.0f},  // 5
  {+1.0f, +1.0f, +1.0f},  // 6
  {-1.0f, +1.0f, +1.0f},  // 7
};

static const uint8_t CUBE_EDGES[12][2] = {
  {0, 1}, {1, 2}, {2, 3}, {3, 0},  // z=-1 面的 4 条边
  {4, 5}, {5, 6}, {6, 7}, {7, 4},  // z=+1 面的 4 条边
  {0, 4}, {1, 5}, {2, 6}, {3, 7},  // 两个面之间的 4 条连接边
};

// ======================= A 数据输入（UART1 或 USB CDC 文本解析） =======================
// 硬件 UART1 (GPIO18) 和 USB CDC (Serial) 各用一套行缓冲，互不串行。
// USB 这条路用于两块板都只插电脑时，由 tools/bridge_serial.ps1 转发 A 的 CSV。
static char uartLine[96];
static uint8_t uartLen = 0;
static bool uartOverflow = false;
static char usbLine[96];
static uint8_t usbLen = 0;
static bool usbOverflow = false;

static float targetPitchDeg = 0.0f;   // A 最新 CSV 给的目标值
static float targetRollDeg = 0.0f;
static float targetYawDeg = 0.0f;
static float targetZoom = 1.0f;
static bool haveData = false;
static uint32_t lastValidDataMs = 0;
static uint32_t badDataLines = 0;

// 解析一行 "t_ms,roll,pitch,yaw,zoom"；不符合格式或超范围就忽略，保留上一个有效值。
static void handleCsvLine(const char *line) {
  // 只接受数字开头的行：自动跳过 A 的中文日志、表头 "t_ms,..."、空行和 "#ENC"。
  if (line[0] < '0' || line[0] > '9') return;

  unsigned long timestamp = 0;
  float r = 0.0f, p = 0.0f, y = 0.0f, z = 1.0f;
  // 注意 A 的列顺序是 roll 在前、pitch 在后，不要按字母顺序读反。
  if (sscanf(line, "%lu,%f,%f,%f,%f", &timestamp, &r, &p, &y, &z) != 5 ||
      !isfinite(r) || !isfinite(p) || !isfinite(y) || !isfinite(z) ||
      fabsf(r) > 360.0f || fabsf(p) > 180.5f || fabsf(y) > 360.5f ||
      z < 0.1f || z > 10.0f) {
    badDataLines++;
    return;
  }
  (void)timestamp;  // 收到时间用 B 自己的 millis() 做超时判断，不依赖 A 的时钟

  targetRollDeg = r;
  targetPitchDeg = p;
  targetYawDeg = y;
  targetZoom = z;
  lastValidDataMs = millis();
  haveData = true;
}

// 收到一个字节就喂给行解析器；按 '\n' 拼成一行。超长行整行丢弃，等下一个换行重新同步。
static void feedCsvByte(char c, char *buf, uint8_t &len, bool &overflow) {
  if (c == '\n') {
    buf[len] = '\0';
    if (!overflow) handleCsvLine(buf);
    len = 0;
    overflow = false;
  } else if (c != '\r') {
    if (len < 95) {
      buf[len++] = c;
    } else {
      overflow = true;
    }
  }
}

// 非阻塞地读取两路输入。即使 A 发来超长日志或电脑串口没人读，也不会卡住显示。
static void pollInputs() {
  while (Serial1.available() > 0) {
    feedCsvByte((char)Serial1.read(), uartLine, uartLen, uartOverflow);
  }
  while (Serial.available() > 0) {
    feedCsvByte((char)Serial.read(), usbLine, usbLen, usbOverflow);
  }
}

// ======================= 数据来源模式 =======================
static const uint8_t MODE_WAIT = 0;  // 还没收到 A 的 CSV
static const uint8_t MODE_LIVE = 1;  // 正在用 A 的实时数据
static const uint8_t MODE_DEMO = 2;  // 没有 A，使用本地合成数据做演示
static const uint8_t MODE_NO_A = 3;  // 不自动演示且 A 断线：保持最后数据

static uint8_t activeMode = MODE_WAIT;
static uint32_t bootMs = 0;
static float demoT = 0.0f;
static float shownPitchDeg = 0.0f;   // 平滑后实际绘制到 OLED 的目标值
static float shownRollDeg = 0.0f;
static float shownYawDeg = 0.0f;
static float shownZoom = 1.0f;

static const char *modeLabel(uint8_t mode) {
  switch (mode) {
    case MODE_LIVE: return "A OK";
    case MODE_DEMO: return "DEMO";
    case MODE_NO_A: return "NO A";
    default:        return "WAIT";
  }
}

static void logMode(uint8_t mode) {
  switch (mode) {
    case MODE_LIVE:
      Serial.printf("MODE: A OK (LIVE) | UART1 GPIO%d | roll=%+.2f pitch=%+.2f yaw=%+.2f zoom=%.2f\n",
                    PIN_ANGLE_RX, targetRollDeg, targetPitchDeg, targetYawDeg, targetZoom);
      break;
    case MODE_DEMO:
      Serial.println("MODE: DEMO | no valid A CSV; cube uses SYNTHETIC demo roll/pitch/yaw/zoom, NOT A data.");
      break;
    case MODE_NO_A:
      Serial.println("MODE: NO A | A CSV stale; holding the last valid values.");
      break;
    default:
      Serial.printf("MODE: WAIT | listening on GPIO%d or USB CDC at %lu baud for A CSV: t_ms,roll,pitch,yaw,zoom\n",
                    PIN_ANGLE_RX, (unsigned long)ANGLE_BAUD);
      break;
  }
}

static uint8_t decideMode(uint32_t nowMs) {
  bool fresh = haveData && ((uint32_t)(nowMs - lastValidDataMs) <= DATA_TIMEOUT_MS);
  if (fresh) return MODE_LIVE;

  if (haveData) {
    return DEMO_IF_NO_ANGLE ? MODE_DEMO : MODE_NO_A;
  }

  if (DEMO_IF_NO_ANGLE && (uint32_t)(nowMs - bootMs) >= DEMO_START_DELAY_MS) {
    return MODE_DEMO;
  }
  return MODE_WAIT;
}

// ======================= 数值工具 =======================
// 折算到 [-180, 180)，与 A 的 wrap/yaw 归一化为同一周期。
static float wrap180(float angle) {
  angle = fmodf(angle + 180.0f, 360.0f);
  if (angle < 0.0f) angle += 360.0f;
  return angle - 180.0f;
}

static float tidyForDisplay(float value) {
  float rounded = roundf(value * 10.0f) / 10.0f;
  return (rounded == 0.0f) ? 0.0f : rounded;
}

// ======================= OLED 绘制 =======================
static void drawCube(float pitchDeg, float rollDeg, float yawDeg, float zoom) {
  // 符号常量留出微调接口，默认严格按 A 的轴定义：
  // roll 绕 X，pitch 绕 Y，yaw 绕 Z，都是右手定则正方向。
  const float pitch = pitchDeg * DEG_TO_RAD * PITCH_SIGN;
  const float roll  = rollDeg * DEG_TO_RAD * ROLL_SIGN;
  const float yaw   = yawDeg * DEG_TO_RAD * YAW_SIGN;
  const float sp = sinf(pitch), cp = cosf(pitch);
  const float sr = sinf(roll),  cr = cosf(roll);
  const float sy = sinf(yaw),   cy = cosf(yaw);

  // zoom：把 A 的 0.2..5.0 缩放映射到合适的显示焦距，并封顶以保证不出视窗。
  float zc = zoom;
  if (zc < 0.2f) zc = 0.2f;
  if (zc > 5.0f) zc = 5.0f;
  float focal = CAMERA_BASE_FOCAL * powf(zc, ZOOM_FOCAL_EXPONENT);
  if (focal > CAMERA_MAX_FOCAL) focal = CAMERA_MAX_FOCAL;

  int16_t screenX[8];
  int16_t screenY[8];

  for (uint8_t i = 0; i < 8; i++) {
    float x0 = CUBE_VERTICES[i][0];
    float y0 = CUBE_VERTICES[i][1];
    float z0 = CUBE_VERTICES[i][2];

    // 1) 绕 Z 轴转 yaw（右手定则）：x1 = x*cos(y) - y*sin(y)
    float x1 = x0 * cy - y0 * sy;
    float y1 = x0 * sy + y0 * cy;
    float z1 = z0;

    // 2) 绕 X 轴转 roll（右手定则）
    float x2 = x1;
    float y2 = y1 * cr - z1 * sr;
    float z2 = y1 * sr + z1 * cr;

    // 3) 绕 Y 轴转 pitch（右手定则）
    float x3 = x2 * cp + z2 * sp;
    float y3 = y2;
    float z3 = -x2 * sp + z2 * cp;

    // 4) 透视投影：z3 越大（离观察者越近），scale 越大，看起来越近。
    float denom = CAMERA_DIST - z3;
    if (denom < 0.25f) denom = 0.25f;  // 防御除零，本参数范围内不会触发
    float scale = focal / denom;

    // 屏幕 y 向下，3D 的 +y 向上，所以屏幕 y 用减号。
    screenX[i] = (int16_t)lroundf(CUBE_CENTER_X + x3 * scale);
    screenY[i] = (int16_t)lroundf(CUBE_CENTER_Y - y3 * scale);
  }

  // 12 条边全画，不做遮挡剔除 -> 看起来像一个透明线框盒子。
  for (uint8_t e = 0; e < 12; e++) {
    uint8_t a = CUBE_EDGES[e][0];
    uint8_t b = CUBE_EDGES[e][1];
    display.drawLine(screenX[a], screenY[a], screenX[b], screenY[b], SSD1306_WHITE);
  }

  // 8 个顶点各画一个 2x2 小方点，方便数清角点。
  for (uint8_t i = 0; i < 8; i++) {
    display.fillRect(screenX[i] - 1, screenY[i] - 1, 2, 2, SSD1306_WHITE);
  }
}

// 画一整帧：左边 3D 盒子，右边数值和状态。内容与 docs/oled_preview.png 对应。
static void renderFrame(float pitchDeg, float rollDeg, float yawDeg, float zoom, uint8_t mode) {
  display.clearDisplay();

  drawCube(pitchDeg, rollDeg, yawDeg, zoom);

  // 细分隔线：x=82，y=2..59。3D 视窗宽 82 像素，文字栏宽 46 像素。
  display.drawFastVLine(82, 2, 58, SSD1306_WHITE);

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);

  char textLine[16];
  snprintf(textLine, sizeof(textLine), "P%+6.1f", tidyForDisplay(pitchDeg));
  display.setCursor(85, 2);
  display.print(textLine);

  snprintf(textLine, sizeof(textLine), "R%+6.1f", tidyForDisplay(rollDeg));
  display.setCursor(85, 11);
  display.print(textLine);

  snprintf(textLine, sizeof(textLine), "Y%+6.1f", tidyForDisplay(yawDeg));
  display.setCursor(85, 20);
  display.print(textLine);

  float zShow = roundf(zoom * 100.0f) / 100.0f;
  if (zShow == 0.0f) zShow = 0.0f;  // 避免 "-0.00"
  snprintf(textLine, sizeof(textLine), "Z%6.2f", zShow);
  display.setCursor(85, 29);
  display.print(textLine);

  display.drawFastHLine(85, 39, 42, SSD1306_WHITE);

  // 实心点只表示正在用 A 的实时 CSV；DEMO / WAIT / NO A 都是空心点。
  if (mode == MODE_LIVE) {
    display.fillCircle(87, 50, 2, SSD1306_WHITE);
  } else {
    display.drawCircle(87, 50, 2, SSD1306_WHITE);
  }
  display.setCursor(94, 46);
  display.print(modeLabel(mode));

  display.display();
}

// ======================= 初始化 =======================
static bool deviceResponds(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission(true) == 0;
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // 电脑不读 USB 串口时也不阻塞 OLED 刷新

  // 先开 UART1 接收，免得等 OLED 初始化时漏掉 A 已经发出的数据。
  pinMode(PIN_ANGLE_RX, INPUT_PULLUP);  // 没接 A 时 RX 不悬空
  Serial1.begin(ANGLE_BAUD, SERIAL_8N1, PIN_ANGLE_RX, -1);  // 只用 RX，不占用 TX

  delay(800);  // 等 USB 串口枚举；这段时间 A 若已发 CSV，会暂存在 UART 接收缓冲里

  Serial.println();
  Serial.println("BOOT: B side final | OLED wireframe cube + A CSV receiver");
  Serial.printf("OLED: SSD1306 128x64 | SDA=GPIO%d SCL=GPIO%d addr=0x%02X @ %lu Hz\n",
                PIN_OLED_SDA, PIN_OLED_SCL, OLED_I2C_ADDR, (unsigned long)OLED_I2C_HZ);
  Serial.printf("INPUT: UART1 RX=GPIO%d OR USB CDC @ %lu baud, 8N1 | expects A CSV: t_ms,roll,pitch,yaw,zoom\n",
                PIN_ANGLE_RX, (unsigned long)ANGLE_BAUD);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL, OLED_I2C_HZ);
  Wire.setTimeOut(50);
  delay(80);

  while (!deviceResponds(OLED_I2C_ADDR)) {
    Serial.printf("ERROR: OLED not responding at 0x%02X. Check VCC=3V3, GND, SDA=GPIO%d, SCL=GPIO%d.\n",
                  OLED_I2C_ADDR, PIN_OLED_SDA, PIN_OLED_SCL);
    delay(1000);
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR, true, false)) {
    Serial.println("ERROR: SSD1306 allocation failed.");
    while (true) delay(1000);
  }

  bootMs = millis();
  activeMode = MODE_WAIT;
  renderFrame(0.0f, 0.0f, 0.0f, 1.0f, MODE_WAIT);
  logMode(MODE_WAIT);
  Serial.printf("CONFIG: demo=%s | timeout=%lu ms | frame target=%lu ms | signs R/P/Y=%+.0f/%+.0f/%+.0f\n",
                DEMO_IF_NO_ANGLE ? "ON" : "OFF",
                (unsigned long)DATA_TIMEOUT_MS,
                (unsigned long)FRAME_INTERVAL_MS,
                ROLL_SIGN, PITCH_SIGN, YAW_SIGN);
}

// ======================= 主循环 =======================
void loop() {
  static uint32_t nextFrameMs = 0;
  static uint32_t lastFrameUs = 0;
  static bool haveFrameTime = false;

  // 1) 每圈都先收串口，不阻塞；OLED 忙时到达的数据也不会丢。
  pollInputs();

  uint32_t nowMs = millis();
  if ((int32_t)(nowMs - nextFrameMs) < 0) return;

  // 目标约 40 FPS。若 OLED 刷新本身较慢，重新对齐节拍，不补画旧帧。
  nextFrameMs += FRAME_INTERVAL_MS;
  if ((int32_t)(nowMs - nextFrameMs) > 100) {
    nextFrameMs = nowMs + FRAME_INTERVAL_MS;
  }

  uint32_t nowUs = micros();
  float dt = (nowUs - lastFrameUs) * 1e-6f;
  lastFrameUs = nowUs;
  if (!haveFrameTime || dt <= 0.0f || dt > 0.15f) {
    dt = (float)FRAME_INTERVAL_MS / 1000.0f;
    haveFrameTime = true;
  }

  // 2) 决定当前数据来源：A 实时 / 合成演示 / 等待 / 断线保持。
  uint8_t newMode = decideMode(nowMs);
  if (newMode != activeMode) {
    activeMode = newMode;
    if (activeMode == MODE_DEMO) demoT = 0.0f;
    logMode(activeMode);
  }

  // 3) 更新目标值。
  if (activeMode == MODE_LIVE) {
    // targetRoll/Pitch/Yaw/Zoom 已由 handleCsvLine() 写入。
  } else if (activeMode == MODE_DEMO) {
    // 仅用于单独测试 B 的本地合成摆动；屏幕明确显示 DEMO，不冒充 A 数据。
    demoT += dt;
    targetPitchDeg = DEMO_PITCH_AMP * sinf(demoT * DEMO_PITCH_RATE);
    targetRollDeg  = DEMO_ROLL_AMP  * sinf(demoT * DEMO_ROLL_RATE + DEMO_ROLL_PHASE);
    targetYawDeg   = DEMO_YAW_AMP   * sinf(demoT * DEMO_YAW_RATE + DEMO_YAW_PHASE);
    targetZoom     = DEMO_ZOOM_BASE + DEMO_ZOOM_AMP * sinf(demoT * DEMO_ZOOM_RATE);
  } else if (activeMode == MODE_WAIT) {
    targetPitchDeg = 0.0f;
    targetRollDeg = 0.0f;
    targetYawDeg = 0.0f;
    targetZoom = 1.0f;
  }
  // MODE_NO_A：保持最后的 target 值不变。

  // 4) 显示值平滑跟随目标值。A 约 50 Hz 更新，这里约 40 Hz 刷新，
  //    每次只走一小步，眼睛看到的是连续转动而不是跳变。
  //    角度用 wrap180 取最短方向，roll/yaw 越过 ±180° 时也不会反向大绕一圈。
  float k = 1.0f - expf(-dt / FOLLOW_TAU_S);
  if (k < 0.0f) k = 0.0f;
  if (k > 1.0f) k = 1.0f;
  shownRollDeg  = wrap180(shownRollDeg  + k * wrap180(targetRollDeg  - shownRollDeg));
  shownPitchDeg = wrap180(shownPitchDeg + k * wrap180(targetPitchDeg - shownPitchDeg));
  shownYawDeg   = wrap180(shownYawDeg   + k * wrap180(targetYawDeg   - shownYawDeg));
  shownZoom    += k * (targetZoom - shownZoom);

  // 5) 画到 OLED 的 RAM 缓冲，再一次性推到屏幕（整屏刷新，不闪烁）。
  renderFrame(shownPitchDeg, shownRollDeg, shownYawDeg, shownZoom, activeMode);
}
