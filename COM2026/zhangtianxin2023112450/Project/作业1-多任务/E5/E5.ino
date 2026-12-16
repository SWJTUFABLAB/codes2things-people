/* 原始例程针对 ESP32C3，by bloomlj, 2024.3.24
 * 函数使用方法：https://www.arduino.cc/reference/en/language/functions/analog-io/analogread/
 * 原开发板：ESP32C3，https://wiki.luatos.com/chips/esp32c3/board.html
 *
 * 本版本已改为 LOLIN S2 Mini（ESP32-S2）：
 *   - S2 的 ADC1 只有 GPIO1~GPIO10，原例程用的 4 号引脚在 S2 上虽可用，
 *     但为与接线一致，这里改用 GPIO3（S2 上为 ADC1_CH2）。
 *   - S2 Mini 没有 USB 转串口芯片，串口输出依赖固件自带的 USB CDC，
 *     烧录后端口消失、串口无输出时先按 BOOT + RST 救回端口。
 *
 * 接线：GND --- 旋钮变阻器左引脚 --- 旋钮变阻器中引脚 --- 旋钮变阻器右引脚 --- 3.3V
 *                                     |
 *                                   3号引脚
 *
 * 打开串口查看器（115200），查看采样到的 0~4095 原始值。
*/

#define APIN 3
int in;

void setup() {
  // put your setup code here, to run once:
  //打开串口，设置波特率115200322
  Serial.begin(115200);
  //set the resolution to 12 bits (0-4096)
  analogReadResolution(12);
}

void loop() {

    //从模拟端口读取电压采样值231434123i  i4124321
    in = analogRead(APIN);
    //把收到的数据（存在in里面）发出去。
    Serial.println(in);
    delay(100);
}
