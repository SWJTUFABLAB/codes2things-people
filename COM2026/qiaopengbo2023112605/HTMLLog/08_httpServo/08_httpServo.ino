/*
WiFi Web Server Servo
modified for esp32s2 mini from esp32 example simple web server
bloomlj
codes2things team
2025.11.26


 通过wifi来远程操控舵机的一个示例。是讲wifi控制LED和PWM控制舵机示例合并修改而成。

 效果：
 http://ESP32的IP地址/R 向右旋转
 http://ESP32的IP地址/L 向左旋转

 电路:
 * 舵机的PWM接端口5
 */

#include <WiFi.h>

//此处设置WIFI热点的名字和密码。

const char *ssid = "dvrcdcdvdv";
const char *password = "qwertyui";

NetworkServer server(80);

// use 12 bit precission for LEDC timer
#define LEDC_TIMER_12_BIT  12

// use 5000 Hz as a LEDC base frequency
#define LEDC_BASE_FREQ     50

// 设置舵机的端口号
#define SERVO_PIN            5



void setup() {
  Serial.begin(115200);
  // Setup timer and attach timer to a led pin 设置定时器，提供IO口、频率、定时器精度
  ledcAttach(SERVO_PIN, LEDC_BASE_FREQ, LEDC_TIMER_12_BIT);

  delay(10);

  // We start by connecting to a WiFi network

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
  NetworkClient client = server.accept();  // listen for incoming clients

  if (client) {                     // if you get a client,
    Serial.println("New Client.");  // print a message out the serial port
    String currentLine = "";        // make a String to hold incoming data from the client
    while (client.connected()) {    // loop while the client's connected
      if (client.available()) {     // if there's bytes to read from the client,
        char c = client.read();     // read a byte, then
        Serial.write(c);            // print it out the serial monitor
        if (c == '\n') {            // if the byte is a newline character

          // if the current line is blank, you got two newline characters in a row.
          // that's the end of the client HTTP request, so send a response:
          if (currentLine.length() == 0) {
            // HTTP headers always start with a response code (e.g. HTTP/1.1 200 OK)
            // and a content-type so the client knows what's coming, then a blank line:
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println();

            // the content of the HTTP response follows the header:
            client.print("2023112605qpb");
            client.print("Click <a href=\"/R\">here</a> to turn the Servo on pin 5 right.<br>");
            client.print("Click <a href=\"/L\">here</a> to turn the Servo on pin 5 left.<br>");

            // The HTTP response ends with another blank line:
            client.println();
            // break out of the while loop:
            break;
          } else {  // if you got a newline, then clear currentLine:
            currentLine = "";
          }
        } else if (c != '\r') {  // if you got anything else but a carriage return character,
          currentLine += c;      // add it to the end of the currentLine
        }

        // Check to see if the client request was "GET /H" or "GET /L":
        if (currentLine.endsWith("GET /R")) {
            int duty0 = 4096*0.5/20;
            ledcWrite(SERVO_PIN, duty0);
        }
        if (currentLine.endsWith("GET /L")) {
            int duty180 = 4096*2.5/20;
            ledcWrite(SERVO_PIN, duty180);
        }
      }
    }
    // close the connection:
    client.stop();
    Serial.println("Client Disconnected.");
  }
}
