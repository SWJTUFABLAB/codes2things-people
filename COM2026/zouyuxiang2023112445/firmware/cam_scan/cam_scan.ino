/*
 * cam_scan —— ESP32-S3 摄像头引脚映射自动扫描
 *
 * 用途：不确定板子的摄像头接在哪些 GPIO 上时，逐个尝试 ESP32 核心自带的几套
 *       ESP32-S3 引脚方案，找出能成功初始化的那套，并打印摄像头型号（PID）
 *       和实际抓到的一帧 JPEG 大小。
 *
 * 用法：
 *   1. Arduino IDE 打开本文件夹（cam_scan），它会自动识别 cam_scan.ino
 *   2. Tools 设置：
 *        Board            = ESP32S3 Dev Module
 *        USB CDC On Boot  = Disabled   （用 UART 口时必须 Disabled）
 *        PSRAM            = OPI PSRAM
 *        Port             = COM9
 *   3. 上传 → 打开串口监视器（波特率 115200）→ 看结果
 *   4. 扫到结果后，把打印出来的宏名在 CameraWebServer/board_config.h 里取消注释
 *
 * 说明：本文件只做探测，不连 WiFi、不建网页，出问题最好定位。
 */

#include <Arduino.h>
#include "esp_camera.h"

// ---------------------------------------------------------------
// 候选引脚方案：全部取自核心自带 camera_pins.h 里的 ESP32-S3 部分
// 按可能性从高到低排列，扫到第一个成功的就停
// ---------------------------------------------------------------
struct PinMap {
  const char *name;
  int pwdn, reset, xclk, siod, sioc;          // 控制 + SCCB
  int y9, y8, y7, y6, y5, y4, y3, y2;         // 数据线 D7~D0
  int vsync, href, pclk;                      // 同步信号
};

static const PinMap CANDIDATES[] = {
  // 1) Espressif ESP32-S3-EYE：引脚集中在 4~18 一段连续区间，
  //    这是"开发板 + 摄像头排座"类设计最常见的走法
  {"CAMERA_MODEL_ESP32S3_EYE",
   -1, -1, 15, 4, 5,
   16, 17, 18, 12, 10, 8, 9, 11,
   6, 7, 13},

  // 2) ESP32-S3-CAM-LCD（带屏幕的那款）
  {"CAMERA_MODEL_ESP32S3_CAM_LCD",
   -1, -1, 40, 17, 18,
   39, 41, 42, 12, 3, 14, 47, 13,
   21, 38, 11},

  // 3) M5Stack UnitCamS3
  {"CAMERA_MODEL_M5STACK_CAMS3_UNIT",
   -1, 21, 11, 17, 41,
   13, 4, 10, 5, 7, 16, 15, 6,
   42, 18, 12},

  // 4) DFRobot FireBeetle2 / Romeo ESP32-S3（两者引脚相同）
  {"CAMERA_MODEL_DFRobot_FireBeetle2_ESP32S3",
   -1, -1, 45, 1, 2,
   48, 46, 8, 7, 4, 41, 40, 39,
   6, 42, 5},

  // 5) Seeed XIAO ESP32S3 Sense
  {"CAMERA_MODEL_XIAO_ESP32S3",
   -1, -1, 10, 40, 39,
   48, 11, 12, 14, 16, 18, 17, 15,
   38, 47, 13},
};

// 注意：esp32-camera 3.3.12 的 PID 枚举是"混合位宽"的（见 sensor.h），
// OV2640 是单字节 0x26，OV3660 却是 16 位 0x3660，不能一律按 0x2642 这类写法理解
static const char *sensorName(uint16_t pid) {
  switch (pid) {
    case 0x26:   return "OV2640";
    case 0x3660: return "OV3660";
    case 0x5640: return "OV5640";
    case 0x76:   return "OV7670";
    case 0x77:   return "OV7725";
    case 0x96:   return "OV9650";
    case 0x9b:   return "GC0308";
    case 0x30:   return "BF3005";
    default:     return "未知型号";
  }
}

// 尝试用某一套引脚初始化摄像头，成功返回 true
static bool tryConfig(const PinMap &m) {
  camera_config_t cfg = {};  // 必须清零：未显式赋值的字段否则是垃圾值

  cfg.pin_pwdn     = m.pwdn;
  cfg.pin_reset    = m.reset;
  cfg.pin_xclk     = m.xclk;
  cfg.pin_sccb_sda = m.siod;
  cfg.pin_sccb_scl = m.sioc;

  cfg.pin_d7 = m.y9;  cfg.pin_d6 = m.y8;
  cfg.pin_d5 = m.y7;  cfg.pin_d4 = m.y6;
  cfg.pin_d3 = m.y5;  cfg.pin_d2 = m.y4;
  cfg.pin_d1 = m.y3;  cfg.pin_d0 = m.y2;

  cfg.pin_vsync = m.vsync;
  cfg.pin_href  = m.href;
  cfg.pin_pclk  = m.pclk;

  cfg.xclk_freq_hz     = 20000000;
  cfg.ledc_timer       = LEDC_TIMER_0;
  cfg.ledc_channel     = LEDC_CHANNEL_0;
  cfg.pixel_format     = PIXFORMAT_JPEG;
  cfg.frame_size       = FRAMESIZE_QVGA;  // 扫描阶段用小分辨率，最快
  cfg.jpeg_quality     = 12;
  cfg.fb_count         = 1;
  cfg.grab_mode        = CAMERA_GRAB_WHEN_EMPTY;
  cfg.sccb_i2c_port    = 0;
  cfg.jpeg_buffer_size = 0;
  cfg.fb_location      = psramFound() ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;

  esp_err_t err = esp_camera_init(&cfg);
  if (err != ESP_OK) {
    Serial.printf("      -> 失败，错误码 0x%x\n", err);
    esp_camera_deinit();  // 释放本次尝试占用的 I2S / DMA / GPIO
    return false;
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // 给串口监视器留出打开时间

  Serial.println();
  Serial.println("========== ESP32-S3 摄像头引脚扫描 ==========");
  Serial.println();
  Serial.printf("芯片型号   : %s (rev %d)\n", ESP.getChipModel(), ESP.getChipRevision());
  Serial.printf("CPU 频率   : %d MHz\n", ESP.getCpuFreqMHz());
  Serial.printf("Flash      : %u 字节\n", ESP.getFlashChipSize());
  Serial.printf("PSRAM 总量 : %u 字节\n", ESP.getPsramSize());
  Serial.printf("PSRAM 可用 : %u 字节\n", ESP.getFreePsram());

  if (!psramFound()) {
    Serial.println();
    Serial.println("[警告] 没检测到 PSRAM！摄像头帧缓冲会不够用。");
    Serial.println("       请检查 Tools -> PSRAM 是否设成 OPI PSRAM。");
  }

  const int n = sizeof(CANDIDATES) / sizeof(CANDIDATES[0]);
  Serial.printf("\n共 %d 套候选方案，逐个尝试（每套失败会打印错误码）：\n\n", n);

  const PinMap *hit = nullptr;
  for (int i = 0; i < n; i++) {
    Serial.printf("[%d/%d] %s\n", i + 1, n, CANDIDATES[i].name);
    if (tryConfig(CANDIDATES[i])) {
      hit = &CANDIDATES[i];
      break;
    }
    delay(300);
  }

  if (!hit) {
    Serial.println();
    Serial.println("全部方案都失败，按这个顺序排查：");
    Serial.println("  1. Tools -> PSRAM 是否为 OPI PSRAM（最常见原因）");
    Serial.println("  2. 摄像头排线是否插到底、金手指方向是否正确");
    Serial.println("  3. 换个 USB 口或数据线（供电不足会导致 probe 失败）");
    Serial.println("  4. 如果以上都确认过，把串口完整输出发出来分析");
    return;
  }

  Serial.println();
  Serial.println("---------------------------------------------");
  Serial.printf(">>> 成功：%s\n", hit->name);
  Serial.println("---------------------------------------------");

  sensor_t *s = esp_camera_sensor_get();
  if (s) {
    Serial.printf("摄像头 PID : 0x%04X  ->  %s\n", s->id.PID, sensorName(s->id.PID));
  }

  // 真的抓一帧，证明不只是 probe 成功
  camera_fb_t *fb = esp_camera_fb_get();
  if (fb) {
    Serial.printf("抓帧成功   : %d x %d，JPEG 共 %u 字节\n",
                  (int)fb->width, (int)fb->height, (unsigned)fb->len);
    esp_camera_fb_return(fb);
  } else {
    Serial.println("抓帧失败   : 初始化成功但取不到图像（多半是供电或排线接触问题）");
  }

  Serial.println();
  Serial.println("下一步：");
  Serial.printf("  把 Arduino 示例 CameraWebServer/board_config.h 里的\n");
  Serial.printf("  #define %s\n", hit->name);
  Serial.println("  取消注释（其余 CAMERA_MODEL_* 保持注释），即可出图。");
}

void loop() {
  delay(1000);
}
