#include <Adafruit_NeoPixel.h>
#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"

#define debug Serial
#define LED_PIN A3     // 控制灯带的引脚
#define NUM_PIXELS 8  // 灯带上 LED 的数量
Adafruit_NeoPixel strip(NUM_PIXELS, LED_PIN, NEO_GRB + NEO_KHZ800);
MAX30105 particleSensor;
extern int S_AND_X;
void setup() {
  debug.begin(9600);
  debug.println("MAX30105 Basic Readings Example");

  strip.begin();
  strip.show();  // 清除所有灯光
  // Initialize sensor
  if (particleSensor.begin() == false) {
    debug.println("MAX30105 was not found. Please check wiring/power. ");
    while (1)
      ;
  }

  particleSensor.setup();  //Configure sensor. Use 6.4mA for LED drive
}
int lium = 0;
uint32_t old_timee = 0;
void loop() {


  int32_t ir_val = particleSensor.getIR();
  if (ir_val > 5000) {
    bool beatNow = checkForBeat(ir_val);
    if (beatNow) debug.println(">>> BEAT <<<");
    if (S_AND_X == 1) {
      
      for (int i = 0; i < NUM_PIXELS; i++) {
        // 设置每个像素的颜色：HSV色彩模式（32768对应紫色，饱和度255，亮度128）
        strip.setPixelColor(i, strip.ColorHSV(32768, 255, lium));
      }
      strip.show();  // 刷新灯带，显示设置的颜色
      lium += 8;
       if(lium>=255){
        lium=255;
      }
      
    
    } else if (S_AND_X == 2) {
      
      
      for (int i = 0; i < NUM_PIXELS; i++) {
        // 设置每个像素的颜色：HSV色彩模式（32768对应紫色，饱和度255，亮度128）
        strip.setPixelColor(i, strip.ColorHSV(32768, 255, lium));
      }
      strip.show();  // 刷新灯带，显示设置的颜色
      lium -= 12;
      if(lium<=0){
        lium=0;
      }
      
     
    }
  } else {
    S_AND_X = 0;
    lium = 0;
    for (int i = 0; i < NUM_PIXELS; i++) {
      // 设置每个像素的颜色：HSV色彩模式（32768对应紫色，饱和度255，亮度128）
      strip.setPixelColor(i, strip.ColorHSV(32768, 255, lium));
    }
    strip.show();  // 刷新灯带，显示设置的颜色
  }
 if(millis()-old_timee>100){
   old_timee = millis();
 debug.print("IR=");
 debug.print(ir_val);
 debug.print("  L=");
 debug.print(lium);
 debug.print("  S=");
 debug.println(S_AND_X);

 }
   
  // debug.print();
  //debug.println();
  //delay(10);
}
