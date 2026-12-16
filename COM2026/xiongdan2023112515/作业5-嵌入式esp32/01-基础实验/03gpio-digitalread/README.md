# ESP32 DigitalRead

 * 本例用来演示digitalRead()，也就是数字读的使用方法。esp32中的数字读与arduino uno是类似的。
 * 数字读，也叫数字输入，数字采样。用来检测一个电路中，某一个点相对于地的电平高低。
 * 使用ESP32C3开发板。
 * 电路连接方式是使用一个自恢复按键开关（pushbutton)和一个3.3K电阻（其它阻值也可以，建议1K以上）串联形成一个电路。电路的一端接入GND，也就是0V。另一端接入VCC，ESP开发板上是3.3V。
 * 然后从开关和电阻连接的点，引出一个导线，接入端口2（其它端口也可以）。
 * GND ------- button ------ 电阻 ------- 3.3V
 *                      |
 *                      |
 *                   GPIO 2
 * 
 * 效果：打开串口查看器，观察数据。默认显示0或者1（如上图连接，就是1，如果互换GND和3.3V，就是0），按下按钮，数字变为0。
 * 1代表检测到电路此处电平为高电平，0代表检测到此处为低电平。
 * 
 * 函数使用方法：https://www.arduino.cc/reference/en/language/functions/digital-io/digitalread/
 * 使用开发板：ESP32C3，https://wiki.luatos.com/chips/esp32c3/board.html
 * 下载本程序到开发板上，打开串口监视器，按动开关，你将获得按键的结果。



# 电路连接

按照下面电路图连接开关外围电路。
![输入图片说明](image.png)

面包板上的电路效果  
![输入图片说明](breadcurits.png)

注意轻触开关的内部结构
![输入图片说明](pushbutton.png)

# 运行效果
 * 下载本程序到开发板上，打开串口监视器，按动开关，你将看到获得的数据。


![输入图片说明](image-serial.png)



