/*
 * H3：INMP441 数字麦克风 I2S 验证固件
 *
 * 目的只有一个：确认麦克风接线是通的。串口打印实时电平，
 * 安静时数字很小且几乎不动，说话时明显跳动 —— 就算通过。
 *
 * 接线（引脚在 docs/硬件规格.md 里定好的，避开了摄像头占用的 GPIO 4~18）：
 *   INMP441 VDD -> 3.3V
 *   INMP441 GND -> GND
 *   INMP441 L/R -> GND（选左声道）
 *   INMP441 SCK -> GPIO 14 (BCLK)
 *   INMP441 WS  -> GPIO 21 (LRCK)
 *   INMP441 SD  -> GPIO 38 (DOUT)
 *
 * 串口 115200。注意：串口日志只在通电/复位时打印一次，
 * 打开串口助手后要按一下板子的 RST 键才能看到开头。
 */

#include <Arduino.h>
#include <ESP_I2S.h>

#define I2S_BCLK 14
#define I2S_WS 21
#define I2S_DIN 38

#define SAMPLE_RATE 16000

I2SClass I2S;

static void halt(const char *msg) {
  Serial.println(msg);
  while (true) delay(1000);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("========== H3 INMP441 I2S 测试 ==========");
  Serial.println("引脚：BCLK=14  WS=21  DIN=38");

  // 参数顺序：bclk, ws, dout(不用给 -1), din
  I2S.setPins(I2S_BCLK, I2S_WS, -1, I2S_DIN);
  if (!I2S.begin(I2S_MODE_STD, SAMPLE_RATE,
                 I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO)) {
    halt("I2S 初始化失败：检查 14/21/38 接线与 3.3V 供电");
  }
  Serial.println("I2S 就绪 16kHz / 32bit / 立体声");
  Serial.println("安静时数字应该很小，说话时会明显跳动");
  Serial.println("如果全是 0 或一直不变 -> DIN 接线错 / L-R 没接地 / 供电不对");
}

void loop() {
  const int FRAMES = 256;              // 每次读 256 帧
  static int32_t buf[FRAMES * 2];      // 立体声：每帧 2 个 32bit 字

  size_t want = sizeof(buf);
  size_t got = I2S.readBytes((char *)buf, want);
  if (got == 0) {
    Serial.println("没读到数据（检查 DIN / L-R / 3.3V）");
    delay(500);
    return;
  }

  long peak = 0;
  double sum = 0;
  int n = got / 4;
  for (int i = 0; i < n; i++) {
    int32_t v = buf[i] >> 8;   // INMP441 是 24bit 左对齐，右移 8 位还原
    long a = labs(v);
    if (a > peak) peak = a;
    sum += (double)v * (double)v;
  }
  double rms = sqrt(sum / (n > 0 ? n : 1));

  // 电平条：rms 量级大概几千，除以 2000 缩成 0~40 格
  int level = (int)(rms / 2000.0);
  if (level > 40) level = 40;

  char bar[64];
  int p = 0;
  for (int i = 0; i < level; i++) bar[p++] = '#';
  bar[p] = '\0';

  Serial.printf("peak %8ld  rms %8.0f  |%s\n", peak, rms, bar);

  delay(50);   // 别刷太快，不然串口助手看不清
}
