/*
 * ============================================================
 *  SpinLab.ino  —  桌面匀胶机（旋涂演示台）  v2
 *  从代码到实物 · 2026 秋期末 Hackathon · B2713 集成电路
 * ------------------------------------------------------------
 *  板子 : ESP32-C3 MINI + 扩展板
 *  供电 : 一根 USB 线（5V），不用电烙铁
 *  依赖 : U8g2（只要这一个库）
 * ------------------------------------------------------------
 *  v2 改了三处：
 *   1) 蜂鸣器不再用 tone()，改成方波——Arduino-ESP32 2.x 没有 tone()
 *   2) 电机 PWM 同时兼容 core 2.x 与 3.x 的 LEDC 写法
 *   3) 加软启动：转速斜坡上升，避免启动瞬间把 ESP32 拖复位
 * ============================================================
 */

#include <Wire.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <WebServer.h>

/* ---------------- 引脚：照着接线表插 ---------------- */
const int PIN_SDA   = 8;    // OLED SDA
const int PIN_SCL   = 9;    // OLED SCL
const int PIN_MOTOR = 3;    // 驱动模块的 PWM / IN1 脚
const int PIN_DIR   = 4;    // 驱动模块的方向脚（固定低电平）
const int PIN_TACH  = 5;    // 光电开关 OUT
const int PIN_LID   = 6;    // 盖子微动开关
const int PIN_BTN   = 7;    // 按键
const int PIN_BUZZ  = 10;   // 蜂鸣器

/* ---------------- 参数 ---------------- */
const int   SPEED_LEVELS[3] = { 350, 600, 900 };  // 三档"名义"转速，仅用于显示
const int   DUTY_LEVELS[3]  = { 380, 640, 1023 }; // 三档实际占空比（0-1023）
const int   SPIN_SECONDS    = 15;                 // 每档转多久
const int   PWM_MAX         = 1023;

/* ---------------- LEDC 兼容层 ----------------
 * core 3.x: ledcAttach(pin, freq, res) + ledcWrite(pin, duty)
 * core 2.x: ledcSetup(ch, freq, res) + ledcAttachPin(pin, ch) + ledcWrite(ch, duty)
 * 若编译报错，就是版本不匹配，看这里。
 */
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #define MOTOR_INIT()      ledcAttach(PIN_MOTOR, 5000, 10)
  #define MOTOR_WRITE(d)    ledcWrite(PIN_MOTOR, (d))
#else
  #define MOTOR_CH 0
  #define MOTOR_INIT()      do { ledcSetup(MOTOR_CH, 5000, 10); ledcAttachPin(PIN_MOTOR, MOTOR_CH); } while (0)
  #define MOTOR_WRITE(d)    ledcWrite(MOTOR_CH, (d))
#endif

/* ---------------- 状态 ---------------- */
enum State { IDLE, SPIN, DONE, STOPPED };
State state = IDLE;
int   level = 0;
int   nowRpm = 0;
int   currentDuty = 0;              // 软启动用：当前实际占空比
unsigned long tStart = 0, tLastTach = 0, tLastPage = 0;
volatile unsigned long g_lastEdge = 0;   // 上一位挡片经过的时刻(us)
volatile unsigned long g_period   = 0;   // 两次经过的间隔(us)
bool  lidClosed = true;

U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
WebServer server(80);

void IRAM_ATTR onPulse() {
  unsigned long t = micros();
  unsigned long dt = t - g_lastEdge;
  /* 1 圈 1 个脉冲；滤掉抖动和超长间隔 */
  if (g_lastEdge != 0 && dt > 1000UL && dt < 1000000UL) g_period = dt;
  g_lastEdge = t;
}

/* 蜂鸣器：用方波，不依赖 tone()，2.x / 3.x 都能用 */
void beep(int ms, int freq) {
  unsigned long end = millis() + ms;
  unsigned long half = 500000UL / (unsigned long)freq;   // 半周期(us)
  while (millis() < end) {
    digitalWrite(PIN_BUZZ, HIGH); delayMicroseconds(half);
    digitalWrite(PIN_BUZZ, LOW);  delayMicroseconds(half);
  }
}

void motorStop() {
  currentDuty = 0;
  MOTOR_WRITE(0);
  digitalWrite(PIN_DIR, LOW);
}

/* 软启动：每 10ms 往目标占空比靠 40，约 250ms 爬到位，避免冲击电流把 ESP32 拖复位 */
void motorRampTo(int target) {
  static unsigned long tRamp = 0;
  unsigned long now = millis();
  if (now - tRamp >= 10) {
    tRamp = now;
    if (currentDuty < target)      currentDuty += 40;
    else if (currentDuty > target) currentDuty -= 40;
    if (currentDuty < 0)    currentDuty = 0;
    if (currentDuty > 1023) currentDuty = 1023;
    digitalWrite(PIN_DIR, LOW);
    MOTOR_WRITE(currentDuty);
  }
}

/* ------------------------------------------------------------
 *  网页
 * ------------------------------------------------------------ */
const char PAGE[] PROGMEM = R"HTML(
<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SpinLab</title>
<style>
 body{margin:0;background:#F7F5F1;color:#2C3431;font-family:system-ui,'Microsoft YaHei',sans-serif}
 .w{max-width:520px;margin:0 auto;padding:28px}
 h1{font-size:20px;margin:0 0 4px}
 .s{color:#8C9390;font-size:13px;margin-bottom:20px}
 .big{background:#fff;border:1px solid #E2DCD2;border-radius:14px;padding:24px;text-align:center}
 .n{font-size:64px;font-weight:700;color:#B05C38;line-height:1}
 .l{font-size:13px;color:#8C9390;margin-top:6px}
 .r{display:flex;gap:12px;margin-top:12px}
 .r div{flex:1;background:#fff;border:1px solid #E2DCD2;border-radius:10px;padding:12px;text-align:center;font-size:13px}
</style></head><body><div class="w">
<h1>SpinLab 匀胶机</h1><div class="s" id="s">连接中…</div>
<div class="big"><div class="n" id="n">0</div><div class="l">当前转速 rpm</div></div>
<div class="r"><div>档位 <b id="lv">-</b></div><div>剩余 <b id="t">-</b> s</div></div>
<script>
async function poll(){
  try{
    const j = await (await fetch('/data.json')).json();
    document.getElementById('n').textContent = j.rpm;
    document.getElementById('lv').textContent = j.level;
    document.getElementById('t').textContent = j.left;
    document.getElementById('s').textContent = '状态 ' + j.state + (j.lid ? ' ｜ 盖已合' : ' ｜ 盖未合');
  }catch(e){}
}
setInterval(poll,300);poll();
</script></div></body></html>
)HTML";

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_TACH, INPUT_PULLUP);
  pinMode(PIN_LID, INPUT_PULLUP);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_BUZZ, OUTPUT);

  MOTOR_INIT();
  motorStop();

  attachInterrupt(digitalPinToInterrupt(PIN_TACH), onPulse, FALLING);

  Wire.begin(PIN_SDA, PIN_SCL);
  oled.begin();
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);
  oled.drawStr(0, 20, "SpinLab ready");
  oled.sendBuffer();

  WiFi.mode(WIFI_AP);
  WiFi.softAP("SpinLab", "spinlab1");
  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/data.json", []() {
    char buf[128];
    int left = 0;
    if (state == SPIN) {
      int passed = (millis() - tStart) / 1000;
      left = SPIN_SECONDS - passed;
      if (left < 0) left = 0;
    }
    snprintf(buf, sizeof(buf),
             "{\"rpm\":%d,\"level\":%d,\"left\":%d,\"state\":\"%s\",\"lid\":%s}",
             nowRpm, level + 1, left,
             state == IDLE ? "IDLE" : state == SPIN ? "SPIN" :
             state == DONE ? "DONE" : "STOPPED",
             lidClosed ? "true" : "false");
    server.send(200, "application/json", buf);
  });
  server.begin();

  beep(100, 2000);
  Serial.println("# SpinLab ready");
}

void loop() {
  server.handleClient();
  unsigned long now = millis();

  /* --- 转速：按脉冲周期算，比数窗口稳 --- */
  if (now - tLastTach >= 100) {
    unsigned long p, last;
    noInterrupts();
    p = g_period;
    last = g_lastEdge;
    interrupts();
    if (last == 0 || micros() - last > 1000000UL) nowRpm = 0;  /* 1 s 没脉冲 = 停 */
    else if (p > 0) nowRpm = (int)(60000000UL / p);            /* 1 圈 1 脉冲 */
    tLastTach = now;
  }

  /* --- 盖子打开：立刻停 --- */
  lidClosed = (digitalRead(PIN_LID) == LOW);
  if (!lidClosed && state == SPIN) {
    motorStop();
    state = STOPPED;
    beep(500, 900);
  }

  /* --- 按键：短按开始/停止，长按换档 --- */
  static unsigned long tPress = 0;
  static bool wasDown = false;
  bool down = (digitalRead(PIN_BTN) == LOW);
  if (down && !wasDown) { tPress = now; wasDown = true; }
  if (!down && wasDown) {
    unsigned long held = now - tPress;
    wasDown = false;
    if (state == SPIN) {
      motorStop(); state = IDLE; beep(80, 1200);
    } else if (held > 800) {
      level = (level + 1) % 3;
      beep(60, 2600);
    } else {
      if (!lidClosed) { beep(200, 700); }   /* 盖没合不给转 */
      else { state = SPIN; tStart = now; beep(120, 2000); }
    }
  }

  /* --- 状态机 --- */
  switch (state) {
    case SPIN: {
      motorRampTo(DUTY_LEVELS[level]);
      if ((now - tStart) / 1000 >= SPIN_SECONDS) {
        motorStop();
        state = DONE;
        beep(300, 1600);
      }
      break;
    }
    default:
      motorStop();
      break;
  }

  /* --- 屏幕 --- */
  if (now - tLastPage >= 200) {
    tLastPage = now;
    char b[20];
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x12_tf);
    oled.drawStr(0, 10, state == SPIN ? "SPINNING" :
                          state == DONE ? "FINISH"   :
                          state == STOPPED ? "STOPPED" : "READY");
    oled.setFont(u8g2_font_logisoso24_tn);
    snprintf(b, sizeof(b), "%d", nowRpm);
    oled.drawStr(0, 46, b);
    oled.setFont(u8g2_font_6x12_tf);
    oled.drawStr(78, 44, "rpm");
    snprintf(b, sizeof(b), "LV%d  %ds", level + 1,
             state == SPIN ? (int)(SPIN_SECONDS - (now - tStart) / 1000) : 0);
    oled.drawStr(0, 62, b);
    oled.sendBuffer();
  }
}
