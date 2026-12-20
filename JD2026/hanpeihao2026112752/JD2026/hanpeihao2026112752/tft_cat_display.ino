#include <TFT_eSPI.h>
TFT_eSPI tft = TFT_eSPI();

// 邦戈猫两个动画帧点阵（简化版，对应你图里趴在键盘上的小猫）
// 坐标基准：x=20, y=70
const int catX = 20;
const int catY = 70;

// 闲置帧
void drawCatIdle() {
  tft.fillRect(catX, catY, 200, 120, TFT_WHITE);
  // 猫轮廓
  tft.drawLine(catX+40, catY+10, catX+120, catY+10, TFT_BLACK);
  tft.drawLine(catX+30, catY+30, catX+130, catY+30, TFT_BLACK);
  tft.drawLine(catX+20, catY+50, catX+140, catY+50, TFT_BLACK);
  // 眼睛
  tft.fillCircle(catX+50, catY+40, 3, TFT_BLACK);
  tft.fillCircle(catX+100, catY+40, 3, TFT_BLACK);
  // 嘴
  tft.drawLine(catX+70, catY+55, catX+80, catY+55, TFT_BLACK);
  // 键盘
  for(int i=0;i<6;i++){
    tft.drawRect(catX+30+i*18, catY+80, 16,12, TFT_BLUE);
  }
}

// 打字敲击帧
void drawCatType() {
  drawCatIdle();
  tft.fillCircle(catX+35, catY+62, 4, TFT_PINK);
  tft.fillCircle(catX+115, catY+62, 4, TFT_PINK);
}

float cpuVal = 0;
float ramVal = 0;
int wpmVal = 0;
String timeStr = "00:00";
int catState = 0;

void setup() {
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
  tft.setTextSize(2);
  Serial.begin(115200);
}

void loop() {
  if (Serial.available() > 0) {
    String buf = Serial.readStringUntil('\n');
    int comma1 = buf.indexOf(',');
    int comma2 = buf.indexOf(',', comma1+1);
    int comma3 = buf.indexOf(',', comma2+1);
    int comma4 = buf.indexOf(',', comma3+1);
    if(comma1>0 && comma2>0 && comma3>0 && comma4>0){
      cpuVal = buf.substring(0, comma1).toFloat();
      ramVal = buf.substring(comma1+1, comma2).toFloat();
      wpmVal = buf.substring(comma2+1, comma3).toInt();
      timeStr = buf.substring(comma3+1, comma4);
      catState = buf.substring(comma4+1).toInt();
    }
  }

  tft.fillScreen(TFT_WHITE);
  tft.setTextColor(TFT_BLACK);
  tft.drawString("CPU: " + String(cpuVal, 0) + "%", 5, 5);
  tft.drawString("RAM: " + String(ramVal, 0) + "%", 5, 30);
  tft.drawString("WPM: " + String(wpmVal), 5, 55);
  tft.drawString(timeStr, 160, 5);

  if(catState == 1){
    drawCatType();
  }else{
    drawCatIdle();
  }

  delay(80);
}
