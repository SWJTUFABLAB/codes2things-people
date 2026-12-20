/*
 * 期末项目：番茄专注旗（最终版）
 * 开发板：LOLIN S2 Mini (ESP32-S2)
 *
 * 功能：
 *   1. 网页设置专注时长（手动输入 1-600 分钟 + 25/45/60/90/120 快捷按钮）
 *   2. 开始专注：旗子立起，蓝灯常亮，网页倒计时
 *   3. 专注结束：旗子放下，红灯呼吸，休息 10 分钟（网页同步倒计时）
 *   4. 休息结束：回待机，番茄数 +1
 *   5. 网页停止 / 按键：取消当前计时
 *   6. 时长超过 60 分钟：每满 1 小时强制休息一次，之后继续剩余时间
 *   7. 光敏电阻检测环境光，过暗时网页提示
 *   8. 演示模式：10 秒专注 + 10 秒休息
 *   9. 声音检测：模拟声音模块 AO -> GPIO2，网页只显示"安静 / 有噪音"文字判断
 *      （做了平滑 + 双阈值滞回，数值不会乱跳）；专注中太吵时蓝灯快闪提醒
 *
 * 接线（与《面包板接线指南》一致，孔位以此为准）：
 *   电源：面包板 + 轨 -> 3V3（一根线）；− 轨 -> GND（一根线，全板共地）
 *   光敏：2a -> + 轨，3a -> GPIO1（分压中点），4a -> − 轨（10kΩ 跨 3a-4a）
 *   红灯：6a -> GPIO11，7a = LED 长脚，8a -> − 轨
 *   蓝灯：10a -> GPIO12，11a = LED 长脚，12a -> − 轨
 *   按键：15b -> GPIO7，16b -> − 轨（内部上拉，按下为低电平）
 *   声音：18a -> + 轨，19a -> GPIO2（AO 模拟输出），20a -> − 轨
 *   舵机：橙 -> GPIO5，红 -> VBUS（USB 的 5V），棕 -> − 轨
 *   限流电阻用 1kΩ / 2.2kΩ；只有 10kΩ 也能亮，只是偏暗
 *
 * ★ 声音读法沿用项目3（实物验证过灵敏）：40点×1ms 取峰峰值，阈值 SOUND_THRESHOLD=40。
 *   串口打印 Sound:xx noisy:x；拍手时 Sound 贴着 0=接线问题，有数值但判不出=把阈值调小。
 */

#include <WiFi.h>
#include <WebServer.h>

// ===== 改成你自己的 WiFi =====
const char *WIFI_SSID = "Ari";
const char *WIFI_PASS = "147258369";

#define PIN_SERVO   5
#define PIN_BUTTON  7
#define PIN_LED_R   11
#define PIN_LED_B   12
#define PIN_LDR     1
#define PIN_SOUND   2   // 声音模块 AO 模拟输出（ADC1_CH2，WiFi 开着也能读）

const int FLAG_DOWN = 0;
const int FLAG_UP   = 90;

const unsigned long HOUR_MS = 60UL * 60UL * 1000UL;
const unsigned long DEFAULT_WORK_MS  = 25UL * 60UL * 1000UL;
const unsigned long DEFAULT_BREAK_MS = 10UL * 60UL * 1000UL;   // 默认休息 10 分钟
const unsigned long DONE_FLASH_MS    = 10UL * 1000UL;
const int LIGHT_DARK = 800;   // 12 位 ADC，低于此值视为光线不足

// ===== 声音检测（沿用项目3实物验证过的读法）=====
// 40 个点、每点 delay(1) 凑够约 40ms 窗口取峰峰值，再配低阈值 + 迟滞。
// 窗口够长才抓得到说话/拍手的波峰波谷；6ms 短窗口会把峰值漏掉导致一直"安静"。
const int SOUND_N = 40;        // 采样点数（与项目3一致）
const int SOUND_THRESHOLD = 40; // 判定阈值（项目3学习模式的灵敏值，调小=更灵敏）
int soundPeak = 0;             // 原始峰峰值（串口诊断用）
bool noisy = false;            // false=安静, true=有噪音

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

// 演示模式：专注 10 秒 -> 休息 10 秒
bool demo = false;
const unsigned long DEMO_WORK_MS  = 10UL * 1000UL;
const unsigned long DEMO_BREAK_MS = 10UL * 1000UL;

// 舵机改用 ESP32 内置 LEDC 驱动（无需 ESP32Servo 库）
#define SERVO_FREQ  50
#define SERVO_RES   12
#define DUTY_DOWN   102   // 0°   (500us)
#define DUTY_UP     307   // 90°  (1500us)
WebServer server(80);

// ================= 状态切换 =================
void setFlag(bool up) {
  int deg = up ? FLAG_UP : FLAG_DOWN;
  int duty = DUTY_DOWN + (int)((deg / 90.0) * (DUTY_UP - DUTY_DOWN));
  ledcWrite(PIN_SERVO, duty);
}

void startFocus() {
  if (workRemainMs == 0) workRemainMs = workTotalMs;
  mode = FOCUS;
  sinceBreakMs = 0;
  lastTick = millis();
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
      startBreak();   // 长时段：满 1 小时强制休息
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
// 直接照搬项目3的 readSound()：40 点、每点 delay(1)，取最大值-最小值。
// 窗口约 40ms，能完整抓到说话/拍手的波形波动；之前 6ms 窗口漏掉峰值才一直"安静"。
void updateSound() {
  int mn = 4095, mx = 0;
  for (int i = 0; i < SOUND_N; i++) {
    int v = analogRead(PIN_SOUND);
    if (v < mn) mn = v;
    if (v > mx) mx = v;
    delay(1);
  }
  soundPeak = mx - mn;

  // 迟滞：超过阈值判"有噪音"，降到 60% 以下才恢复"安静"（与项目3一致）
  if (!noisy && soundPeak > SOUND_THRESHOLD) noisy = true;
  else if (noisy && soundPeak < SOUND_THRESHOLD * 3 / 5) noisy = false;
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
      // 专注中若太吵，蓝灯快闪提醒；否则常亮
      if (noisy) ledcWrite(PIN_LED_B, (now / 200) % 2 ? 255 : 0);
      else ledcWrite(PIN_LED_B, 255);
      ledcWrite(PIN_LED_R, 0);
      break;
    case BREAK: {
      float phase = (now % 2000) / 2000.0;          // 2 秒呼吸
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

// ================= 按键 =================
bool pressed = false;
int lastRead = HIGH;
unsigned long lastChange = 0;

void shortPress() {
  switch (mode) {
    case IDLE:
      startFocus();
      break;
    case BREAK:
      endBreak();     // 跳过休息
      break;
    default:
      resetAll();     // 专注中或完成时，取消
      break;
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
<title>番茄专注旗</title>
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
  .btn[disabled]{opacity:.55;cursor:progress}
  .notice{display:none;margin-top:10px;padding:9px 12px;border-radius:9px;font-size:12.5px}
  .notice.on{display:block}
  .notice.warn{background:#fff3e6;border-left:3px solid #e0a24a;color:#8a4a10}
  .notice.off{background:#f2f0ec;border-left:3px solid #b3a99c;color:#5a5049}
  .stat{display:flex;align-items:center;justify-content:center;flex-wrap:wrap;gap:9px;
        margin-top:14px;font-size:12.5px;color:var(--muted);font-variant-numeric:tabular-nums}
  .stat b{color:var(--ink);font-weight:700}
  .sep{width:3px;height:3px;border-radius:50%;background:#cfc6b8}
  .light i,.sound i{display:inline-block;width:6px;height:6px;border-radius:50%;margin-right:5px;
           background:#7fae8f;vertical-align:1px}
  .light i.dim{background:#d99a2b}
  .sound i.noisy{background:#d9491a}
  .sound b{color:var(--ink)}
  .sound.noisy b{color:var(--accent-ink)}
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
    番茄专注旗
  </h1>
  <p class="sub">设置时长 → 开始 → 旗子立起，专注开始</p>
 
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
          <g id="toms"></g>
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
  <div class="notice off" id="offNotice">与设备的连接中断，正在重试…</div>
 
  <div class="stat">
    <span>已完成 <b id="done">0</b> 个番茄</span>
    <i class="sep"></i>
    <span class="light"><i id="lightDot"></i>环境光 <b id="light">—</b></span>
    <i class="sep"></i>
    <span class="sound" id="soundWrap"><i id="soundDot"></i>环境声音 <b id="sound">—</b></span>
  </div>
 
  <button class="link" type="button" id="demoBtn">演示模式：10 秒专注 + 10 秒休息</button>
</main>
 
<script>
var $=function(id){return document.getElementById(id)};
var el={time:$('time'),mode:$('mode'),arc:$('arc'),min:$('min'),start:$('startBtn'),stop:$('stopBtn'),
        done:$('done'),light:$('light'),lightDot:$('lightDot'),dark:$('darkNotice'),
        off:$('offNotice'),demo:$('demoBtn'),dial:$('dial'),jar:$('jar'),toms:$('toms'),
        jarTag:$('jarTag'),harvest:$('harvest'),sound:$('sound'),soundDot:$('soundDot'),
        soundWrap:$('soundWrap')};
var LABEL={IDLE:'待机',FOCUS:'专注中',BREAK:'休息中',DONE:'完成'};
var chips=[].slice.call(document.querySelectorAll('.chip'));
var total=0,lastMode='',fails=0,busy=false,lastFin=null;
var NS='http://www.w3.org/2000/svg',CAP=12;
var TOM=[[30,112],[50,112],[70,112],[32,92],[52,92],[72,92],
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
  while(el.toms.childNodes.length>fill)el.toms.removeChild(el.toms.lastChild);
  while(el.toms.childNodes.length<fill){
    var i=el.toms.childNodes.length,p=TOM[i];
    var g=document.createElementNS(NS,'g');
    g.setAttribute('transform','translate('+p[0]+','+p[1]+')');
    var inner=document.createElementNS(NS,'g');
    if(anim&&i===fill-1)inner.setAttribute('class','tm in');
    inner.innerHTML='<circle r="10" fill="#dc4a1c"/>'
      +'<circle r="10" fill="none" stroke="#b93a10" stroke-width="1.2" opacity=".45"/>'
      +'<path d="M-4.6 -8.6q4.6-3.8 9.2 0z" fill="#3f7a4a"/>'
      +'<ellipse cx="-3.2" cy="-3.4" rx="3.1" ry="2" fill="#fff" opacity=".3"/>';
    g.appendChild(inner);
    el.toms.appendChild(g);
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
  el.sound.textContent=(d.sound==null?'—':d.sound);   // 显示实时数值，方便看灵敏度
  el.soundDot.className=isNoisy?'noisy':'';
  el.soundWrap.className='sound'+(isNoisy?' noisy':'');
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
el.min.oninput=function(){markChips(el.min.value)};
el.min.onkeydown=function(e){if(e.key==='Enter'){e.preventDefault();el.start.click()}};
poll();setInterval(function(){if(!busy)poll()},1000);
document.addEventListener('visibilitychange',function(){if(!document.hidden)poll()});
 
// ===== 可拖拽罐子 + 罐内番茄翻滚（抓大鹅手感）=====
(function(){
  var box=document.querySelector('.box'), j=el.harvest, toms=el.toms;
  var jx=0,jy=0,dragging=false;
  var sx=0,sy=0,ox=0,oy=0;
  var lastJx=0,lastJy=0,prevVx=0,prevVy=0;
  // 罐内番茄圆心可活动范围（SVG 坐标）
  var MINX=24,MAXX=76,MINY=38,MAXY=112;
  var tomState=[];
 
  function buildState(){
    var nodes=toms.children;
    for(var i=0;i<nodes.length;i++){
      if(tomState[i]){ tomState[i].el=nodes[i]; continue; }
      var g=nodes[i];
      var m=/translate\(([^,]+),([^)]+)\)/.exec(g.getAttribute('transform')||'');
      tomState.push({
        homeX:m?parseFloat(m[1]):50, homeY:m?parseFloat(m[2]):100,
        x:0,y:0,vx:0,vy:0,rot:0,rotV:0,el:g
      });
    }
    tomState.length=nodes.length;
  }
  function initPos(){
    // offsetParent 是 .box，把 CSS 的 right/top 转成 left/top 数值坐标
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
  function stepTom(shakeX,shakeY){
    for(var i=0;i<tomState.length;i++){
      var t=tomState[i];
      // 回到原位的弹簧
      t.vx += -t.x*0.16;
      t.vy += -t.y*0.16;
      t.vx *= 0.84; t.vy *= 0.84;
      // 罐子晃动注入能量；每个番茄相位不同，显得各自翻滚
      var ph=i*1.37;
      t.vx += shakeX*(0.55+0.5*Math.sin(ph)) + (Math.random()-0.5)*Math.abs(shakeX)*0.5;
      t.vy += shakeY*(0.55+0.5*Math.cos(ph)) + (Math.random()-0.5)*Math.abs(shakeY)*0.5;
      // 待机时微微蠕动，像娃娃机里轻轻晃动
      t.vx += (Math.random()-0.5)*0.12;
      t.vy += (Math.random()-0.5)*0.12;
      t.x += t.vx; t.y += t.vy;
      // 撞罐壁反弹
      if(t.x<MINX-t.homeX){t.x=MINX-t.homeX;t.vx=-t.vx*0.55;}
      if(t.x>MAXX-t.homeX){t.x=MAXX-t.homeX;t.vx=-t.vx*0.55;}
      if(t.y<MINY-t.homeY){t.y=MINY-t.homeY;t.vy=-t.vy*0.55;}
      if(t.y>MAXY-t.homeY){t.y=MAXY-t.homeY;t.vy=-t.vy*0.55;}
      // 旋转：横向速度 + 晃动方向驱动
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
    if(toms.children.length!==tomState.length) buildState();
    var vx=jx-lastJx, vy=jy-lastJy;
    lastJx=jx; lastJy=jy;
    if(!dragging){ vx*=0.82; vy*=0.82; }
    var ax=vx-prevVx, ay=vy-prevVy;
    prevVx=vx; prevVy=vy;
    // 晃动能量主要来自加速度（突然拽动），速度带一点持续搅动
    var shakeX=ax*1.4+vx*0.12;
    var shakeY=ay*1.4+vy*0.12;
    // 罐身轻微倾斜，强化"在晃罐子"的感觉
    var tilt=Math.max(-7,Math.min(7,vx*0.18));
    j.style.transform='rotate('+tilt.toFixed(2)+'deg)';
    stepTom(shakeX,shakeY);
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
  json += "\"sound\":" + String(soundPeak) + ",";
  json += "\"noisy\":" + String(noisy ? 1 : 0);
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

// ================= 初始化 =================
void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_LDR, INPUT);
  analogReadResolution(12);

  // 舵机先占用定时器通道，避免和两个 LED 的 LEDC 通道冲突
  ledcAttach(PIN_SERVO, SERVO_FREQ, SERVO_RES);
  setFlag(false);

  ledcAttach(PIN_LED_R, 5000, 8);
  ledcAttach(PIN_LED_B, 5000, 8);
  ledcWrite(PIN_LED_R, 0);
  ledcWrite(PIN_LED_B, 0);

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
  server.begin();

  lastTick = millis();
}

void loop() {
  server.handleClient();
  handleButton();
  tick();
  updateLeds();

  // 声音改为每个 loop 都采样（与项目3一致）：旧代码每 200ms 才听一次、
  // 每次只听 40ms，剩下 160ms 是"聋"的，短促的拍手/说话很容易漏掉。
  updateSound();

  // 光敏和串口打印节流到 200ms，避免串口刷屏（网页数值由前端定时请求，不受影响）
  static unsigned long lastLdr = 0;
  if (millis() - lastLdr > 200) {
    lastLdr = millis();
    long sum = 0;
    for (int i = 0; i < 8; i++) sum += analogRead(PIN_LDR);
    lightValue = sum / 8;
    Serial.printf("Sound:%d noisy:%d\n", soundPeak, noisy ? 1 : 0);
  }
}
