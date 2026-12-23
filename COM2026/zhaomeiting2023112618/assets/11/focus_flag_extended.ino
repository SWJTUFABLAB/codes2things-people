/*
 * 期末项目：专注旗帜（扩展版 · 小智陪学）
 * 开发板：LOLIN S2 Mini (ESP32-S2)
 *
 * 本文件是【新增文件】，不覆盖原来的 pomodoro_flag.ino。
 * 放在独立文件夹里，请用 Arduino IDE 打开本文件夹后再烧录
 * （同文件夹里不要放第二个 .ino，否则会合并编译报 redefinition）。
 *
 * 在原版 9 功能基础上新增：
 *  10. 称重传感器（HX711）：判断手机在不在桌上。
 *  11. 有源蜂鸣器（GPIO13）：仅【专注中】手机被拿走才"嘀—嘀—"提醒；
 *      待机/休息/完成状态下拿走不响。
 *  12. OLED 表情屏（GPIO8/9，仅显示小智表情）：待机微笑 / 专注认真 /
 *      休息放松 / 完成庆祝 / 手机被拿走惊讶。倒计时和完成次数仍在网页。
 *  13. 两个按摩舵机（GPIO10 / GPIO14）：网页"按摩"按钮手动开关，来回摆动揉捏。
 *
 * 引脚（与《接线指南.html》第六章一致）：
 *   原有：光敏 GP1、声音 AO GP2、立旗舵机 GP5、按键 GP7、红LED GP11、蓝LED GP12
 *   新增：HX711 DT GP4 / SCK GP6、OLED SDA GP8 / SCL GP9、
 *         按摩舵机1 GP10、蜂鸣器 GP13、按摩舵机2 GP14
 *   所有舵机（GP5/GP10/GP14）的 GND 都接第一块面包板的 − 轨（共地）。
 *
 * 需要安装的库（库管理器搜索）：
 *   - bogde/HX711          （称重传感器）
 *   - Adafruit GFX Library （OLED 图形库）
 *   - Adafruit SSD1306     （OLED 驱动）
 *   WiFi / WebServer 是 esp32 core 自带；舵机继续用内置 LEDC，不装 ESP32Servo。
 *
 * ★ 烧录前先改下面的 WIFI_SSID / WIFI_PASS（必须 2.4G，可用手机热点）。
 * ★ 称重校准：上电后【先不要放手机】，板子会自动归零(tare)；之后把手机放上去，
 *   串口看 Weight 值。把 PHONE_MIN 设成比"空放"读数略高、比"放了手机"读数低的值。
 *   若一放手机就判在位、拿走就响，说明阈值合适；一直判拿走就调小 PHONE_MIN。
 */

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <HX711.h>

// ===== 改成你自己的 WiFi =====
const char *WIFI_SSID = "Ari";
const char *WIFI_PASS = "147258369";

// ===== 引脚 =====
#define PIN_LDR       1
#define PIN_SOUND     2   // 声音模块 AO（ADC1_CH2，WiFi 开着也能读）
#define PIN_HX711_DT  4
#define PIN_SERVO     5   // 立旗舵机
#define PIN_HX711_SCK 6
#define PIN_BUTTON    7
#define PIN_OLED_SDA  8
#define PIN_OLED_SCL  9
#define PIN_MASSAGE1  10  // 按摩舵机 1
#define PIN_LED_R     11
#define PIN_LED_B     12
#define PIN_BUZZER    13  // 有源蜂鸣器：高电平响
#define PIN_MASSAGE2  14  // 按摩舵机 2

// ===== 舵机 / LED 参数 =====
const int FLAG_DOWN = 0;
const int FLAG_UP   = 90;
#define SERVO_FREQ  50
#define SERVO_RES   12
#define DUTY_DOWN   102   // 0°  (500us)
#define DUTY_UP     307   // 90° (1500us)

const unsigned long HOUR_MS = 60UL * 60UL * 1000UL;
const unsigned long DEFAULT_WORK_MS  = 25UL * 60UL * 1000UL;
const unsigned long DEFAULT_BREAK_MS = 10UL * 60UL * 1000UL;
const unsigned long DONE_FLASH_MS    = 10UL * 1000UL;
const int LIGHT_DARK = 800;   // 12 位 ADC，低于此值视为光线不足

// ===== 声音检测（沿用项目3实物验证过的读法）=====
const int SOUND_N = 40;          // 采样点数（每点 delay(1)，约 40ms 窗口）
const int SOUND_ON = 400;       // 超过判"吵"，按实测调整
const int SOUND_OFF = 400;      // 降到以下才可能恢复安静
const unsigned long SOUND_HOLD_MS = 1200;
int soundPeak = 0;
int soundSmooth = 0;
bool noisy = false;
unsigned long lastLoudMs = 0;

// ===== 称重 / 手机在位检测 =====
// ★★ XFW-HX711 这块绿板的丝印顺序和通用模块【正好相反】。
//    从元件面看，上方 6 个孔从左到右是：B+  B-  A+  A-  E-  E+
//    所以传感器四根线必须这样接（不要按"E+ E- A- A+"从左边数！）：
//      红(E+) -> 第 6 孔（最右）      黑(E-) -> 第 5 孔
//      绿(A-) -> 第 4 孔              白(A+) -> 第 3 孔
//      第 1、2 孔（B+/B-）空着
//    如果按通用顺序插到最左边 4 个孔，就等于把激励接到了 B 通道、
//    A 通道悬空 —— 读数恒定，tare 后永远是 0，压重物也毫无变化。
//
// PHONE_MIN：判定"手机放上去了"的重量下限（HX711 get_units，scale=1 的原始单位）
// 空载 tare 后接近 0；手机（约150-200g）通常是几千到几万。按串口 Weight 调。
const long PHONE_MIN   = 3000;   // 调小=更容易判定手机在位
const float PHONE_DROP = 0.55;   // 掉到基准的 55% 以下判定"被拿走"
long phoneBase = 0;              // 记录到的"手机在位"基准重量
long curWeight = 0;              // 当前重量（取绝对值后，串口/网页可见）
long rawWeight = 0;              // 原始带符号读数（串口诊断用）
bool phonePresent = false;       // 手机是否在位
bool phoneEver = false;          // 本轮是否检测到过手机（避免开机空载乱响）

// ===== 蜂鸣器 =====
bool buzzerEnabled = true;
unsigned long lastBeepToggle = 0;
bool beepOn = false;

// ===== 按摩舵机：两个舵机【严格交替】揉捏 =====
// 一个循环 = 左按一下 + 停 + 右按一下 + 停，两边各按一次，完全对称。
const int MASSAGE_REST  = 60;   // 松开（中位）角度
const int MASSAGE_PRESS = 88;   // 按到底角度（servoAngle 上限 90，别超过）
const unsigned long MASSAGE_PRESS_MS = 350;  // 一次按压（下去+回来）用时
const unsigned long MASSAGE_GAP_MS   = 350;  // 两次之间的停顿
const unsigned long MASSAGE_HALF_MS  = MASSAGE_PRESS_MS + MASSAGE_GAP_MS;  // 半循环：一个舵机时段
const unsigned long MASSAGE_CYCLE_MS = MASSAGE_HALF_MS * 2;                // 整循环：左一次+右一次
bool massageOn = false;
unsigned long massageStartMs = 0;

enum Mode { IDLE, FOCUS, BREAK, DONE };
Mode mode = IDLE;

unsigned long workTotalMs  = DEFAULT_WORK_MS;
unsigned long workRemainMs = DEFAULT_WORK_MS;
unsigned long breakTotalMs = DEFAULT_BREAK_MS;
unsigned long breakRemainMs = DEFAULT_BREAK_MS;
unsigned long sinceBreakMs = 0;
unsigned long doneUntil = 0;
unsigned long lastTick = 0;
int finishedCount = 0;
int lightValue = 0;

// 演示模式：专注 10 秒 -> 休息 10 秒（保持不变）
bool demo = false;
const unsigned long DEMO_WORK_MS  = 10UL * 1000UL;
const unsigned long DEMO_BREAK_MS = 10UL * 1000UL;

WebServer server(80);
HX711 scale;
Adafruit_SSD1306 display(128, 64, &Wire, -1);   // -1 = 无 RESET 脚

// ================= 舵机底层 =================
void servoAngle(int pin, int deg) {
  if (deg < 0) deg = 0;
  if (deg > 90) deg = 90;
  int duty = DUTY_DOWN + (int)((deg / 90.0) * (DUTY_UP - DUTY_DOWN));
  ledcWrite(pin, duty);
}
void setFlag(bool up) {
  servoAngle(PIN_SERVO, up ? FLAG_UP : FLAG_DOWN);
}

// ================= 状态切换 =================
void startFocus() {
  if (workRemainMs == 0) workRemainMs = workTotalMs;
  mode = FOCUS;
  sinceBreakMs = 0;
  noisy = false;
  lastLoudMs = 0;
  lastTick = millis();
  // 每次开始专注都重新判定：本轮的"手机在位"从零开始记录，
  // 只有专注过程中确实放上过手机，拿走才会触发提醒。
  phoneEver = false;
  phonePresent = false;
  phoneBase = 0;
  beepOn = false;
  digitalWrite(PIN_BUZZER, LOW);
  setFlag(true);
  Serial.printf("开始专注，共 %lu 分钟\n", workTotalMs / 60000UL);
}

void startBreak() {
  mode = BREAK;
  breakRemainMs = breakTotalMs;
  lastTick = millis();
  setFlag(false);
  Serial.println("进入休息");
}

void finishFocus() {
  if (demo) {
    startBreak();   // 演示模式：专注结束立刻进入休息
    return;
  }
  mode = DONE;
  doneUntil = millis() + DONE_FLASH_MS;
  finishedCount++;
  setFlag(false);
  Serial.println("本次专注结束");
}

void endBreak() {
  sinceBreakMs = 0;
  if (demo && workRemainMs == 0) {
    workTotalMs = DEFAULT_WORK_MS;
    breakTotalMs = DEFAULT_BREAK_MS;
    demo = false;
    finishFocus();
    return;
  }
  if (workRemainMs > 0) {
    mode = FOCUS;
    lastTick = millis();
    setFlag(true);
    Serial.println("休息结束，继续专注");
  } else {
    finishFocus();
  }
}

void resetAll() {
  mode = IDLE;
  noisy = false;
  lastLoudMs = 0;
  phoneEver = false;
  phonePresent = false;
  phoneBase = 0;
  beepOn = false;
  digitalWrite(PIN_BUZZER, LOW);
  if (demo) {
    workTotalMs = DEFAULT_WORK_MS;
    breakTotalMs = DEFAULT_BREAK_MS;
    demo = false;
  }
  workRemainMs = workTotalMs;
  breakRemainMs = breakTotalMs;
  sinceBreakMs = 0;
  setFlag(false);
  Serial.println("已回到待机");
}

// ================= 时间推进 =================
void tick() {
  unsigned long now = millis();
  unsigned long dt = now - lastTick;
  lastTick = now;

  if (mode == FOCUS) {
    unsigned long step = min(dt, workRemainMs);
    workRemainMs -= step;
    sinceBreakMs += step;
    if (workRemainMs == 0) {
      finishFocus();
    } else if (workTotalMs > HOUR_MS && sinceBreakMs >= HOUR_MS) {
      startBreak();
    }
  } else if (mode == BREAK) {
    unsigned long step = min(dt, breakRemainMs);
    breakRemainMs -= step;
    if (breakRemainMs == 0) endBreak();
  } else if (mode == DONE) {
    if (now >= doneUntil) {
      mode = IDLE;
      workRemainMs = workTotalMs;
      setFlag(false);
    }
  }
}

// ================= 声音 =================
void updateSound() {
  int mn = 4095, mx = 0;
  for (int i = 0; i < SOUND_N; i++) {
    int v = analogRead(PIN_SOUND);
    if (v < mn) mn = v;
    if (v > mx) mx = v;
    delay(1);
  }
  soundPeak = mx - mn;
  if (soundSmooth == 0) soundSmooth = soundPeak;
  soundSmooth = (soundSmooth * 7 + soundPeak) / 8;

  if (soundPeak > SOUND_ON) {
    noisy = true;
    lastLoudMs = millis();
  } else if (noisy &&
             millis() - lastLoudMs > SOUND_HOLD_MS &&
             soundPeak < SOUND_OFF) {
    noisy = false;
  }
}

// ================= LED =================
void updateLeds() {
  unsigned long now = millis();
  switch (mode) {
    case IDLE:
      ledcWrite(PIN_LED_B, (now / 500) % 2 ? 40 : 0);
      ledcWrite(PIN_LED_R, 0);
      break;
    case FOCUS:
      if (noisy) {
        bool redOn = (now / 200) % 2;
        ledcWrite(PIN_LED_R, redOn ? 255 : 0);
        ledcWrite(PIN_LED_B, redOn ? 0 : 255);
      } else {
        ledcWrite(PIN_LED_R, 0);
        ledcWrite(PIN_LED_B, 255);
      }
      break;
    case BREAK: {
      float phase = (now % 2000) / 2000.0;
      int bright = (int)(255 * (0.5 - 0.5 * cos(phase * 2 * PI)));
      ledcWrite(PIN_LED_B, 0);
      ledcWrite(PIN_LED_R, bright);
      break;
    }
    case DONE:
      ledcWrite(PIN_LED_B, 0);
      ledcWrite(PIN_LED_R, (now / 200) % 2 ? 255 : 0);
      break;
  }
}

// ================= 称重：手机在不在 =================
void updateScale() {
  // 没新数据就直接返回：绝不能在 loop 里死等 HX711。
  // 原来用 get_units(5) 在 10Hz 下会阻塞约 500ms，把整个 loop 拖到 2Hz，
  // 按键、网页、OLED、按摩舵机全跟着卡。
  if (!scale.is_ready()) return;

  long raw = (long)scale.get_units(1);
  rawWeight = raw;
  // 传感器受力方向/线序可能让放上手机的读数为负，取绝对值后再判断，
  // 这样不管正负，"放上去"都是一个明显的重量值。
  long w = raw < 0 ? -raw : raw;
  curWeight = w;

  if (w > PHONE_MIN) {
    // 手机在位：记录/缓慢跟随基准
    if (w > phoneBase) phoneBase = w;
    else phoneBase = phoneBase * 0.99 + w * 0.01;
    phonePresent = true;
    phoneEver = true;
  } else if (phoneBase > PHONE_MIN && w < phoneBase * PHONE_DROP) {
    // 从基准大幅掉落 -> 手机被拿走
    phonePresent = false;
  }
  // 中间区间保持上一次状态（滞回，防抖）
}

// ================= 蜂鸣器：只有专注中手机被拿走才响 =================
void updateBuzzer() {
  // 只有 FOCUS（专注中）时才提醒；待机/休息/完成状态下手机拿走都不响
  bool needBeep = (mode == FOCUS) && phoneEver && !phonePresent && buzzerEnabled;
  if (needBeep) {
    if (millis() - lastBeepToggle >= 300) {
      lastBeepToggle = millis();
      beepOn = !beepOn;
      digitalWrite(PIN_BUZZER, beepOn ? HIGH : LOW);
    }
  } else if (beepOn) {
    beepOn = false;
    digitalWrite(PIN_BUZZER, LOW);
  }
}

// ================= 按摩舵机：严格交替（左一次、右一次） =================
// 整循环 1400ms 分四段，左右完全对称：
//   0~350ms   舵机1 按一下（REST→PRESS→REST），舵机2 松开不动
//   350~700ms 两个都松开（停顿）
//   700~1050ms 舵机2 按一下，舵机1 松开不动
//   1050~1400ms 两个都松开（停顿）
void updateMassage() {
  if (!massageOn) return;

  unsigned long t = (millis() - massageStartMs) % MASSAGE_CYCLE_MS;

  // 每次按压用 sin(0..PI)：从中位平滑压到底再回到中位，算"按一下"
  auto angleForPress = [](unsigned long local) -> int {
    float p = local / (float)MASSAGE_PRESS_MS;   // 0..1
    float s = sin(p * PI);                       // 0→1→0
    return MASSAGE_REST + (int)(s * (MASSAGE_PRESS - MASSAGE_REST));
  };

  int a1 = MASSAGE_REST, a2 = MASSAGE_REST;
  if (t < MASSAGE_HALF_MS) {
    // 前半：舵机1 的时段
    if (t < MASSAGE_PRESS_MS) a1 = angleForPress(t);
  } else {
    // 后半：舵机2 的时段（时间要减掉前半段）
    unsigned long t2 = t - MASSAGE_HALF_MS;
    if (t2 < MASSAGE_PRESS_MS) a2 = angleForPress(t2);
  }
  servoAngle(PIN_MASSAGE1, a1);
  servoAngle(PIN_MASSAGE2, a2);
}
void setMassage(bool on) {
  massageOn = on;
  if (!on) {
    // 关闭时两个都回到松开位
    servoAngle(PIN_MASSAGE1, MASSAGE_REST);
    servoAngle(PIN_MASSAGE2, MASSAGE_REST);
    Serial.println("按摩已关闭");
  } else {
    massageStartMs = millis();
    Serial.println("按摩已开启（左右严格交替）");
  }
}

// ================= OLED：小智表情 =================
void drawSmile(int cx, int cy, int halfW) {
  int px = cx - halfW, py = cy + (halfW * halfW) / 18;
  for (int x = -halfW + 1; x <= halfW; x++) {
    int y = cy + (x * x) / 18;
    display.drawLine(px, py, cx + x, y, SSD1306_WHITE);
    px = cx + x; py = y;
  }
}

// expr: 0=待机微笑 1=专注认真 2=休息放松 3=手机被拿走(惊讶) 4=完成庆祝
void drawFace(int expr) {
  display.clearDisplay();
  // 脸（白底圆）
  display.fillCircle(64, 26, 20, SSD1306_WHITE);

  if (expr == 3) {
    // 惊讶：张大眼睛 + 圆嘴
    display.fillCircle(56, 22, 4, SSD1306_BLACK);
    display.fillCircle(72, 22, 4, SSD1306_BLACK);
    display.fillCircle(64, 33, 3, SSD1306_BLACK);
  } else if (expr == 2) {
    // 放松：眯眼（^ ^）+ 微笑
    display.drawLine(50, 22, 56, 19, SSD1306_BLACK);
    display.drawLine(56, 19, 62, 22, SSD1306_BLACK);
    display.drawLine(66, 22, 72, 19, SSD1306_BLACK);
    display.drawLine(72, 19, 78, 22, SSD1306_BLACK);
    drawSmile(64, 30, 8);
  } else if (expr == 1) {
    // 专注：小眼睛 + 一字嘴
    display.fillCircle(56, 22, 2, SSD1306_BLACK);
    display.fillCircle(72, 22, 2, SSD1306_BLACK);
    display.drawLine(58, 32, 70, 32, SSD1306_BLACK);
  } else if (expr == 4) {
    // 庆祝：笑眼 + 大笑嘴
    display.drawLine(51, 21, 61, 23, SSD1306_BLACK);
    display.drawLine(67, 23, 77, 21, SSD1306_BLACK);
    drawSmile(64, 29, 10);
  } else {
    // 待机：普通眼 + 微笑
    display.fillCircle(56, 22, 2, SSD1306_BLACK);
    display.fillCircle(72, 22, 2, SSD1306_BLACK);
    drawSmile(64, 30, 8);
  }

  // 底部状态文字（GFX 默认字体不含中文，用英文短词）
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 54);
  const char *label = "READY";
  if (expr == 1) label = "FOCUS";
  else if (expr == 2) label = "REST";
  else if (expr == 3) label = "PHONE GONE!";
  else if (expr == 4) label = "WELL DONE";
  display.print(label);
  display.display();
}

void updateDisplay() {
  int expr;
  if (phoneEver && !phonePresent) expr = 3;   // 手机被拿走最优先
  else if (mode == FOCUS) expr = 1;
  else if (mode == BREAK) expr = 2;
  else if (mode == DONE)  expr = 4;
  else expr = 0;
  drawFace(expr);
}

// ================= 按键 =================
bool pressed = false;
int lastRead = HIGH;
unsigned long lastChange = 0;

void shortPress() {
  switch (mode) {
    case IDLE:  startFocus(); break;
    case BREAK: endBreak(); break;
    default:    resetAll(); break;
  }
}

void handleButton() {
  int r = digitalRead(PIN_BUTTON);
  if (r != lastRead) {
    lastRead = r;
    lastChange = millis();
  }
  if (millis() - lastChange < 30) return;
  if (r == LOW && !pressed) {
    pressed = true;
    shortPress();
  }
  if (r == HIGH) pressed = false;
}

// ================= 网页 =================
const char PAGE_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#f4efe6">
<title>专注旗帜</title>
<style>
  :root{--paper:#f4efe6;--card:#fffdf9;--ink:#221c16;--muted:#8a7f73;--line:#e7dfd2;
        --accent:#d9491a;--accent-ink:#a8360a;--track:#ece5d8}
  body[data-mode="BREAK"]{--accent:#2f8a63;--accent-ink:#1f6b4c}
  body[data-mode="DONE"]{--accent:#b8842b;--accent-ink:#8a6216}
  *{box-sizing:border-box}
  body{margin:0;min-height:100vh;padding:clamp(12px,4vw,32px);display:flex;
       align-items:flex-start;justify-content:center;background:var(--paper);color:var(--ink);
       font:15px/1.55 -apple-system,BlinkMacSystemFont,"PingFang SC","Microsoft YaHei",system-ui,sans-serif;
       -webkit-text-size-adjust:100%}
  .box{position:relative;width:100%;max-width:480px;padding:clamp(18px,5vw,28px);background:var(--card);
       border:1px solid var(--line);border-radius:20px;
       box-shadow:0 1px 2px rgba(34,28,22,.05),0 24px 48px -34px rgba(34,28,22,.45)}
  h1{display:flex;align-items:center;gap:8px;margin:0;font-size:20px;letter-spacing:.2px}
  h1 svg{width:16px;height:16px;flex:none}
  .flag{fill:var(--accent);transition:fill .35s}
  .sub{margin:5px 0 0;font-size:12.5px;color:var(--muted)}
  .stage{position:relative;display:flex;align-items:center;justify-content:center;
         margin:14px 0 12px}
  .dial{position:relative;flex:0 0 auto;width:clamp(148px,42vw,232px);
        height:clamp(148px,42vw,232px)}
  .harvest{position:absolute;top:62px;right:14px;width:clamp(78px,23vw,108px);
           text-align:center;cursor:grab;touch-action:none;user-select:none;z-index:5}
  .harvest.dragging{cursor:grabbing}
  .harvest:active{cursor:grabbing}
  .jar svg{display:block;width:100%;height:auto;
           filter:drop-shadow(0 6px 10px rgba(34,28,22,.12));transition:filter .3s}
  .jar.full svg{filter:drop-shadow(0 0 9px rgba(217,73,26,.42))}
  .jarTag{margin-top:2px;font-size:11px;font-weight:700;letter-spacing:.08em;color:var(--muted);
          white-space:nowrap;text-shadow:0 1px 2px rgba(255,255,255,.6)}
  .jarTag.full{color:var(--accent-ink)}
  .tm.in{animation:drop .7s cubic-bezier(.25,.7,.35,1) both}
  .plus{position:absolute;left:50%;top:6px;font-size:12px;font-weight:800;color:#d9491a;
        pointer-events:none;animation:rise .9s ease-out forwards;z-index:6}
  @keyframes drop{0%{opacity:0;transform:translateY(-28px) scale(.65)}
                  62%{opacity:1;transform:translateY(3px) scale(1.04)}
                  82%{transform:translateY(-2px)}100%{transform:none}}
  @keyframes rise{0%{opacity:0;transform:translate(-50%,4px)}
                  25%{opacity:1}100%{opacity:0;transform:translate(-50%,-22px)}}
  .dial svg{width:100%;height:100%;transform:rotate(-90deg)}
  .dial circle{fill:none}
  .track{stroke:var(--track);stroke-width:7}
  .arc{stroke:var(--accent);stroke-width:7;stroke-linecap:round;stroke-dasharray:100;
       stroke-dashoffset:100;transition:stroke-dashoffset .55s linear,stroke .35s}
  .readout{position:absolute;inset:0;display:flex;flex-direction:column;
           align-items:center;justify-content:center}
  .time{font-size:clamp(34px,11.5vw,48px);font-weight:800;line-height:1;letter-spacing:-1.5px;
        font-variant-numeric:tabular-nums}
  .time.long{font-size:clamp(27px,8.8vw,38px);letter-spacing:-1px}
  .mode{display:flex;align-items:center;gap:6px;margin-top:7px;font-size:12.5px;font-weight:700;
        letter-spacing:.14em;color:var(--accent-ink);transition:color .35s}
  .mode::before{content:"";width:6px;height:6px;border-radius:50%;background:var(--accent)}
  .label{display:block;margin:0 0 8px;font-size:11.5px;font-weight:700;letter-spacing:.12em;color:var(--muted)}
  .presets{display:grid;grid-template-columns:repeat(5,1fr);gap:7px;margin:0 0 10px}
  .chip{min-height:44px;padding:0 2px;border:1px solid var(--line);border-radius:11px;background:#fff;
        color:var(--ink);font:inherit;font-weight:700;font-size:14px;font-variant-numeric:tabular-nums;
        cursor:pointer;transition:background .15s,color .15s,border-color .15s,transform .1s}
  .chip:hover{border-color:#c9bdac}
  .chip[aria-pressed="true"]{background:var(--ink);border-color:var(--ink);color:#fff}
  .controls{display:flex;flex-wrap:wrap;gap:8px}
  .field{display:flex;align-items:center;gap:5px;min-height:46px;padding:0 12px;background:#fff;
         border:1px solid var(--line);border-radius:12px;transition:border-color .15s,box-shadow .15s}
  .field:focus-within{border-color:var(--ink);box-shadow:0 0 0 3px rgba(34,28,22,.08)}
  .field input{width:46px;border:0;background:none;outline:none;color:var(--ink);
         font:inherit;font-weight:800;font-size:16px;font-variant-numeric:tabular-nums;
         -moz-appearance:textfield}
  .field input::-webkit-inner-spin-button,.field input::-webkit-outer-spin-button{-webkit-appearance:none;margin:0}
  .field span{font-size:12.5px;color:var(--muted)}
  .btn{flex:1 1 auto;min-height:46px;padding:0 18px;border:1px solid transparent;border-radius:12px;
       font:inherit;font-size:15px;font-weight:700;cursor:pointer;
       transition:background .15s,color .15s,border-color .15s,transform .1s}
  .btn:active{transform:scale(.985)}
  .btn.primary{background:var(--accent);color:#fff;box-shadow:0 10px 22px -16px rgba(34,28,22,.8)}
  .btn.primary:hover{filter:brightness(.94)}
  .btn.ghost{flex:0 1 auto;background:#fff;border-color:var(--line);color:#4a4038;padding:0 14px}
  .btn.ghost:hover{background:#f8f3ea}
  .btn.on{background:var(--ink);border-color:var(--ink);color:#fff}
  .btn[disabled]{opacity:.55;cursor:progress}
  .notice{display:none;margin-top:10px;padding:9px 12px;border-radius:9px;font-size:12.5px}
  .notice.on{display:block}
  .notice.warn{background:#fff3e6;border-left:3px solid #e0a24a;color:#8a4a10}
  .notice.off{background:#f2f0ec;border-left:3px solid #b3a99c;color:#5a5049}
  .stat{display:flex;align-items:center;justify-content:center;flex-wrap:wrap;gap:9px;
        margin-top:14px;font-size:12.5px;color:var(--muted);font-variant-numeric:tabular-nums}
  .stat b{color:var(--ink);font-weight:700}
  .sep{width:3px;height:3px;border-radius:50%;background:#cfc6b8}
  .light i,.sound i,.phone i{display:inline-block;width:6px;height:6px;border-radius:50%;margin-right:5px;
           background:#7fae8f;vertical-align:1px}
  .light i.dim{background:#d99a2b}
  .sound i.noisy{background:#d9491a}
  .phone i.gone{background:#d9491a}
  .sound b,.phone b{color:var(--ink)}
  .sound.noisy b,.phone.gone b{color:var(--accent-ink)}
  .link{display:block;width:100%;margin-top:12px;min-height:36px;border:0;border-radius:9px;
        background:none;color:var(--muted);font:inherit;font-size:12.5px;cursor:pointer;
        text-decoration:underline;text-underline-offset:3px;text-decoration-color:#d8cfc0}
  .link:hover{color:var(--ink)}
  .dial.pop{animation:pop .6s ease-out}
  @keyframes pop{0%{transform:scale(1)}42%{transform:scale(1.035)}100%{transform:scale(1)}}
  @media (max-width:420px){.field{padding:0 10px}.field span{display:none}
    .presets{gap:6px}.chip{font-size:13.5px}}
  @media (max-width:359px){.presets{grid-template-columns:repeat(3,1fr)}}
  @media (prefers-reduced-motion:reduce){*{transition:none!important;animation:none!important}}
  :focus-visible{outline:2px solid var(--ink);outline-offset:2px}
</style>
</head>
<body data-mode="IDLE">
<main class="box">
  <h1>
    <svg viewBox="0 0 16 16" aria-hidden="true">
      <path d="M3.2 14.8V1.6" stroke="currentColor" stroke-width="1.7" stroke-linecap="round"/>
      <path class="flag" d="M3.9 2.4h8.3l-1.8 2.9 1.8 2.9H3.9z"/>
    </svg>
    专注旗帜
  </h1>
  <p class="sub">设置时长 → 开始 → 旗子立起，小智陪你专注</p>

  <section class="stage">
    <div class="dial" id="dial">
      <svg viewBox="0 0 200 200" aria-hidden="true">
        <circle class="track" cx="100" cy="100" r="88"/>
        <circle class="arc" id="arc" cx="100" cy="100" r="88" pathLength="100"/>
      </svg>
      <div class="readout">
        <div class="time" id="time" role="timer" aria-live="off">25:00</div>
        <div class="mode" id="mode" aria-live="polite">待机</div>
      </div>
    </div>
  </section>

  <div class="harvest" id="harvest">
    <div class="jar" id="jar">
      <svg viewBox="0 0 100 132" aria-hidden="true">
        <defs>
          <clipPath id="jarClip"><rect x="18" y="28" width="64" height="94" rx="16"/></clipPath>
          <linearGradient id="jarGlass" x1="0" y1="0" x2="1" y2="0">
            <stop offset="0" stop-color="#fffdf7" stop-opacity=".92"/>
            <stop offset=".5" stop-color="#ffffff" stop-opacity=".5"/>
            <stop offset="1" stop-color="#efe6d6" stop-opacity=".85"/>
          </linearGradient>
        </defs>
        <ellipse cx="50" cy="126" rx="32" ry="3.5" fill="rgba(34,28,22,.08)"/>
        <rect x="22" y="14" width="56" height="16" rx="6" fill="#b8915f"/>
        <rect x="22" y="14" width="56" height="5" rx="2.5" fill="#caa472"/>
        <rect x="22" y="26" width="56" height="3" rx="1.5" fill="#a07d4e"/>
        <g clip-path="url(#jarClip)">
          <rect x="18" y="28" width="64" height="94" fill="url(#jarGlass)"/>
          <g id="berries"></g>
          <path d="M28 42v64" stroke="#fff" stroke-width="4" stroke-linecap="round" opacity=".5"/>
        </g>
        <rect x="18" y="28" width="64" height="94" rx="16" fill="none" stroke="#e8ddca" stroke-width="2.5"/>
      </svg>
    </div>
    <div class="jarTag" id="jarTag">第 1 罐</div>
  </div>

  <span class="label" id="durLabel">专注时长（分钟）</span>
  <div class="presets" role="group" aria-labelledby="durLabel">
    <button class="chip" type="button" data-min="25" aria-pressed="true">25</button>
    <button class="chip" type="button" data-min="45" aria-pressed="false">45</button>
    <button class="chip" type="button" data-min="60" aria-pressed="false">60</button>
    <button class="chip" type="button" data-min="90" aria-pressed="false">90</button>
    <button class="chip" type="button" data-min="120" aria-pressed="false">120</button>
  </div>

  <div class="controls">
    <label class="field">
      <input id="min" type="number" inputmode="numeric" min="1" max="600" step="1" value="25" aria-labelledby="durLabel">
      <span>分钟</span>
    </label>
    <button class="btn primary" type="button" id="startBtn">开始专注</button>
    <button class="btn ghost" type="button" id="stopBtn">停止</button>
  </div>

  <div class="notice warn" id="darkNotice">光线偏暗，建议开灯后再开始专注。</div>
  <div class="notice warn" id="quietNotice">环境太吵，建议寻找安静的地方。</div>
  <div class="notice warn" id="phoneNotice">手机被拿走了，快回来学习！</div>
  <div class="notice off" id="offNotice">与设备的连接中断，正在重试…</div>

  <div class="stat">
    <span>已完成 <b id="done">0</b> 次专注</span>
    <i class="sep"></i>
    <span class="light"><i id="lightDot"></i>环境光 <b id="light">—</b></span>
    <i class="sep"></i>
    <span class="sound" id="soundWrap"><i id="soundDot"></i>环境声音 <b id="sound">—</b></span>
    <i class="sep"></i>
    <span class="phone" id="phoneWrap"><i id="phoneDot"></i>手机 <b id="phone">—</b></span>
  </div>

  <div class="controls" style="margin-top:10px">
    <button class="btn ghost" type="button" id="massageBtn">按摩：关</button>
  </div>

  <button class="link" type="button" id="demoBtn">演示模式：10 秒专注 + 10 秒休息</button>
</main>

<script>
var $=function(id){return document.getElementById(id)};
var el={time:$('time'),mode:$('mode'),arc:$('arc'),min:$('min'),start:$('startBtn'),stop:$('stopBtn'),
        done:$('done'),light:$('light'),lightDot:$('lightDot'),dark:$('darkNotice'),
        off:$('offNotice'),demo:$('demoBtn'),dial:$('dial'),jar:$('jar'),berries:$('berries'),
        jarTag:$('jarTag'),harvest:$('harvest'),sound:$('sound'),soundDot:$('soundDot'),
        quiet:$('quietNotice'),soundWrap:$('soundWrap'),
        phone:$('phone'),phoneDot:$('phoneDot'),phoneWrap:$('phoneWrap'),phoneNotice:$('phoneNotice'),
        massage:$('massageBtn')};
var LABEL={IDLE:'待机',FOCUS:'专注中',BREAK:'休息中',DONE:'完成'};
var chips=[].slice.call(document.querySelectorAll('.chip'));
var total=0,lastMode='',fails=0,busy=false,lastFin=null;
var NS='http://www.w3.org/2000/svg',CAP=12;
var BERRY=[[30,112],[50,112],[70,112],[32,92],[52,92],[72,92],
         [30,72],[50,72],[70,72],[32,52],[52,52],[72,52]];

function fmt(s){
  s=Math.max(0,Math.round(s));
  var m=Math.floor(s/60),r=s%60;
  return (m<10?'0':'')+m+':'+(r<10?'0':'')+r;
}
function markChips(v){
  for(var i=0;i<chips.length;i++)
    chips[i].setAttribute('aria-pressed',String(+chips[i].dataset.min===+v));
}
function setArc(frac){
  el.arc.style.strokeDashoffset=(100-100*Math.max(0,Math.min(1,frac))).toFixed(2);
}
function setTime(left){
  el.time.textContent=fmt(left);
  el.time.className='time'+(left>=6000?' long':'');
}
function renderJar(n,anim){
  var fill=n%CAP;
  if(fill===0&&n>0)fill=CAP;
  var num=Math.max(1,Math.ceil(n/CAP));
  while(el.berries.childNodes.length>fill)el.berries.removeChild(el.berries.lastChild);
  while(el.berries.childNodes.length<fill){
    var i=el.berries.childNodes.length,p=BERRY[i];
    var g=document.createElementNS(NS,'g');
    g.setAttribute('transform','translate('+p[0]+','+p[1]+')');
    var inner=document.createElementNS(NS,'g');
    if(anim&&i===fill-1)inner.setAttribute('class','tm in');
    inner.innerHTML='<path d="M0 -7.5 C6 -7.5 9.5 -2 9.5 3 C9.5 8 4.5 11 0 12.5 C-4.5 11 -9.5 8 -9.5 3 C-9.5 -2 -6 -7.5 0 -7.5Z" fill="#e63946" stroke="#b91c1c" stroke-width=".8"/>'
      +'<path d="M-7 -7.8 Q-3 -12 0 -9 Q3 -12 7 -7.8 Q4 -4.5 0 -4.5 Q-4 -4.5 -7 -7.8Z" fill="#3f7a4a"/>'
      +'<circle cx="-3" cy="1" r=".8" fill="#ffe8a3"/><circle cx="3" cy="3" r=".8" fill="#ffe8a3"/><circle cx="-4" cy="6" r=".8" fill="#ffe8a3"/><circle cx="4" cy="8" r=".8" fill="#ffe8a3"/>'
      +'<ellipse cx="-3.5" cy="-2.5" rx="2.8" ry="1.6" fill="#fff" opacity=".28"/>';
    g.appendChild(inner);
    el.berries.appendChild(g);
  }
  var full=(fill===CAP);
  el.jar.className='jar'+(full?' full':'');
  el.jarTag.className='jarTag'+(full?' full':'');
  el.jarTag.textContent=full?'满罐 · 换一罐':('第 '+num+' 罐');
}
function plusOne(){
  var s=document.createElement('span');
  s.className='plus';s.textContent='+1';
  el.harvest.appendChild(s);
  setTimeout(function(){if(s.parentNode)s.parentNode.removeChild(s)},900);
}
function paint(mode,left){
  document.body.dataset.mode=mode;
  el.mode.textContent=LABEL[mode]||mode;
  setTime(left);
  setArc(mode==='IDLE'?0:1);
}
function apply(d){
  var m=d.mode||'IDLE',prev=lastMode;
  if(m!==lastMode){lastMode=m;total=0;}
  var left=Math.max(0,(m==='BREAK'?d.breakRemain:d.remain)||0);
  if(left>total)total=left;
  document.body.dataset.mode=m;
  el.mode.textContent=LABEL[m]||m;
  setTime(left);
  if(m==='IDLE')setArc(0);
  else if(m==='DONE')setArc(1);
  else setArc(total>0?left/total:1);
  var fin=(d.finished==null?0:d.finished);
  el.done.textContent=fin;
  if(fin!==lastFin){
    var grew=(lastFin!==null&&fin>lastFin);
    renderJar(fin,grew);
    if(grew)plusOne();
    lastFin=fin;
  }
  el.light.textContent=(d.light==null?'—':d.light);
  el.lightDot.className=d.dark?'dim':'';
  el.dark.className='notice warn'+(d.dark&&m==='FOCUS'?' on':'');
  var isNoisy=!!d.noisy;
  el.sound.textContent=isNoisy?'吵':'安静';
  el.soundDot.className=isNoisy?'noisy':'';
  el.soundWrap.className='sound'+(isNoisy?' noisy':'');
  el.quiet.className='notice warn'+(isNoisy?' on':'');
  // 手机在位状态
  var here=!!d.phone, taken=!!d.phoneEver && !here;
  el.phone.textContent=(d.phoneEver==null?'—':(here?'在位':'已拿走'));
  el.phoneDot.className=(here||!d.phoneEver)?'':'gone';
  el.phoneWrap.className='phone'+((!here&&d.phoneEver)?' gone':'');
  el.phoneNotice.className='notice warn'+(taken?' on':'');
  // 按摩按钮状态
  var mg=!!d.massage;
  el.massage.textContent=mg?'按摩：开':'按摩：关';
  el.massage.className='btn ghost'+(mg?' on':'');
  if(m==='DONE'&&prev!=='DONE'){
    el.dial.classList.remove('pop');void el.dial.offsetWidth;el.dial.classList.add('pop');
  }
}
function req(url,ms){
  if(!window.AbortController)return fetch(url,{cache:'no-store'});
  var c=new AbortController(),t=setTimeout(function(){c.abort()},ms);
  return fetch(url,{cache:'no-store',signal:c.signal}).then(function(r){clearTimeout(t);return r},
    function(e){clearTimeout(t);throw e});
}
function poll(){
  req('/api/status',3500).then(function(r){
    if(!r.ok)throw 0;return r.json();
  }).then(function(d){
    fails=0;el.off.className='notice off';apply(d);
  })['catch'](function(){
    fails++;if(fails>=2)el.off.className='notice off on';
  });
}
function send(url,onOk){
  busy=true;el.start.disabled=true;el.stop.disabled=true;
  req(url,4000).then(function(r){
    if(!r.ok)throw 0;
    fails=0;el.off.className='notice off';if(onOk)onOk();
  })['catch'](function(){el.off.className='notice off on'})
   .then(function(){setTimeout(function(){busy=false;el.start.disabled=false;el.stop.disabled=false},400)});
}
function getMin(){
  var v=parseInt(el.min.value,10);
  if(!v||v<1)v=1;
  if(v>600)v=600;
  el.min.value=v;markChips(v);
  return v;
}
for(var i=0;i<chips.length;i++){(function(c){
  c.onclick=function(){el.min.value=c.dataset.min;markChips(c.dataset.min)};
})(chips[i])}
el.start.onclick=function(){
  var m=getMin();
  send('/api/start?min='+m,function(){
    lastMode='FOCUS';total=m*60;paint('FOCUS',m*60);setTimeout(poll,600);
  });
};
el.stop.onclick=function(){send('/api/stop',function(){setTimeout(poll,300)})};
el.demo.onclick=function(){send('/api/demo',function(){setTimeout(poll,300)})};
el.massage.onclick=function(){send('/api/massage',function(){setTimeout(poll,200)})};
el.min.oninput=function(){markChips(el.min.value)};
el.min.onkeydown=function(e){if(e.key==='Enter'){e.preventDefault();el.start.click()}};
poll();setInterval(function(){if(!busy)poll()},1000);
document.addEventListener('visibilitychange',function(){if(!document.hidden)poll()});

// ===== 可拖拽罐子 + 罐内草莓翻滚（抓大鹅手感）=====
(function(){
  var box=document.querySelector('.box'), j=el.harvest, berries=el.berries;
  var jx=0,jy=0,dragging=false;
  var sx=0,sy=0,ox=0,oy=0;
  var lastJx=0,lastJy=0,prevVx=0,prevVy=0;
  var MINX=24,MAXX=76,MINY=38,MAXY=112;
  var berryState=[];

  function buildState(){
    var nodes=berries.children;
    for(var i=0;i<nodes.length;i++){
      if(berryState[i]){ berryState[i].el=nodes[i]; continue; }
      var g=nodes[i];
      var m=/translate\(([^,]+),([^)]+)\)/.exec(g.getAttribute('transform')||'');
      berryState.push({
        homeX:m?parseFloat(m[1]):50, homeY:m?parseFloat(m[2]):100,
        x:0,y:0,vx:0,vy:0,rot:0,rotV:0,el:g
      });
    }
    berryState.length=nodes.length;
  }
  function initPos(){
    jx=j.offsetLeft; jy=j.offsetTop;
    j.style.left=jx+'px'; j.style.top=jy+'px'; j.style.right='auto';
    lastJx=jx; lastJy=jy;
  }
  function clampPos(){
    var bw=box.clientWidth, bh=box.clientHeight, jw=j.offsetWidth, jh=j.offsetHeight;
    jx=Math.max(0,Math.min(bw-jw,jx));
    jy=Math.max(0,Math.min(bh-jh,jy));
    j.style.left=jx+'px'; j.style.top=jy+'px';
  }
  function stepBerry(shakeX,shakeY){
    for(var i=0;i<berryState.length;i++){
      var t=berryState[i];
      t.vx += -t.x*0.16;
      t.vy += -t.y*0.16;
      t.vx *= 0.84; t.vy *= 0.84;
      var ph=i*1.37;
      t.vx += shakeX*(0.55+0.5*Math.sin(ph)) + (Math.random()-0.5)*Math.abs(shakeX)*0.5;
      t.vy += shakeY*(0.55+0.5*Math.cos(ph)) + (Math.random()-0.5)*Math.abs(shakeY)*0.5;
      t.vx += (Math.random()-0.5)*0.12;
      t.vy += (Math.random()-0.5)*0.12;
      t.x += t.vx; t.y += t.vy;
      if(t.x<MINX-t.homeX){t.x=MINX-t.homeX;t.vx=-t.vx*0.55;}
      if(t.x>MAXX-t.homeX){t.x=MAXX-t.homeX;t.vx=-t.vx*0.55;}
      if(t.y<MINY-t.homeY){t.y=MINY-t.homeY;t.vy=-t.vy*0.55;}
      if(t.y>MAXY-t.homeY){t.y=MAXY-t.homeY;t.vy=-t.vy*0.55;}
      t.rotV += -t.rot*0.12 + t.vx*0.45 + shakeX*0.3*((i&1)?1:-1);
      t.rotV *= 0.86;
      t.rot += t.rotV;
      if(t.rot>30){t.rot=30;if(t.rotV>0)t.rotV*=-0.5;}
      if(t.rot<-30){t.rot=-30;if(t.rotV<0)t.rotV*=-0.5;}
      t.el.setAttribute('transform',
        'translate('+(t.homeX+t.x).toFixed(1)+','+(t.homeY+t.y).toFixed(1)+') rotate('+t.rot.toFixed(1)+')');
    }
  }
  function loop(){
    if(berries.children.length!==berryState.length) buildState();
    var vx=jx-lastJx, vy=jy-lastJy;
    lastJx=jx; lastJy=jy;
    if(!dragging){ vx*=0.82; vy*=0.82; }
    var ax=vx-prevVx, ay=vy-prevVy;
    prevVx=vx; prevVy=vy;
    var shakeX=ax*1.4+vx*0.12;
    var shakeY=ay*1.4+vy*0.12;
    var tilt=Math.max(-7,Math.min(7,vx*0.18));
    j.style.transform='rotate('+tilt.toFixed(2)+'deg)';
    stepBerry(shakeX,shakeY);
    requestAnimationFrame(loop);
  }
  j.addEventListener('pointerdown',function(e){
    if(e.button!==undefined && e.button!==0) return;
    dragging=true;
    sx=e.clientX; sy=e.clientY; ox=jx; oy=jy;
    try{ j.setPointerCapture(e.pointerId); }catch(_){}
    j.classList.add('dragging');
    e.preventDefault();
  });
  j.addEventListener('pointermove',function(e){
    if(!dragging) return;
    jx=ox+(e.clientX-sx); jy=oy+(e.clientY-sy); clampPos();
  });
  function endDrag(e){
    if(!dragging) return;
    dragging=false; j.classList.remove('dragging');
    try{ j.releasePointerCapture && j.releasePointerCapture(e.pointerId); }catch(_){}
  }
  j.addEventListener('pointerup',endDrag);
  j.addEventListener('pointercancel',endDrag);
  window.addEventListener('resize',clampPos);
  initPos(); buildState(); loop();
})();
</script>
</body>
</html>
)HTML";

String modeName() {
  switch (mode) {
    case IDLE:  return "IDLE";
    case FOCUS: return "FOCUS";
    case BREAK: return "BREAK";
    default:    return "DONE";
  }
}

void handleStatus() {
  String json = "{";
  json += "\"mode\":\"" + modeName() + "\",";
  json += "\"remain\":" + String(workRemainMs / 1000UL) + ",";
  json += "\"total\":" + String(workTotalMs / 1000UL) + ",";
  json += "\"breakRemain\":" + String(breakRemainMs / 1000UL) + ",";
  json += "\"finished\":" + String(finishedCount) + ",";
  json += "\"demo\":" + String(demo ? 1 : 0) + ",";
  json += "\"light\":" + String(lightValue) + ",";
  json += "\"dark\":" + String(lightValue < LIGHT_DARK ? 1 : 0) + ",";
  json += "\"sound\":" + String(soundSmooth) + ",";
  json += "\"noisy\":" + String(noisy ? 1 : 0) + ",";
  json += "\"phone\":" + String(phonePresent ? 1 : 0) + ",";
  json += "\"phoneEver\":" + String(phoneEver ? 1 : 0) + ",";
  json += "\"weight\":" + String(curWeight) + ",";
  json += "\"massage\":" + String(massageOn ? 1 : 0);
  json += "}";
  server.send(200, "application/json", json);
}

void handleStart() {
  if (demo) {
    demo = false;
    workTotalMs = DEFAULT_WORK_MS;
    breakTotalMs = DEFAULT_BREAK_MS;
  }
  if (server.hasArg("min")) {
    long m = server.arg("min").toInt();
    if (m < 1) m = 1;
    if (m > 600) m = 600;
    workTotalMs = (unsigned long)m * 60UL * 1000UL;
    workRemainMs = workTotalMs;
  }
  startFocus();
  server.send(200, "text/plain", "ok");
}

void handleStop() {
  resetAll();
  server.send(200, "text/plain", "ok");
}

void handleDemo() {
  demo = true;
  workTotalMs = DEMO_WORK_MS;
  workRemainMs = DEMO_WORK_MS;
  breakTotalMs = DEMO_BREAK_MS;
  breakRemainMs = DEMO_BREAK_MS;
  startFocus();
  Serial.println("演示模式：10 秒专注 + 10 秒休息");
  server.send(200, "text/plain", "ok");
}

void handleMassage() {
  setMassage(!massageOn);
  server.send(200, "text/plain", "ok");
}

// ================= 初始化 =================
void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_LDR, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  analogReadResolution(12);

  // 三个舵机 + 两个 LED 各占 LEDC 通道（S2 有 8 个，够用）
  ledcAttach(PIN_SERVO, SERVO_FREQ, SERVO_RES);
  ledcAttach(PIN_MASSAGE1, SERVO_FREQ, SERVO_RES);
  ledcAttach(PIN_MASSAGE2, SERVO_FREQ, SERVO_RES);
  setFlag(false);
  servoAngle(PIN_MASSAGE1, 90);
  servoAngle(PIN_MASSAGE2, 90);

  ledcAttach(PIN_LED_R, 1000, 8);
  ledcAttach(PIN_LED_B, 1000, 8);
  ledcWrite(PIN_LED_R, 0);
  ledcWrite(PIN_LED_B, 0);

  // OLED（I2C）—— 提到 400kHz 加快屏幕刷新
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED 初始化失败，试地址 0x3D");
    display.begin(SSD1306_SWITCHCAPVCC, 0x3D);
  }
  display.clearDisplay();
  display.display();
  drawFace(0);

  // 称重传感器：上电先归零（此时不要放手机）
  scale.begin(PIN_HX711_DT, PIN_HX711_SCK);
  scale.set_scale(1.0);
  delay(200);
  scale.tare();
  Serial.println("称重已归零，请放上手机");

  Serial.print("连接 WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("IP 地址: ");
  Serial.println(WiFi.localIP());

  server.on("/", []() { server.send_P(200, "text/html", PAGE_HTML); });
  server.on("/api/status", handleStatus);
  server.on("/api/start", handleStart);
  server.on("/api/stop", handleStop);
  server.on("/api/demo", handleDemo);
  server.on("/api/massage", handleMassage);
  server.begin();

  lastTick = millis();
}

void loop() {
  server.handleClient();
  handleButton();
  tick();
  updateLeds();

  updateSound();                 // 声音每个 loop 都采样（与项目3一致）
  updateMassage();               // 按摩舵机摆动（非阻塞）
  updateBuzzer();                // 蜂鸣器提醒（非阻塞）

  unsigned long now = millis();

  // 称重：50ms 敲一次门，有数据才读（不阻塞），保证 loop 能跑到 20Hz 以上
  static unsigned long lastScale = 0;
  if (now - lastScale > 50) {
    lastScale = now;
    updateScale();
  }

  // OLED 表情单独 60ms 刷新一次（约 16fps），表情切换更跟手
  static unsigned long lastDisp = 0;
  if (now - lastDisp > 60) {
    lastDisp = now;
    updateDisplay();
  }

  // 光敏、串口打印节流到 200ms（这两样本身变化慢，不用刷太勤）
  static unsigned long lastSlow = 0;
  if (now - lastSlow > 200) {
    lastSlow = now;
    long sum = 0;
    for (int i = 0; i < 8; i++) sum += analogRead(PIN_LDR);
    lightValue = sum / 8;
    Serial.printf("Sound:%d noisy:%d Weight:%ld raw:%ld Phone:%d\n",
                  soundPeak, noisy ? 1 : 0, curWeight, rawWeight, phonePresent ? 1 : 0);
  }
}
