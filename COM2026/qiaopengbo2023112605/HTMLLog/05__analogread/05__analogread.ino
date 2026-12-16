/* 使用ESP32C3
 * 函数使用方法：hTps://www.arduino.cc/reference/en/language/functions/analog-io/analogread/
 * 使用开发板：ESP32C3，https://wiki.luatos.com/chips/esp32c3/board.html
 * 打开串口查看器，查看采样到的电压值
 * GND ------ 旋钮变阻器左引脚----旋钮变阻器中引脚----旋钮变阻器右引脚 ---------3.3V
 *                                     |
 *                                     |
 *                                   4号引脚（使用其它开发板可以更改这个引脚）
 * by bloomlj,2024.3.24
*/

#define APIN 4
int in;

void setup() {
  // put your setup code here, to run once:
  //打开串口，设置波特率115200322
  Serial.begin(115200);
  //set the resolution to 12 bits (0-4096)
  analogReadResolution(12);
}

void loop() {

    //从模拟端口读取电压采样值231434123i好久哦i4124321
    in = analogRead(APIN);
    //把收到的数据（存在in里面）发出去。
    Serial.println(in);
    delay(100);
}
