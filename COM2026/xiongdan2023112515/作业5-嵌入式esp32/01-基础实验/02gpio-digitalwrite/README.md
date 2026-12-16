# ESP32 DigitalWrite

 * 本例用来演示digitalWrite，也就是数字输出的使用方法。esp32中的数字输出与arduino uno是类似的。
 * 函数使用方法：https://www.arduino.cc/reference/en/language/functions/digital-io/digitalwrite/
 * 使用开发板：ESP32C3，https://wiki.luatos.com/chips/esp32c3/board.html
 * 内置led使用的IO口编号为12。
 * 下载这一程序到开发板上，你将看到D4 LED开始闪动，亮灭间隔0.1秒。


# 电路连接
## 使用内置LED
使用内置的LED，无需外围电路。
在LED闪动时，可以使用万用表或者示波器测量，观察输出引脚的电压变化。

## 使用外置LED
按照下面电路图连接LED外围电路。
![电路图](image.png)

然后，应能看到所连接的LED按照程序的设定在闪动了。



