#include <WiFi.h>
#include <ESP32Servo.h>

Servo myservo;
const int servoPin = 5;
const char* ssid = "FAB318";
const char* password = "swjtu1896";

WiFiServer server(80);

void setup() {
  Serial.begin(115200);
  delay(1500);
  myservo.attach(servoPin,500,2500);
  myservo.write(90);

  Serial.print("连接WiFi：");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi连接成功");
  Serial.print("IP地址：");
  Serial.println(WiFi.localIP());
  server.begin();
}

void loop() {
  WiFiClient client = server.available();
  if (client) {
    String request = client.readStringUntil('\r');
    client.flush();

    if (request.indexOf("/right") != -1) {
      myservo.write(180);
    }
    if (request.indexOf("/left") != -1) {
      myservo.write(0);
    }

    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html");
    client.println("Connection: close");
    client.println();
    client.println("Click <a href=\"/right\">here</a> to turn the Servo on pin 5 right.<br>");
    client.println("Click <a href=\"/left\">here</a> to turn the Servo on pin 5 left.<br>");
    client.stop();
  }
}