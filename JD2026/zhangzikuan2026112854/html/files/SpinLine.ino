/*
 * ============================================================
 *  SpinLine.ino — 三工位涂层工艺线
 *  ① 旋涂 → ② 烘烤 → ③ 紫外固化
 *  从代码到实物 · 2026 秋期末 Hackathon · B2713 集成电路
 * ------------------------------------------------------------
 *  板子 : ESP32-C3 MINI + 扩展板
 *  供电 : 一根 USB 线（5V），不用电烙铁
 *  依赖 : U8g2、OneWire、DallasTemperature
 * ------------------------------------------------------------
 *  一个按键走完全程：
 *    待机 →(按) 旋涂15s →(按) 烘烤→90℃保持5min →(按) 紫外60s → 完成
 *  旋涂的时候热板已经在预热，等你把片子移过去时温度基本到位。
 * ============================================================
 */

#include <Wire.h>
#include <U8g2lib.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFi.h>
#include <WebServer.h>

/* ---------------- 引脚 ---------------- */
const int PIN_SDA   = 8;
const int PIN_SCL   = 9;
const int PIN_MOTOR = 3;    // 驱动 PWM
const int PIN_DIR   = 4;    // 驱动方向（固定低）
const int PIN_TACH  = 5;    // 光电测速
const int PIN_LID   = 6;    // 旋涂罩微动开关
const int PIN_BTN   = 7;    // 按键（开/下一步）
const int PIN_BUZZ  = 10;   // 蜂鸣器
const int PIN_HEAT  = 20;   // 加热继电器
const int PIN_UV    = 21;   // 紫外继电器
const int PIN_DS    = 1;    // DS18B20

/* ---------------- 工艺参数 ---------------- */
const int   SPIN_SECONDS  = 15;
const int   BAKE_TEMP_C   = 90;     // 烘烤目标温度
const int   BAKE_SECONDS  = 300;    // 保持时间（演示用 5 分钟）
const int   UV_SECONDS    = 60;
const int   DUTY_LEVELS[3] = { 380, 640, 1023 };
const int   WINDOW_MS     = 2000;   // 继电器时间比例周期
const int   TEMP_MAX_C    = 110;    // 超温保护

/* ---------------- 分阶段开关 ----------------
 * P0 旋涂（必做）:  两个都 0
 * P1 加烘烤:        只把 STATION_BAKE 改 1（需加热垫/DS18B20 已接好）
 * P2 再加紫外:      STATION_BAKE 和 STATION_UV 都 1
 */
#define STATION_BAKE 0
#define STATION_UV   0

/* ---------------- LEDC 兼容 ---------------- */
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #define MOTOR_INIT()    ledcAttach(PIN_MOTOR, 5000, 10)
  #define MOTOR_WRITE(d)  ledcWrite(PIN_MOTOR, (d))
#else
  #define MOTOR_CH 0
  #define MOTOR_INIT()    do { ledcSetup(MOTOR_CH, 5000, 10); ledcAttachPin(PIN_MOTOR, MOTOR_CH); } while (0)
  #define MOTOR_WRITE(d)  ledcWrite(MOTOR_CH, (d))
#endif

/* ---------------- 状态 ---------------- */
enum State { IDLE, SPIN, WAIT_BAKE, BAKE, WAIT_UV, UV, DONE };
State state = IDLE;
const char* stateName(State s) {
  switch (s) {
    case IDLE: return "IDLE";
    case SPIN: return "SPIN";
    case WAIT_BAKE: return "WAIT_B";
    case BAKE: return "BAKE";
    case WAIT_UV: return "WAIT_U";
    case UV: return "UV";
    case DONE: return "DONE";
  }
  return "?";
}
const char* stepHint(State s) {
  switch (s) {
    case IDLE: return "按一下开始";
    case SPIN: return "1 旋涂中";
    case WAIT_BAKE: return "移到2 按一下";
    case BAKE: return "2 烘烤中";
    case WAIT_UV: return "移到3 按一下";
    case UV: return "3 紫外中";
    case DONE: return "完成 取下";
  }
  return "";
}

unsigned long tStart = 0, tLastTach = 0, tLastOled = 0, tLastPid = 0, tCsv = 0;
unsigned long tReachedTemp = 0;
int  nowRpm = 0, currentDuty = 0, dutyPct = 0;
long spinner = 0;                 // 0-1023
float tempC = 25.0, integ = 0.0;
const float KP = 2.4, KI = 0.035;
bool lidClosed = true;
bool level = 0;                   // 不用档位，保留变量名避免大改
volatile unsigned long g_lastEdge = 0;   // 上一位挡片经过的时刻(us)
volatile unsigned long g_period   = 0;   // 两次经过的间隔(us)

OneWire oneWire(PIN_DS);
DallasTemperature ds(&oneWire);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
WebServer server(80);

void IRAM_ATTR onPulse() {
  unsigned long t = micros();
  unsigned long dt = t - g_lastEdge;
  if (g_lastEdge != 0 && dt > 1000UL && dt < 1000000UL) g_period = dt;
  g_lastEdge = t;
}

void beep(int ms, int freq) {
  unsigned long end = millis() + ms;
  unsigned long half = 500000UL / (unsigned long)freq;
  while (millis() < end) {
    digitalWrite(PIN_BUZZ, HIGH); delayMicroseconds(half);
    digitalWrite(PIN_BUZZ, LOW);  delayMicroseconds(half);
  }
}

inline void relay(int pin, bool on) { digitalWrite(pin, on ? HIGH : LOW); }

void motorStop() { currentDuty = 0; MOTOR_WRITE(0); digitalWrite(PIN_DIR, LOW); }

void motorRampTo(int target) {
  static unsigned long tR = 0;
  unsigned long now = millis();
  if (now - tR >= 10) {
    tR = now;
    if (currentDuty < target) currentDuty += 40;
    if (currentDuty > 1023) currentDuty = 1023;
    digitalWrite(PIN_DIR, LOW);
    MOTOR_WRITE(currentDuty);
  }
}

/* 加热：时间比例控制，只有 BAKE 阶段真正通电 */
void heaterService() {
#if STATION_BAKE
  static unsigned long tW = 0;
  bool active = (state == SPIN || state == WAIT_BAKE || state == BAKE);
  if (!active || tempC >= TEMP_MAX_C) { relay(PIN_HEAT, false); return; }
  unsigned long now = millis();
  if (now - tW > WINDOW_MS) tW = now;
  unsigned long phase = (now - tW);
  relay(PIN_HEAT, (phase * 100.0f / WINDOW_MS) < dutyPct);
#endif
}

float pidStep(float set, float pv, float dt) {
  if (dt <= 0) return dutyPct;
  float err = set - pv;
  integ += err * dt;
  if (integ > 120) integ = 120;
  if (integ < -40)  integ = -40;
  float out = KP * err + KI * integ;
  if (out > 100) out = 100;
  if (out < 0)   out = 0;
  if ((out >= 100 && err > 0) || (out <= 0 && err < 0)) integ -= err * dt;
  return out;
}

void allOff() {
  motorStop();
  relay(PIN_HEAT, false);
  relay(PIN_UV, false);
  dutyPct = 0; integ = 0; tReachedTemp = 0;
}

void enterState(State s) {
  state = s;
  tStart = millis();
  if (s == SPIN)  { beep(120, 2000); }
  if (s == WAIT_BAKE) { beep(250, 1500); }
  if (s == BAKE)  { tReachedTemp = 0; beep(120, 1800); }
  if (s == WAIT_UV)   { beep(250, 1500); }
  if (s == UV)    { relay(PIN_UV, true); beep(120, 2200); }
  if (s == DONE)  { allOff(); beep(400, 2400); }
  if (s == IDLE)  { allOff(); }
}

/* ------------------------------------------------------------ 网页 */
const char PAGE[] PROGMEM = R"HTML(
<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SpinLine</title>
<style>
 body{margin:0;background:#F7F5F1;color:#2C3431;font-family:system-ui,'Microsoft YaHei',sans-serif}
 .w{max-width:540px;margin:0 auto;padding:26px}
 h1{font-size:20px;margin:0 0 4px}
 .s{color:#8C9390;font-size:13px;margin-bottom:18px}
 .row{display:flex;gap:10px}
 .c{flex:1;background:#fff;border:1px solid #E2DCD2;border-radius:12px;padding:16px;text-align:center}
 .n{font-size:38px;font-weight:700;color:#B05C38;line-height:1.1}
 .l{font-size:12px;color:#8C9390;margin-top:4px}
 .hint{margin-top:14px;background:#FAF1EC;border-left:3px solid #D0805C;padding:12px 14px;border-radius:0 8px 8px 0;font-size:14px}
</style></head><body><div class="w">
<h1>SpinLine 涂层工艺线</h1><div class="s" id="s">连接中…</div>
<div class="row">
  <div class="c"><div class="n" id="rpm">0</div><div class="l">转速 rpm</div></div>
  <div class="c"><div class="n" id="tmp">--</div><div class="l">热板 ℃</div></div>
  <div class="c"><div class="n" id="left">--</div><div class="l">剩余 s</div></div>
</div>
<div class="hint" id="h"></div>
<script>
async function poll(){
  try{
    const j = await (await fetch('/data.json')).json();
    rpm.textContent=j.rpm; tmp.textContent=j.temp.toFixed(0); left.textContent=j.left;
    s.textContent='状态 '+j.state+'  |  罩子'+(j.lid?'已合':'未合');
    h.textContent=j.hint;
  }catch(e){}
}
setInterval(poll,300);poll();
</script></div></body></html>
)HTML";

int leftSeconds() {
  long el = (millis() - tStart) / 1000;
  if (state == SPIN) return max(0, (long)SPIN_SECONDS - el);
  if (state == BAKE) {
    if (tReachedTemp == 0) return -1;                    // 还在升温
    return max(0, (long)BAKE_SECONDS - (long)((millis() - tReachedTemp) / 1000));
  }
  if (state == UV) return max(0, (long)UV_SECONDS - el);
  return 0;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_LID, INPUT_PULLUP);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_BUZZ, OUTPUT);
  pinMode(PIN_TACH, INPUT_PULLUP);
  pinMode(PIN_HEAT, OUTPUT);
  pinMode(PIN_UV, OUTPUT);

  allOff();
  relay(PIN_HEAT, false);
  relay(PIN_UV, false);

  MOTOR_INIT();
  attachInterrupt(digitalPinToInterrupt(PIN_TACH), onPulse, FALLING);

#if STATION_BAKE
  ds.begin();
#endif

  Wire.begin(PIN_SDA, PIN_SCL);
  oled.begin();
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);
  oled.drawStr(0, 20, "SpinLine ready");
  oled.sendBuffer();

  WiFi.mode(WIFI_AP);
  WiFi.softAP("SpinLine", "spinline1");
  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/data.json", []() {
    char b[200];
    snprintf(b, sizeof(b),
      "{\"rpm\":%d,\"temp\":%.1f,\"left\":%d,\"state\":\"%s\",\"lid\":%s,\"hint\":\"%s\"}",
      nowRpm, tempC, leftSeconds(), stateName(state),
      lidClosed ? "true" : "false", stepHint(state));
    server.send(200, "application/json", b);
  });
  server.begin();
  beep(100, 2000);
  Serial.println("# SpinLine ready  (CSV: t_ms,state,rpm,temp,duty)");
}

void loop() {
  server.handleClient();
  unsigned long now = millis();

  /* 测速：按脉冲周期算 */
  if (now - tLastTach >= 100) {
    unsigned long p, last;
    noInterrupts();
    p = g_period;
    last = g_lastEdge;
    interrupts();
    if (last == 0 || micros() - last > 1000000UL) nowRpm = 0;
    else if (p > 0) nowRpm = (int)(60000000UL / p);
    tLastTach = now;
  }

  /* 温度（没接 DS18B20 时不读，避免阻塞循环） */
#if STATION_BAKE
  static unsigned long tDs = 0;
  if (now - tDs >= 400) {
    tDs = now;
    ds.requestTemperatures();
    float t = ds.getTempCByIndex(0);
    if (t > -20 && t < 125) tempC = t;
  }
#endif

  /* 罩子 */
  lidClosed = (digitalRead(PIN_LID) == LOW);
  if (!lidClosed && state == SPIN) { motorStop(); }
#if STATION_UV
  if (!lidClosed && state == UV) { relay(PIN_UV, false); enterState(IDLE); }
#endif

  /* 按键 */
  static unsigned long tPress = 0;
  static bool wasDown = false;
  bool down = (digitalRead(PIN_BTN) == LOW);
  if (down && !wasDown) { tPress = now; wasDown = true; }
  if (!down && wasDown) {
    unsigned long held = now - tPress;
    wasDown = false;
    if (state == IDLE) {
      if (lidClosed) enterState(SPIN); else beep(200, 700);
    } else if (state == WAIT_BAKE) {
      enterState(BAKE);
    } else if (state == WAIT_UV) {
      enterState(UV);
    } else if (state == DONE) {
      enterState(IDLE);
    } else {
      /* 流程中：短按暂停回到待机，长按也回待机 */
      enterState(IDLE);
    }
  }

  /* 状态机 */
  switch (state) {
    case SPIN: {
      motorRampTo(DUTY_LEVELS[1]);
      if ((now - tStart) / 1000 >= SPIN_SECONDS) {
        motorStop();
#if STATION_BAKE
        enterState(WAIT_BAKE);
#elif STATION_UV
        enterState(WAIT_UV);
#else
        enterState(DONE);
#endif
      }
      break;
    }
    case BAKE: {
      motorStop();
      if (tReachedTemp == 0 && tempC >= BAKE_TEMP_C - 2) {
        tReachedTemp = now;
        beep(180, 2000);
      }
      if (tReachedTemp > 0 && (now - tReachedTemp) / 1000 >= BAKE_SECONDS) {
        enterState(WAIT_UV);
      }
      break;
    }
    case UV: {
      motorStop();
      relay(PIN_UV, true);
      if ((now - tStart) / 1000 >= UV_SECONDS) enterState(DONE);
      break;
    }
    default:
      motorStop();
      relay(PIN_UV, false);
      break;
  }

  /* PID（旋涂/等待/烘烤都保持热板温度） */
#if STATION_BAKE
  if (state == SPIN || state == WAIT_BAKE || state == BAKE) {
    if (now - tLastPid >= 200) {
      float dt = (now - tLastPid) / 1000.0f;
      dutyPct = pidStep(BAKE_TEMP_C, tempC, dt);
      tLastPid = now;
    }
  } else {
    dutyPct = 0; integ = 0; tLastPid = now;
  }
#else
  dutyPct = 0; integ = 0; tLastPid = now;
#endif
  heaterService();

  /* 屏幕 */
  if (now - tLastOled >= 200) {
    tLastOled = now;
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x12_tf);
    oled.drawStr(0, 10, stepHint(state));
    oled.setFont(u8g2_font_logisoso20_tn);
    char b[16];
    if (state == BAKE) { snprintf(b, sizeof(b), "%d", (int)tempC); oled.drawStr(0, 40, b); }
    else              { snprintf(b, sizeof(b), "%d", nowRpm); oled.drawStr(0, 40, b); }
    oled.setFont(u8g2_font_6x12_tf);
    oled.drawStr(66, 30, (state == BAKE) ? "C" : "rpm");
    int lf = leftSeconds();
    snprintf(b, sizeof(b), "T %.0fC  %s", tempC, lf < 0 ? "升温" : "");
    oled.drawStr(0, 54, b);
    if (lf >= 0) { snprintf(b, sizeof(b), "%ds", lf); oled.drawStr(90, 54, b); }
    oled.sendBuffer();
  }

  /* CSV */
  if (now - tCsv >= 500) {
    tCsv = now;
    Serial.printf("%lu,%s,%d,%.1f,%.1f\n", (unsigned long)now, stateName(state), nowRpm, tempC, dutyPct);
  }
}
