#include <WiFi.h>

const char* ssid     = "FAB318";
const char* password = "swjtu1896";

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Serial.print("正在连接WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi连接成功！");
  Serial.print("开发板IP地址：");
  Serial.println(WiFi.localIP());
}

void loop() {

}