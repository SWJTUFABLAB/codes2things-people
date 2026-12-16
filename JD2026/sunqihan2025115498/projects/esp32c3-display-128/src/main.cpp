#include <WiFi.h>
#include <pic_1.h>
#include <pic_2.h>
#include <pic_3.h>
#include <pic_4.h>
#include <TFT_eSPI.h>
#include <CST816S.h>
#include "esp32-hal-cpu.h"

CST816S touch(4, 5, 13, 10); // sda, scl, rst, irq

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite sprite = TFT_eSprite(&tft);
const uint16_t *images[] = {pic_1,pic_2,pic_3,pic_4};
void setup(void)
{
	Serial.begin(115200);
	// setCpuFrequencyMhz(240);
	WiFi.mode(WIFI_OFF);
	tft.begin(); // 屏幕初始化
	tft.setRotation(0);
	tft.fillScreen(TFT_BLACK);
	tft.pushImage(0,0,240,285,images[0]);
	touch.begin();

	Serial.print(touch.data.version);
	Serial.print("\t");
	Serial.print(touch.data.versionInfo[0]);
	Serial.print("-");
	Serial.print(touch.data.versionInfo[1]);
	Serial.print("-");
	Serial.println(touch.data.versionInfo[2]);

}
void showImage(int imageIndex){
	tft.pushImage(0,0,240,285,images[imageIndex]);
}

void loop(void)
{

	static int index = 0;
	if (touch.available())
	{
		Serial.print(touch.gesture());
		Serial.print("\t");
		Serial.print(touch.data.points);
		Serial.print("\t");
		Serial.print(touch.data.event);
		if (touch.gesture()=="SWIPE RIGHT")
		{
			if (index > 0)
			{
				index -=1;
				showImage(index);
			}
			
		}
		else if (touch.gesture()=="SWIPE LEFT")
		{
			if (index < sizeof(images))
			{
				index +=1;
				showImage(index);
			}
		}
		
		Serial.print("\t");
		Serial.printf("x=%d",240-touch.data.x);
		Serial.print("\t");
		Serial.printf("y=%d",touch.data.y);
		Serial.println();
	}
	sleep(1);
}