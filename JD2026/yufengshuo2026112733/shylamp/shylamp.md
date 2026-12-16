/* ============================================================
   胆小台灯 ShyLamp —— 无第三方库版本
   平台：ESP32-C3 SuperMini（Arduino IDE）
   核心：esp32 by Espressif 2.x / 3.x 均可（内部自动适配）
   依赖：无（不使用 ESP32Servo.h / Servo.h）
   原理：直接操作 LEDC 外设输出舵机 PWM 信号

   ------------------------------------------------------------
   ★ 相对原版 ESP32 的三处必要改动（不是可选优化）：

   1) 引脚：C3 SuperMini 只引出 GPIO 0~10 与 20、21，共 13 个。
      原版 TRIGGER_PIN=15 在 C3 上不存在，编译不报错但永远读不到信号。
   2) PWM 分辨率：C3 的 LEDC 最大 14 位（ESP32 是 20 位）。
      原版 PWM_RES=16 会让 ledcAttach() 返回 false，舵机不动。
   3) ledcWrite() 参数：核心 3.x 第一个参数是「引脚号」，2.x 是「通道号」。
      原版在 3.x 分支下传的是 PWM_CHANNEL(=0)，会把 PWM 打到 GPIO0 上。
   ------------------------------------------------------------
   ★ 能力差异：ESP32-C3 没有电容触摸外设，touchRead() 不可用。
      触发源只能用数字电平类器件（红外避障 / PIR / 按键 / 光敏比较器）。
   ============================================================ */

// ---------------- 引脚定义（已按 SuperMini 实际可用引脚重排） ----------------
const int SERVO_PIN    = 4;    // 舵机信号线（GPIO4，普通 IO，最稳）
const int TRIGGER_PIN  = 5;    // 触发输入，低电平触发（红外/PIR/按键）
const int LED_PIN      = 8;    // 板载蓝色 LED（GPIO8，低电平点亮）
const bool LED_ACTIVE_LOW = true;   // 板载 LED 为灌电流接法；外接 LED 若高电平点亮改 false

/* 引脚使用备忘：
   推荐空闲脚   GPIO 3 / 6 / 7 / 10
   谨慎使用     GPIO 2、8、9 是 strapping 脚（影响启动模式）
                - GPIO8 已接板载 LED，板上有上拉，正常启动不受影响；
                  若出现上电不启动，把 LED_PIN 改成 6 再试。
                - GPIO9 接板载 BOOT 键，别外接会拉低的电路。
   禁止使用     GPIO 20 / 21 = UART0 RX/TX，SuperMini 靠它接 CH340 下载与串口，
                占用后烧录和串口监视器都会失效。
                GPIO 18 / 19 = USB D-/D+，未引出。
                GPIO 11~17 在 C3 SuperMini 上未引出。                 */

// ---------------- 舵机 PWM 参数 ----------------
const int PWM_CHANNEL  = 0;    // 仅核心 2.x 使用；C3 共 6 个 LEDC 通道(0~5)
const int PWM_FREQ     = 50;   // 舵机标准频率 50Hz
const int PWM_RES      = 14;   // ★ C3 上限 14 位（写成 16 会初始化失败）

const uint32_t PWM_PERIOD_US = 20000;                 // 50Hz → 20ms
const uint32_t PWM_DUTY_MAX  = (1UL << PWM_RES) - 1;  // 14 位 → 16383

/* 精度说明：14 位 / 20ms ≈ 1.22us 一级，500~2500us 行程约 1636 级，
   折算到 180° 是每度约 9 级，对舵机抖动动作完全够用。            */

// ---------------- 舵机角度参数 ----------------
const float SERVO_MIN_ANGLE = 0;      // 最小角度
const float SERVO_MAX_ANGLE = 180;    // 最大角度
const int   SERVO_MIN_US    = 500;    // 0°  对应脉宽 500us
const int   SERVO_MAX_US    = 2500;   // 180° 对应脉宽 2500us

// ---------------- 行为参数 ----------------
const int SHAKE_DELAY     = 15;   // 抖动每步间隔(ms)，越小越快
const int SHAKE_TIMES     = 3;    // 连续抖动次数
const int SHAKE_ANGLE     = 12;   // 抖动幅度(度)
const int REST_ANGLE      = 90;   // 静止时灯头朝向
const unsigned long COOL_DOWN = 1500;  // 触发后冷却时间(ms)

// ---------------- 运行变量 ----------------
float currentAngle = REST_ANGLE;  // 当前实际角度
unsigned long lastTrigger = 0;    // 上次触发时刻

/* ============================================================
   灯控：统一按 LED_ACTIVE_LOW 处理极性
   ============================================================ */
void ledOn()  { digitalWrite(LED_PIN, LED_ACTIVE_LOW ? LOW  : HIGH); }
void ledOff() { digitalWrite(LED_PIN, LED_ACTIVE_LOW ? HIGH : LOW);  }

/* ============================================================
   工具函数：微秒 → LEDC 占空比（按实际分辨率换算，不再写死 65535）
   ============================================================ */
uint32_t usToDuty(uint32_t us) {
  if (us > PWM_PERIOD_US) us = PWM_PERIOD_US;
  return (uint32_t)((uint64_t)us * PWM_DUTY_MAX / PWM_PERIOD_US);
}

/* ============================================================
   舵机初始化（自动适配 ESP32 核心 2.x / 3.x）
   返回 false 表示 LEDC 配置失败，串口会打印提示
   ============================================================ */
bool servoInit() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  // 核心 3.x 新 API：通道由核心自动分配，分辨率上限 14
  return ledcAttach(SERVO_PIN, PWM_FREQ, PWM_RES);
#else
  // 核心 2.x 旧 API：先配通道再挂引脚
  ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_RES);
  ledcAttachPin(SERVO_PIN, PWM_CHANNEL);
  return true;
#endif
}

/* ============================================================
   舵机转到指定角度（0~180）
   ============================================================ */
void servoWrite(float angle) {
  if (angle < SERVO_MIN_ANGLE) angle = SERVO_MIN_ANGLE;
  if (angle > SERVO_MAX_ANGLE) angle = SERVO_MAX_ANGLE;

  // 角度线性映射到脉宽 500~2500us
  uint32_t us = (uint32_t)(SERVO_MIN_US +
                (angle - SERVO_MIN_ANGLE) *
                (SERVO_MAX_US - SERVO_MIN_US) /
                (SERVO_MAX_ANGLE - SERVO_MIN_ANGLE));

  // ★ 3.x 传引脚号，2.x 传通道号，两者不能混用
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(SERVO_PIN, usToDuty(us));
#else
  ledcWrite(PWM_CHANNEL, usToDuty(us));
#endif

  currentAngle = angle;
}

/* ============================================================
   平滑转动（从当前角度慢慢转到目标角度）
   ============================================================ */
void servoMoveTo(float target, int stepDelay = 15) {
  float from = currentAngle;
  float to   = target;
  int   steps = abs((int)(to - from));
  if (steps == 0) return;

  float dir = (to > from) ? 1.0 : -1.0;
  for (int i = 0; i <= steps; i++) {
    servoWrite(from + dir * i);
    delay(stepDelay);
  }
}

/* ============================================================
   "胆小"抖动动作：受惊后小幅快速颤抖几下
   ============================================================ */
void shyShake() {
  float base = currentAngle;

  for (int t = 0; t < SHAKE_TIMES; t++) {
    // 向右抖
    for (int a = 0; a <= SHAKE_ANGLE; a += 2) {
      servoWrite(base + a);
      delay(SHAKE_DELAY);
    }
    // 向左抖（越过中点）
    for (int a = SHAKE_ANGLE; a >= -SHAKE_ANGLE; a -= 2) {
      servoWrite(base + a);
      delay(SHAKE_DELAY);
    }
    // 回到中点
    for (int a = -SHAKE_ANGLE; a <= 0; a += 2) {
      servoWrite(base + a);
      delay(SHAKE_DELAY);
    }
  }

  servoWrite(base);   // 复位
}

/* ============================================================
   灯效：受惊时灯光闪烁
   ============================================================ */
void ledFlicker(int times = 3) {
  for (int i = 0; i < times; i++) {
    ledOn();
    delay(80);
    ledOff();
    delay(80);
  }
}

/* ============================================================
   初始化
   ============================================================ */
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n[ShyLamp] 胆小台灯启动中... (ESP32-C3 SuperMini)");

#if defined(ESP_ARDUINO_VERSION_MAJOR)
  Serial.printf("[ShyLamp] arduino-esp32 核心 %d.%d.%d\n",
                ESP_ARDUINO_VERSION_MAJOR,
                ESP_ARDUINO_VERSION_MINOR,
                ESP_ARDUINO_VERSION_PATCH);
#endif

  // 引脚模式
  pinMode(TRIGGER_PIN, INPUT_PULLUP);  // 触发输入，内部上拉
  pinMode(LED_PIN, OUTPUT);
  ledOff();                            // 默认灭

  Serial.printf("[ShyLamp] 引脚 SERVO=GPIO%d TRIGGER=GPIO%d LED=GPIO%d PWM=%dHz/%dbit\n",
                SERVO_PIN, TRIGGER_PIN, LED_PIN, PWM_FREQ, PWM_RES);

  // 舵机初始化并归位
  if (!servoInit()) {
    Serial.println("[ShyLamp] !! LEDC 初始化失败，检查 PWM_RES 是否超过 14、引脚是否可用");
    // 灯快闪报错，便于无串口时也能看出问题
    for (int i = 0; i < 10; i++) { ledOn(); delay(60); ledOff(); delay(60); }
  }

  servoWrite(REST_ANGLE);
  delay(500);

  Serial.println("[ShyLamp] 就绪，等待触发...");
}

/* ============================================================
   主循环
   ============================================================ */
void loop() {
  // 检测触发信号（低电平有效）
  if (digitalRead(TRIGGER_PIN) == LOW) {
    unsigned long now = millis();

    // 冷却时间保护，避免连触
    if (now - lastTrigger > COOL_DOWN) {
      lastTrigger = now;

      Serial.println("[ShyLamp] 受惊！开始抖动");

      ledFlicker(3);   // 灯光闪烁
      shyShake();      // 舵机抖动

      // 抖完缩回安全位置
      servoMoveTo(REST_ANGLE, 20);

      Serial.println("[ShyLamp] 恢复平静");
    }
  }

  delay(20);   // 消抖 + 让出 CPU
}
