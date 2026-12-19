- [嵌入式开发入门 →](embedded/)
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>嵌入式开发入门 · ESP32 全流程实践</title>
<style>
  body { font-family: -apple-system, "Microsoft YaHei", "PingFang SC", sans-serif;
         max-width: 900px; margin: 0 auto; padding: 24px; line-height: 1.7; color: #222; }
  h1 { border-bottom: 3px solid #4a7cf7; padding-bottom: 8px; }
  h2 { border-left: 5px solid #4a7cf7; padding-left: 10px; margin-top: 48px; }
  h3 { margin-top: 28px; }
  img { max-width: 100%; border-radius: 8px; }
  figure { margin: 16px 0; }
  figcaption { color: #666; font-size: 14px; text-align: center; }
  table { border-collapse: collapse; width: 100%; margin: 12px 0; }
  th, td { border: 1px solid #ccc; padding: 6px 10px; text-align: left; }
  th { background: #f2f6ff; }
  pre { background: #f5f5f5; padding: 12px; overflow-x: auto; border-radius: 6px; }
  .meta { color: #666; }
  footer { margin-top: 60px; border-top: 1px solid #ddd; padding-top: 12px; color: #888; }
</style>
</head>
<body>

<h1>嵌入式开发入门 · ESP32 全流程实践</h1>
<p class="meta">作者：刘杏清 · 日期：2026-12-19 · 课程：从代码到实物（实践项目）</p >

<h2>1. 项目简介</h2>
<p>
  按二维码里的 E0~E8 任务清单，从装开发环境开始，把 ESP32 的入门实验一步步做完：
  Hello World、数字输出闪灯、按键输入、模拟输出呼吸灯、光敏电阻感光、WiFi 联网、控制舵机、WiFi 舵机。
  这一页把整条完整流程和每一步的要点都记录下来。
</p >

<h2>2. 器材清单</h2>
<table>
  <tr><th>名称</th><th>说明</th></tr>
  <tr><td>ESP32-S2 Mini v1.0</td><td>主控板，USB 供电</td></tr>
  <tr><td>USB 数据线</td><td>注意要能传数据，不是纯充电线</td></tr>
  <tr><td>面包板 + 杜邦线</td><td>一堆彩色杜邦线，接线路用</td></tr>
  <tr><td>LED 模块 / 按键模块</td><td>数字输出 / 数字输入实验</td></tr>
  <tr><td>光敏电阻模块</td><td>模拟输入实验</td></tr>
  <tr><td>舵机（SG90）</td><td>控制舵机 / WiFi 舵机实验</td></tr>
  <tr><td>电脑</td><td>装 Arduino IDE 2.x</td></tr>
</table>

<h2>3. 完整流程总览</h2>
<table>
  <tr><th>编号</th><th>小标题</th><th>做什么</th></tr>
  <tr><td>E0</td><td>Arduino + ESP32-IDF 安装配置</td><td>装 Arduino IDE、装 esp32 开发板支持包、选开发板和端口</td></tr>
  <tr><td>E1</td><td>Hello World</td><td>串口打印 hello world（串口监视器 115200）</td></tr>
  <tr><td>E2</td><td>数字输出，闪灯</td><td>digitalWrite 控制 LED 亮灭</td></tr>
  <tr><td>E3</td><td>数字输入，按键</td><td>digitalRead 读按键，按一下亮灯</td></tr>
  <tr><td>E4</td><td>模拟输出，呼吸灯</td><td>analogWrite（PWM）让灯渐渐变亮变暗</td></tr>
  <tr><td>E5</td><td>模拟输入，光敏电阻感受光</td><td>analogRead 读光敏电阻电压，光照越弱值越…</td></tr>
  <tr><td>E6</td><td>WiFi</td><td>连接 WiFi，串口打印分配的 IP</td></tr>
  <tr><td>E7</td><td>控制舵机</td><td>Servo.write() 让舵机转角度</td></tr>
  <tr><td>E8</td><td>WiFi 舵机</td><td>手机浏览器打开 ESP32 的 IP，网页点击控制舵机</td></tr>
  <tr><td>—</td><td>找不到串口？</td><td>常见问题排查（看第 5 节）</td></tr>
</table>

<h2>4. 分步记录</h2>

<h3>E0 Arduino + ESP32-IDF 安装配置</h3>
<p>
  1）安装 Arduino IDE 2.x；2）文件 → 首选项 → 开发板管理器地址加入 ESP32 的 board URL；
  3）开发板管理器搜 <code>esp32</code>，装 “esp32 by Espressif Systems”；
  4）工具 → 开发板选 ESP32S2 Dev Module，端口选装好的 USB 口；
  5）若第一次连电脑没反应，装 CH340 / CP2102 串口驱动。
</p >

<h3>E1 Hello World</h3>
<pre><code>void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.println("Hello World");
  delay(1000);
}</code></pre>

<h3>E2 数字输出，闪灯</h3>
<pre><code>#define LED_PIN 5

void setup() {
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  delay(500);
  digitalWrite(LED_PIN, LOW);
  delay(500);
}</code></pre>

<h3>E3 数字输入，按键</h3>
<pre><code>#define BTN_PIN 6
#define LED_PIN 5

void setup() {
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  if (digitalRead(BTN_PIN) == LOW) digitalWrite(LED_PIN, HIGH);
  else digitalWrite(LED_PIN, LOW);
}</code></pre>

<h3>E4 模拟输出，呼吸灯</h3>
<pre><code>#define LED_PIN 5
int level = 0, step = 5;

void setup() { pinMode(LED_PIN, OUTPUT); }

void loop() {
  analogWrite(LED_PIN, level);
  level += step;
  if (level &lt;= 0 || level &gt;= 255) step = -step;
  delay(15);
}</code></pre>

<h3>E5 模拟输入，光敏电阻感受光</h3>
<p>光敏电阻和固定电阻组成分压，光照越强电压越低。用 analogRead 读电压，再用阈值判断要不要点灯。</p >
<pre><code>int v = analogRead(A0);   // 0~4095
if (v &lt; 1500) digitalWrite(LED_PIN, HIGH);  // 暗则开灯
else digitalWrite(LED_PIN, LOW);</code></pre>

<h3>E6 WiFi</h3>
<pre><code>#include &lt;WiFi.h&gt;

void setup() {
  Serial.begin(115200);
  WiFi.begin("你的WiFi名称", "你的WiFi密码");
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println(WiFi.localIP());   // 串口会打印分到的 IP
}</code></pre>

<h3>E7 控制舵机</h3>
<pre><code>#include &lt;Servo.h&gt;
Servo s;

void setup() {
  s.attach(7);        // 信号脚接 GPIO7
  s.write(90);        // 转到 90 度
}
void loop() { s.write(0); delay(800); s.write(180); delay(800); }</code></pre>

<h3>E8 WiFi 舵机</h3>
<p>
  ESP32 连上 WiFi 后起一个网页服务（WebServer），手机连同一个 WiFi 后浏览器打开 ESP32 的 IP 地址，
  页面里放「0° / 90° / 180°」三个按钮，点一下舵机转到相应角度。
</p >

<h2>5. 找不到串口？排查</h2>
<table>
  <tr><th>症状</th><th>可能原因 / 解决</th></tr>
  <tr><td>端口列表是空的</td><td>换一根能传数据的 USB 线；装 CH340 / CP2102 驱动；换一个 USB 口</td></tr>
  <tr><td>设备管理器里有黄色感叹号</td><td>驱动没装好，重装串口驱动</td></tr>
  <tr><td>端口有但下载失败</td><td>选对开发板型号；按住 BOOT 再按 RST 进下载模式</td></tr>
  <tr><td>串口监视器没输出</td><td>波特率选 115200；关掉其他占用串口的程序；按一下 RST</td></tr>
</table>

<h2>6. 一些照片</h2>
<figure>
  <img src="images/01_dupont_wires.jpg" alt="手里抓着一把彩色杜邦线">
  <figcaption>图 1：实验前的一把彩色杜邦线</figcaption>
</figure>
<figure>
  <img src="images/02_lesson_qr.jpg" alt="E0 到 E8 的任务二维码清单">
  <figcaption>图 2：E0~E8 任务二维码清单（含“找不到串口？”）</figcaption>
</figure>

<h2>7. 心得体会</h2>
<p>
  这一轮做下来，最大的感受是「环境」本身就是第一个拦路虎：串口找不到、驱动装不上、波特率不对。
  把 E0 走通之后，后面每一步都只是接线 + 改几行代码。
  从闪灯到 WiFi 舵机，感受到从「让灯亮」到「让它在网上被控制」的跨越。
</p >

<footer>
  嵌入式开发入门 · ESP32 全流程实践 · 刘杏清 · 2026
</footer>

</body>
</html>