/* E8：WiFi 控制舵机
 * 板子：LOLIN S2 Mini（ESP32-S2）
 * 接线：舵机 信号（橙/黄）→ GPIO5
 *       舵机 电源（红）  → 5V
 *       舵机 地（棕/黑）  → GND
 *
 * 用法：串口打印出 IP，浏览器打开 http://<IP>
 *       /L 转到 0°，/M 停在中位 90°，/R 转到 180°
 */
#include <WiFi.h>

const char *ssid = "你的WiFi名称";
const char *password = "********";   // 公开仓库里不写真实密码

const int SERVO_PIN = 5;
const int PWM_FREQ  = 50;     // 舵机 50Hz
const int PWM_RES   = 12;     // 12 位，占空比 0~4095

NetworkServer server(80);
int angle = 90;               // 当前角度，页面上要显示

int angleToDuty(int a) {
  float pulse = 0.5 + a / 180.0 * 2.0;      // 0.5~2.5ms
  return (int)(4096.0 * pulse / 20.0);      // 周期 20ms
}

void servoTo(int a) {
  angle = a;
  ledcWrite(SERVO_PIN, angleToDuty(a));
  Serial.printf("servo -> %d 度, duty=%d\n", a, angleToDuty(a));
}

void setup() {
  Serial.begin(115200);
  ledcAttach(SERVO_PIN, PWM_FREQ, PWM_RES);
  servoTo(90);                              // 上电先回中位

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());           // 这个地址拿去浏览器打开
  server.begin();
}

void loop() {
  NetworkClient client = server.accept();
  if (!client) return;

  String line = "";
  while (client.connected()) {
    if (!client.available()) continue;
    char c = client.read();
    Serial.write(c);

    if (c == '\n') {
      if (line.length() == 0) {              // 空行 = 请求头结束，回页面
        client.println("HTTP/1.1 200 OK");
        client.println("Content-type:text/html; charset=utf-8");
        client.println();
        client.print("<h2>Servo ");
        client.print(angle);
        client.print(" 度</h2>");
        client.println("<a href=\"/L\">左端 0 度</a><br>");
        client.println("<a href=\"/M\">中位 90 度</a><br>");
        client.println("<a href=\"/R\">右端 180 度</a><br>");
        client.println();
        break;
      }
      line = "";
    } else if (c != '\r') {
      line += c;
    }

    if (line.endsWith("GET /L")) servoTo(0);
    if (line.endsWith("GET /M")) servoTo(90);
    if (line.endsWith("GET /R")) servoTo(180);
  }
  client.stop();
  Serial.println("Client Disconnected.");
}
