/*
 * B 端 · 第 2 步：在 OLED 上画一个静止的线框立方体
 * 开发板：LOLIN / WEMOS S2 Mini + SSD1306 128x64 I2C OLED（地址 0x3C）
 * 库：Adafruit SSD1306 + Adafruit GFX
 *
 * 这一步不接 A 的角度，也不读串口角度；只把立方体固定转到一个
 * 容易看清立体感的角度（pitch=+28°, roll=+22°），确认：
 *   - 8 个顶点、12 条边都画对了；
 *   - 形状是一个透明线框盒子，而不是一团乱线；
 *   - 屏幕方向和整屏范围正常。
 *
 * 接线：OLED VCC→3V3，GND→GND，SDA→GPIO33，SCL→GPIO35。
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- 屏幕 / I2C ----------------
static const int PIN_OLED_SDA = 33;
static const int PIN_OLED_SCL = 35;
static const uint32_t OLED_I2C_HZ = 400000;
static const uint8_t OLED_I2C_ADDR = 0x3C;
static const int SCREEN_W = 128;
static const int SCREEN_H = 64;

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1, 400000UL, 400000UL);

// ---------------- 固定姿态（先只改这两个数就能试不同角度） ----------------
static const float FIXED_PITCH_DEG = 28.0f;  // 绕 +Y 轴，右手定则为正
static const float FIXED_ROLL_DEG  = 22.0f;  // 绕 +X 轴，右手定则为正

// ---------------- 立方体几何 ----------------
// 中心在原点，边长 2。8 个顶点 = 每个坐标取 -1 或 +1 的全部组合。
// 顶点编号：
//   0(-,-,-)  1(+,-,-)  2(+,+,-)  3(-,+,-)   <- z=-1 这一面
//   4(-,-,+)  5(+,-,+)  6(+,+,+)  7(-,+,+)   <- z=+1 这一面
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

// 12 条边 = 两个面的各 4 条边 + 连接两个面的 4 条竖边。
// 每一对数字是上面 VERTICES 的下标；画线时把两个端点连起来。
static const uint8_t CUBE_EDGES[12][2] = {
  {0, 1}, {1, 2}, {2, 3}, {3, 0},  // z = -1 面
  {4, 5}, {5, 6}, {6, 7}, {7, 4},  // z = +1 面
  {0, 4}, {1, 5}, {2, 6}, {3, 7},  // 两个面之间的 4 条连接边
};

// ---------------- 透视投影相机 ----------------
// 屏幕坐标系：x 向右，y 向下；3D 坐标系：x 向右，y 向上，z 指向观察者。
// 相机在 z = +CAMERA_DIST，朝 z 减小的方向看；离相机近的点投影后更大。
static const float CUBE_CENTER_X = 64.0f;
static const float CUBE_CENTER_Y = 32.0f;
static const float CAMERA_FOCAL = 76.0f;   // 像素单位，越大盒子越大
static const float CAMERA_DIST = 5.0f;     // 相机到立方体中心的距离（立方体半边长是 1）

static bool deviceResponds(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission(true) == 0;
}

// 画线框立方体：8 个顶点先旋转，再投影到 128x64 屏幕，最后连 12 条边。
static void drawCube(float pitchDeg, float rollDeg) {
  // 角度换成弧度；DEG_TO_RAD 由 Arduino.h 提供。
  const float pitch = pitchDeg * DEG_TO_RAD;
  const float roll  = rollDeg * DEG_TO_RAD;
  const float sp = sinf(pitch), cp = cosf(pitch);
  const float sr = sinf(roll),  cr = cosf(roll);

  int16_t screenX[8];
  int16_t screenY[8];

  for (uint8_t i = 0; i < 8; i++) {
    float x = CUBE_VERTICES[i][0];
    float y = CUBE_VERTICES[i][1];
    float z = CUBE_VERTICES[i][2];

    // 第 1 步：绕 X 轴转 roll（右手定则）。
    //   y' = y*cos(roll) - z*sin(roll)
    //   z' = y*sin(roll) + z*cos(roll)
    //   x 不变
    float y1 = y * cr - z * sr;
    float z1 = y * sr + z * cr;

    // 第 2 步：绕 Y 轴转 pitch（右手定则）。
    //   x'' = x*cos(pitch) + z'*sin(pitch)
    //   z'' = -x*sin(pitch) + z'*cos(pitch)
    //   y' 不变
    float x2 = x * cp + z1 * sp;
    float y2 = y1;
    float z2 = -x * sp + z1 * cp;

    // 第 3 步：透视投影。scale 是“每个 3D 单位对应多少像素”。
    float denom = CAMERA_DIST - z2;
    if (denom < 0.25f) denom = 0.25f;  // 本立方体不会触发，防止除零
    float scale = CAMERA_FOCAL / denom;

    // 屏幕 y 轴向下，所以 3D 的 +y 在屏幕上是减号。
    screenX[i] = (int16_t)lroundf(CUBE_CENTER_X + x2 * scale);
    screenY[i] = (int16_t)lroundf(CUBE_CENTER_Y - y2 * scale);
  }

  // 把 12 对端点连成 12 条边。线框是“透明”的：12 条都画，不做遮挡剔除。
  for (uint8_t e = 0; e < 12; e++) {
    uint8_t a = CUBE_EDGES[e][0];
    uint8_t b = CUBE_EDGES[e][1];
    display.drawLine(screenX[a], screenY[a], screenX[b], screenY[b], SSD1306_WHITE);
  }

  // 每个顶点再画一个 2x2 的小方点，方便一眼数清 8 个角。
  for (uint8_t i = 0; i < 8; i++) {
    display.fillRect(screenX[i] - 1, screenY[i] - 1, 2, 2, SSD1306_WHITE);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  delay(1000);

  Serial.println();
  Serial.println("BOOT: B side step 2 | static wireframe cube");
  Serial.printf("Cube pose: pitch=%+.1f deg, roll=%+.1f deg | 8 vertices, 12 edges\n",
                FIXED_PITCH_DEG, FIXED_ROLL_DEG);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL, OLED_I2C_HZ);
  Wire.setTimeOut(50);
  delay(80);

  while (!deviceResponds(OLED_I2C_ADDR)) {
    Serial.printf("ERROR: no OLED ACK at 0x%02X. Check VCC=3V3, GND, SDA=33, SCL=35.\n", OLED_I2C_ADDR);
    delay(1000);
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR, true, false)) {
    Serial.println("ERROR: SSD1306 allocation failed.");
    while (true) delay(1000);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  drawCube(FIXED_PITCH_DEG, FIXED_ROLL_DEG);
  display.display();

  Serial.println("STATUS: static cube drawn. You should see a transparent wireframe box.");
  Serial.println("NEXT: if the shape looks right, upload B_Cube_Final.");
}

void loop() {
  // 画面由 OLED 显存保持，静止立方体不需要刷新。
  delay(1000);
}
