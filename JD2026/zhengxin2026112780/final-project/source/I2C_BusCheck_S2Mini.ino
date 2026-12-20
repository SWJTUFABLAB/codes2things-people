/* =============================================================================
 * ESP32-S2 Mini I2C 接线诊断（只扫描，不初始化 MPU6050 / OLED）
 *
 * 用途：主程序报“未找到 MPU6050”且 OLED 不亮时，判断模块到底接在哪组引脚上。
 * 开发板：Arduino IDE 选 “LOLIN S2 Mini”，串口监视器 115200。
 *
 * 本项目的实际接线：SDA=GPIO8，SCL=GPIO9。程序依次测试：
 *   测试 1：GPIO8/9 @100kHz（较宽松的速度，先看模块在不在线）
 *   测试 2：GPIO8/9 @400kHz（主程序使用的速度，看高速下是否稳定）
 *   测试 3：GPIO33/35 @100kHz（对照用；若只有这里能扫到，说明之前可能把引脚号看错了）
 *
 * 正常应看到：
 *   [TEST 1] SDA=GPIO8 SCL=GPIO9 @100kHz
 *     found 0x3C  -> OLED SSD1306
 *     found 0x68  -> MPU6050
 *     RESULT: BOTH FOUND
 *
 * 注意：MPU6050 的 AD0 接 3V3 时地址可能是 0x69，也算正常。
 * 本程序只读地址应答，不读取传感器，不会改任何模块配置。
 * ========================================================================== */

#include <Wire.h>

struct BusTest {
  uint8_t sda;
  uint8_t scl;
  uint32_t frequency;
};

static const BusTest TESTS[] = {
  {8, 9, 100000UL},
  {8, 9, 400000UL},
  {33, 35, 100000UL},
};
static const uint8_t TEST_COUNT = sizeof(TESTS) / sizeof(TESTS[0]);

// 扫描当前 Wire 上 0x01~0x7E 的所有地址
static void scanCurrentBus(uint8_t testIndex) {
  const BusTest &test = TESTS[testIndex];
  Serial.printf("\n[TEST %u] SDA=GPIO%u  SCL=GPIO%u  @%luHz\n",
                testIndex + 1, test.sda, test.scl, (unsigned long)test.frequency);

  uint8_t count = 0;
  bool sawOled = false;
  bool sawMpu = false;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() != 0) continue;   // 没有应答

    count++;
    const char *name = "unknown / other device";
    if (addr == 0x3C || addr == 0x3D) {
      name = "OLED SSD1306 (I2C address)";
      sawOled = true;
    } else if (addr == 0x68 || addr == 0x69) {
      name = "MPU6050 / compatible IMU (I2C address)";
      sawMpu = true;
    }
    Serial.printf("  found 0x%02X  -> %s\n", addr, name);
  }

  if (count == 0) {
    Serial.println("  (no device ACK on this pin pair)");
    return;
  }

  if (sawOled && sawMpu) {
    Serial.printf("  RESULT: BOTH FOUND on GPIO%u/GPIO%u\n", test.sda, test.scl);
  } else if (sawOled) {
    Serial.println("  RESULT: OLED ONLY -> OLED wiring works; check MPU6050 wiring/AD0/power");
  } else if (sawMpu) {
    Serial.println("  RESULT: MPU6050 ONLY -> sensor wiring works; check OLED wiring/power");
  } else {
    Serial.println("  RESULT: only unrecognised address(es), check module model");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1200);   // 给 USB CDC 串口留出枚举时间
  Serial.println();
  Serial.println("=== ESP32-S2 Mini I2C bus check ===");
  Serial.println("Testing GPIO8/9 at 100k and 400k, then GPIO33/35 at 100k, every 3 s.");
}

void loop() {
  for (uint8_t i = 0; i < TEST_COUNT; i++) {
    if (i > 0) {
      Wire.end();          // 释放上一组引脚，换到下一组
      delay(40);
    }

    const BusTest &test = TESTS[i];
    if (!Wire.begin(test.sda, test.scl, test.frequency)) {
      Serial.printf("\n[TEST %u] SDA=GPIO%u SCL=GPIO%u : Wire.begin() failed\n",
                    i + 1, test.sda, test.scl);
      continue;
    }
    delay(30);
    scanCurrentBus(i);
  }

  Wire.end();              // 本轮结束，下一轮重新从第 1 组开始
  Serial.println("\n--- rescan in 3 s ---");
  delay(3000);
}
