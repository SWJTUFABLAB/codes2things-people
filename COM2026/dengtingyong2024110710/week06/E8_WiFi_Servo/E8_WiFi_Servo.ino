#include <WiFi.h>
#include <ESP32Servo.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
WiFiServer server(80);
Servo myServo;
const int SERVO_PIN = 40;
int currentAngle = 90;

void setup() {
  Serial.begin(115200);
  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2400);
  myServo.write(currentAngle);
  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("WiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  server.begin();
  Serial.println("WebServer started");
}

void loop() {
  WiFiClient client = server.available();
  if (!client) return;
  client.setTimeout(1000);
  String request = client.readStringUntil('\n');
  request.trim();
  if (request.startsWith("GET /0 ")) currentAngle = 0;
  else if (request.startsWith("GET /90 ")) currentAngle = 90;
  else if (request.startsWith("GET /180 ")) currentAngle = 180;
  myServo.write(currentAngle);
  Serial.print("Request: "); Serial.println(request);
  Serial.print("Servo angle: "); Serial.println(currentAngle);
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html; charset=utf-8");
  client.println("Connection: close");
  client.println();
  client.println("<!DOCTYPE html><html><head>");
  client.println("<meta name='viewport' content='width=device-width, initial-scale=1'>");
  client.println("<meta charset='UTF-8'></head>");
  client.println("<body style='text-align:center;font-family:Arial'>");
  client.println("<h2>ESP32 Servo Control</h2>");
  client.print("<p>Current angle: "); client.print(currentAngle);
  client.println("&deg;</p>");
  client.println("<p><a href='/0'>0 degrees</a></p>");
  client.println("<p><a href='/90'>90 degrees</a></p>");
  client.println("<p><a href='/180'>180 degrees</a></p>");
  client.println("</body></html>");
  client.flush();
  client.stop();
}
