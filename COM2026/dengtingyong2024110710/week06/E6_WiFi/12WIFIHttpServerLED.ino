/*
 * WiFi Web Server LED Blink
 * Original example adapted for ESP32-S2 Mini by codes2things / bloomlj, 2025-02-15.
 * Source: https://gitee.com/zaoyige/tryesp32/blob/master/12WIFIHttpServerLED/12WIFIHttpServerLED.ino
 * The original sketch's prose says pin 5, but the actual code uses GPIO15.
 * WiFi credentials intentionally replaced with placeholders before publication.
 */
#include <WiFi.h>

const char *ssid = "YOUR_2_4GHZ_WIFI_SSID";
const char *password = "YOUR_WIFI_PASSWORD";
NetworkServer server(80);

void setup() {
  Serial.begin(115200);
  pinMode(15, OUTPUT);
  delay(10);
  Serial.println();
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected.");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
  server.begin();
}

void loop() {
  NetworkClient client = server.accept();
  if (client) {
    Serial.println("New Client.");
    String currentLine = "";
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        Serial.write(c);
        if (c == '\n') {
          if (currentLine.length() == 0) {
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println();
            client.print("Click <a href=\"/H\">here</a> to turn the LED on pin 5 on.<br>");
            client.print("Click <a href=\"/L\">here</a> to turn the LED on pin 5 off.<br>");
            client.println();
            break;
          } else {
            currentLine = "";
          }
        } else if (c != '\r') {
          currentLine += c;
        }
        if (currentLine.endsWith("GET /H")) {
          digitalWrite(15, HIGH);
        }
        if (currentLine.endsWith("GET /L")) {
          digitalWrite(15, LOW);
        }
      }
    }
    client.stop();
    Serial.println("Client Disconnected.");
  }
}
