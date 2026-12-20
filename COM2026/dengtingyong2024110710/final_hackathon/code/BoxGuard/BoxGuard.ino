
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

// ==================== 硬件引脚 ====================

const int LIGHT_PIN = 5;
const int LED_PIN = 16;
const int BUTTON_PIN = 11;

// ==================== WiFi配置 ====================

const char* SSID = "BoxGuard";
const char* PASSWORD = "boxguard123";

WebServer server(80);
Preferences prefs;

// ==================== 系统变量 ====================

int closedADC = 2200;
int openADC = 4000;
int adc = 0;

int sampleClosed = -1;
int sampleOpen = -1;

unsigned long alarmSeconds = 5;
unsigned long openedAt = 0;
unsigned long lastTick = 0;
unsigned long candidateAt = 0;
unsigned long lastPrinted = 0;

uint64_t totalMs = 0;
unsigned long openCount = 0;

bool isOpen = false;
bool muted = false;
bool candidate = false;
bool initialized = false;

bool rawButton = HIGH;
bool stableButton = HIGH;

unsigned long buttonAt = 0;

// ==================== 手机网页 ====================

const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>BoxGuard 盒卫</title>

<style>
* {
    box-sizing: border-box;
}

body {
    margin: 0;
    background: #eef2f7;
    color: #18263b;
    font-family: Arial, sans-serif;
}

main {
    max-width: 650px;
    margin: auto;
    padding: 16px;
}

header {
    background: #243d60;
    color: white;
    padding: 24px;
    border-radius: 18px;
}

h1 {
    margin: 0;
    font-size: 30px;
}

h2 {
    font-size: 18px;
}

section {
    background: white;
    border-radius: 15px;
    padding: 16px;
    margin: 14px 0;
    box-shadow: 0 2px 8px #0001;
}

.grid {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 12px;
}

.tile {
    background: #f2f5fa;
    padding: 12px;
    border-radius: 10px;
}

.value {
    font-size: 24px;
    font-weight: bold;
    margin-top: 8px;
}

button {
    background: #315c92;
    color: white;
    border: none;
    border-radius: 9px;
    padding: 12px;
    margin: 5px 2px;
    font-size: 15px;
    cursor: pointer;
}

button:active {
    background: #243d60;
}

input {
    width: 90px;
    padding: 10px;
    border: 1px solid #aaa;
    border-radius: 8px;
    font-size: 16px;
}

small {
    color: #62748a;
}

#msg {
    min-height: 24px;
    color: #315c92;
    font-weight: bold;
}

.alarm {
    color: #c62828;
}

.ok {
    color: #207a52;
}

.footer {
    text-align: center;
    color: #62748a;
    font-size: 13px;
    padding: 15px;
}
</style>
</head>

<body>

<main>

<header>
    <h1>BoxGuard 盒卫</h1>
    <p>智能储物盒超时提醒系统</p>
    <span id="connection">正在连接设备...</span>
</header>

<section>
    <h2>实时监测</h2>

    <div class="grid">

        <div class="tile">
            盒盖状态
            <div class="value" id="state">--</div>
        </div>

        <div class="tile">
            报警状态
            <div class="value" id="alarm">--</div>
        </div>

        <div class="tile">
            当前开启时长
            <div class="value" id="elapsed">--</div>
        </div>

        <div class="tile">
            光照 ADC
            <div class="value" id="adc">--</div>
        </div>

    </div>

    <br>

    <button onclick="act('/mute')">
        解除本次报警
    </button>
</section>

<section>
    <h2>使用统计</h2>

    <div class="grid">

        <div class="tile">
            开启次数
            <div class="value" id="count">--</div>
        </div>

        <div class="tile">
            累计开启时长
            <div class="value" id="total">--</div>
        </div>

    </div>

    <br>

    <button onclick="if(confirm('确认清零统计？')) act('/reset')">
        清零统计
    </button>

    <br>

    <small>统计数据为本次通电期间的数据。</small>
</section>

<section>
    <h2>超时报警设置</h2>

    <input
        id="seconds"
        type="number"
        min="1"
        max="3600"
        value="5"
    >

    秒

    <button onclick="saveSetting()">
        保存设置
    </button>

    <p>
        当前报警时间：
        <span id="limit">--</span>
        秒
    </p>
</section>

<section>
    <h2>光照自动标定</h2>

    <p>
        先关闭盒盖并采集，再打开盒盖并采集，
        最后点击应用标定。
    </p>

    <button onclick="act('/cal/closed')">
        1. 采集闭盖光照
    </button>

    <button onclick="act('/cal/open')">
        2. 采集开盖光照
    </button>

    <button onclick="act('/cal/apply')">
        3. 应用标定
    </button>

    <p>
        待应用闭盖值：
        <span id="sc">--</span>
    </p>

    <p>
        待应用开盖值：
        <span id="so">--</span>
    </p>

    <p>
        当前闭盖标定：
        <span id="cc">--</span>
    </p>

    <p>
        当前开盖标定：
        <span id="oc">--</span>
    </p>

    <small>
        开盖和闭盖的ADC差值至少应为150。
    </small>
</section>

<p id="msg"></p>

<div class="footer">
    BoxGuard 智能储物盒 · ESP32-S2
</div>

</main>

<script>

const el = id => document.getElementById(id);

let first = true;
let busy = false;

async function refresh() {

    if (busy) {
        return;
    }

    busy = true;

    try {

        const response = await fetch(
            '/status',
            {cache: 'no-store'}
        );

        if (!response.ok) {
            throw Error();
        }

        const d = await response.json();

        el('connection').textContent = '设备已连接';

        el('state').textContent =
            d.open ? '已打开' : '已关闭';

        el('alarm').textContent =
            d.alarm ? '超时报警' :
            d.muted ? '已消警' : '正常';

        el('alarm').className =
            'value ' + (d.alarm ? 'alarm' : 'ok');

        el('elapsed').textContent =
            d.elapsed.toFixed(1) + ' s';

        el('adc').textContent = d.adc;

        el('count').textContent =
            d.count + ' 次';

        el('total').textContent =
            d.total.toFixed(1) + ' s';

        el('limit').textContent = d.limit;

        el('cc').textContent = d.closedADC;
        el('oc').textContent = d.openADC;

        el('sc').textContent =
            d.sampleClosed < 0 ?
            '未采集' : d.sampleClosed;

        el('so').textContent =
            d.sampleOpen < 0 ?
            '未采集' : d.sampleOpen;

        if (first) {
            el('seconds').value = d.limit;
            first = false;
        }

    } catch (e) {

        el('connection').textContent =
            '连接中断，请检查WiFi';

    } finally {

        busy = false;

    }
}

async function act(url) {

    try {

        const response = await fetch(
            url,
            {method: 'POST'}
        );

        el('msg').textContent =
            await response.text();

    } catch (e) {

        el('msg').textContent =
            '操作失败，请检查网络连接';

    }

    refresh();
}

function saveSetting() {

    const seconds = el('seconds').value;

    act(
        '/setting?seconds=' +
        encodeURIComponent(seconds)
    );
}

refresh();

setInterval(refresh, 500);

</script>

</body>
</html>
)HTML";

// ==================== 函数声明 ====================

int readLight(int n = 16);

bool alarming(unsigned long now);

void updateState(unsigned long now);

void reply(int code, const char* msg);

void setup();

void loop();

// ==================== 光敏电阻采样 ====================

int readLight(int n) {

    long sum = 0;

    for (int i = 0; i < n; i++) {

        sum += analogRead(LIGHT_PIN);

        delay(2);
    }

    return sum / n;
}

// ==================== 判断报警状态 ====================

bool alarming(unsigned long now) {

    return isOpen &&
           !muted &&
           (now - openedAt >= alarmSeconds * 1000UL);
}

// ==================== 更新系统状态 ====================

void updateState(unsigned long now) {

    // 累计开启时间

    if (isOpen) {

        totalMs += (unsigned long)(now - lastTick);
    }

    lastTick = now;

    // 根据标定值计算双阈值

    int span = abs(openADC - closedADC);

    int mid = (openADC + closedADC) / 2;

    int h = max(20, span / 10);

    bool brighter = openADC > closedADC;

    bool next = isOpen;

    // 首次初始化

    if (!initialized) {

        if (brighter) {

            next = adc >= mid;

        } else {

            next = adc <= mid;
        }

        initialized = true;

        candidate = next;

        candidateAt = now;
    }

    // 开盖时光照更强

    else if (brighter) {

        if (adc >= mid + h) {

            next = true;

        } else if (adc <= mid - h) {

            next = false;
        }
    }

    // 兼容开盖时光照更弱的情况

    else {

        if (adc <= mid - h) {

            next = true;

        } else if (adc >= mid + h) {

            next = false;
        }
    }

    // 状态稳定性判断

    if (next != candidate) {

        candidate = next;

        candidateAt = now;
    }

    // 持续250毫秒才确认状态变化

    if (candidate != isOpen &&
        now - candidateAt >= 250) {

        isOpen = candidate;

        muted = false;

        if (isOpen) {

            openedAt = now;

            openCount++;
        }
    }

    // ==================== 按键消抖 ====================

    bool b = digitalRead(BUTTON_PIN);

    if (b != rawButton) {

        rawButton = b;

        buttonAt = now;
    }

    if (b != stableButton &&
        now - buttonAt >= 35) {

        stableButton = b;

        // 按下按键，解除当前报警

        if (b == LOW && alarming(now)) {

            muted = true;

            Serial.println("Button: Alarm muted");
        }
    }

    // ==================== LED控制 ====================

    if (!isOpen) {

        // 盒盖关闭：LED熄灭

        digitalWrite(LED_PIN, LOW);
    }

    else if (alarming(now)) {

        // 超时报警：每250毫秒切换一次

        if ((now / 250) % 2) {

            digitalWrite(LED_PIN, HIGH);

        } else {

            digitalWrite(LED_PIN, LOW);
        }
    }

    else {

        // 正常开启或已经消警：LED常亮

        digitalWrite(LED_PIN, HIGH);
    }
}

// ==================== 网页响应函数 ====================

void reply(int code, const char* msg) {

    server.send(
        code,
        "text/plain; charset=utf-8",
        msg
    );
}

// ==================== 初始化 ====================

void setup() {

    Serial.begin(115200);

    analogReadResolution(12);

    pinMode(LIGHT_PIN, INPUT);

    pinMode(LED_PIN, OUTPUT);

    pinMode(BUTTON_PIN, INPUT_PULLUP);

    digitalWrite(LED_PIN, LOW);

    // ==================== 读取保存的参数 ====================

    prefs.begin("boxguard", false);

    closedADC = prefs.getInt("closed", 2200);

    openADC = prefs.getInt("open", 4000);

    alarmSeconds = prefs.getUInt("seconds", 5);

    if (abs(openADC - closedADC) < 150) {

        closedADC = 2200;

        openADC = 4000;
    }

    if (alarmSeconds < 1 || alarmSeconds > 3600) {

        alarmSeconds = 5;
    }

    // ==================== 创建WiFi热点 ====================

    WiFi.mode(WIFI_AP);

    if (!WiFi.softAP(SSID, PASSWORD)) {

        Serial.println("AP start failed");
    }

    // ==================== 网页首页 ====================

    server.on("/", HTTP_GET, []() {

        server.send_P(
            200,
            "text/html; charset=utf-8",
            PAGE
        );
    });

    // ==================== 实时状态接口 ====================

    server.on("/status", HTTP_GET, []() {

        unsigned long now = millis();

        String s = "{";

        s += "\"open\":";
        s += isOpen ? "true" : "false";

        s += ",\"alarm\":";
        s += alarming(now) ? "true" : "false";

        s += ",\"muted\":";
        s += muted ? "true" : "false";

        s += ",\"elapsed\":";
        s += String(
            isOpen ? (now - openedAt) / 1000.0 : 0.0,
            1
        );

        s += ",\"total\":";
        s += String((double)totalMs / 1000.0, 1);

        s += ",\"count\":";
        s += String(openCount);

        s += ",\"adc\":";
        s += String(adc);

        s += ",\"limit\":";
        s += String(alarmSeconds);

        s += ",\"closedADC\":";
        s += String(closedADC);

        s += ",\"openADC\":";
        s += String(openADC);

        s += ",\"sampleClosed\":";
        s += String(sampleClosed);

        s += ",\"sampleOpen\":";
        s += String(sampleOpen);

        s += "}";

        server.sendHeader(
            "Cache-Control",
            "no-store"
        );

        server.send(
            200,
            "application/json",
            s
        );
    });

    // ==================== 网页消警 ====================

    server.on("/mute", HTTP_POST, []() {

        if (alarming(millis())) {

            muted = true;

            reply(200, "本次报警已解除");

        } else {

            reply(200, "当前没有超时报警");
        }
    });

    // ==================== 清零统计 ====================

    server.on("/reset", HTTP_POST, []() {

        totalMs = 0;

        openCount = 0;

        lastTick = millis();

        reply(
            200,
            "统计已清零，当前开盖计时继续"
        );
    });

    // ==================== 设置报警时间 ====================

    server.on("/setting", HTTP_POST, []() {

        String v = server.arg("seconds");

        if (!v.length()) {

            reply(400, "请输入1至3600秒");

            return;
        }

        for (unsigned int i = 0; i < v.length(); i++) {

            if (v[i] < '0' || v[i] > '9') {

                reply(400, "请输入整数秒");

                return;
            }
        }

        long n = v.toInt();

        if (n < 1 || n > 3600) {

            reply(400, "请输入1至3600秒");

            return;
        }

        alarmSeconds = n;

        prefs.putUInt(
            "seconds",
            alarmSeconds
        );

        reply(200, "报警时间已保存");
    });

    // ==================== 采集闭盖光照 ====================

    server.on("/cal/closed", HTTP_POST, []() {

        sampleClosed = readLight(64);

        reply(200, "闭盖光照已采集");
    });

    // ==================== 采集开盖光照 ====================

    server.on("/cal/open", HTTP_POST, []() {

        sampleOpen = readLight(64);

        reply(200, "开盖光照已采集");
    });

    // ==================== 应用自动标定 ====================

    server.on("/cal/apply", HTTP_POST, []() {

        if (sampleClosed < 0 ||
            sampleOpen < 0 ||
            abs(sampleOpen - sampleClosed) < 150) {

            reply(
                400,
                "请完成两次采集，光照差至少150"
            );

            return;
        }

        closedADC = sampleClosed;

        openADC = sampleOpen;

        prefs.putInt(
            "closed",
            closedADC
        );

        prefs.putInt(
            "open",
            openADC
        );

        initialized = false;

        muted = false;

        reply(200, "标定已保存并应用");
    });

    // ==================== 启动网页服务器 ====================

    server.begin();

    lastTick = millis();

    Serial.println();
    Serial.println("==============================");
    Serial.println("BoxGuard System Started");
    Serial.println("==============================");

    Serial.print("WiFi Name: ");
    Serial.println(SSID);

    Serial.print("WiFi Password: ");
    Serial.println(PASSWORD);

    Serial.print("BoxGuard IP: ");
    Serial.println(WiFi.softAPIP());

    Serial.print("Closed ADC: ");
    Serial.println(closedADC);

    Serial.print("Open ADC: ");
    Serial.println(openADC);

    Serial.print("Alarm Seconds: ");
    Serial.println(alarmSeconds);

    Serial.println("==============================");
}

// ==================== 主循环 ====================

void loop() {

    // 采集光照数据

    adc = readLight();

    // 获取当前时间

    unsigned long now = millis();

    // 更新盒盖、按键和LED状态

    updateState(now);

    // 处理手机网页请求

    server.handleClient();

    // 每500毫秒输出一次运行状态

    if (now - lastPrinted >= 500) {

        lastPrinted = now;

        Serial.print("ADC: ");
        Serial.print(adc);

        Serial.print(" | Button: ");
        Serial.print(stableButton);

        Serial.print(" | State: ");
        Serial.print(
            isOpen ? "OPEN" : "CLOSED"
        );

        Serial.print(" | Alarm: ");
        Serial.print(
            alarming(now) ? "ON" : "OFF"
        );

        Serial.print(" | Muted: ");
        Serial.print(
            muted ? "YES" : "NO"
        );

        Serial.print(" | Count: ");
        Serial.print(openCount);

        Serial.print(" | Total: ");
        Serial.print(
            (double)totalMs / 1000.0,
            1
        );

        Serial.println(" s");
    }
}
