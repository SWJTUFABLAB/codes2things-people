// V4.1 | LOLIN S2 Mini. DRY CONTACTS ONLY. No 5V signal on a GPIO.
// GPIO5 -> right switch NO. GPIO7 -> relay NO. Both COM -> GND.
// Optional SSD1306 I2C (128 x 64) SDA 33, SCL 35. No external library.
// 来源：小组期末项目报告 TrayReport.docx 附录 A1 + A2（V4.1 原件）
#include <Arduino.h>
#include <Wire.h>
#define OLED_ON 1
constexpr int SEAT=5, METAL=7, LEDPIN=15;
uint8_t addr=0;
int sample=-1, lastShown=-1, drawn=-1;
uint32_t changed=0,lastLog=0,lastDraw=0;
bool ready=false;
const char* label[]={"RESET","WAIT","METAL ONLY","CHECK","STOP","PASS"};

// A-Z then 0 and 1, column data.
const uint8_t glyph[][5]={
{126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
{127,2,4,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
{62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
{63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
{7,8,112,8,7},{97,81,73,69,67},{62,81,73,69,62},{0,66,127,64,0}};

bool cmd(const uint8_t *d,size_t n){
 Wire.beginTransmission(addr); Wire.write((uint8_t)0);Wire.write(d,n);
 return Wire.endTransmission()==0;
}

void initScreen(){
#if OLED_ON
 Wire.begin(33,35,100000);Wire.setTimeOut(30);
 for(int a=60;a<=61;++a){Wire.beginTransmission(a);if(Wire.endTransmission()==0){addr=a;break;}}
 if(!addr)return;
 const uint8_t init[]={0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,0x20,0,0xa1,0xc8,0xda,0x12,0x81,0x7f,0xd9,0xf1,0xdb,0x40,0xa4,0xa6,0xaf};
 if(!cmd(init,sizeof(init)))addr=0;
#endif
}

uint8_t frame[1024];

void words(int x,int y,const char* p,int scale){
 while(*p){
 char ch=*p++;int k=ch>='A'&&ch<='Z'?ch-'A':(ch=='0'||ch=='1'?26+ch-'0':-1);
 if(k>=0)for(int i=0;i<5*scale;i++)for(int j=0;j<7*scale;j++)
 if(x+i<128&&y+j<64&&(glyph[k][i/scale]&(1<<(j/scale))))
   frame[(y+j)/8*128+x+i]|=1<<((y+j)%8);
 x+=6*scale;
 }
}

void showScreen(int s,int bits){
 if(!addr)return;
 memset(frame,0,sizeof(frame));
 words(1,1,"TRAY GUARD",1);words(1,17,label[s],2);
 words(1,43,bits&1?"SEAT  1":"SEAT  0",1);
 words(1,55,bits&2?"METAL 1":"METAL 0",1);
 const uint8_t window[]={0x21,0,127,0x22,0,7};
 if(!cmd(window,6)){addr=0;return;}
 for(int i=0;i<1024;i+=16){Wire.beginTransmission(addr);Wire.write((uint8_t)0x40);
 Wire.write(frame+i,16);if(Wire.endTransmission()!=0){addr=0;return;}}
}

int decide(int b,uint32_t age){
 if(b==0&&age>=300)ready=true;
 if(!ready)return 0;
 if(age<40)return 3;
 if(!(b&1))return b==0?1:2;
 if(age<350)return 3;
 return b==3?5:4;
}

void setup(){
 pinMode(SEAT,INPUT_PULLUP);pinMode(METAL,INPUT_PULLUP);
 pinMode(LEDPIN,OUTPUT); digitalWrite(LEDPIN,LOW);
 Serial.begin(115200);delay(150);initScreen();
}

void loop(){
 uint32_t now=millis();
 int b=(digitalRead(SEAT)==LOW?1:0)|(digitalRead(METAL)==LOW?2:0);
 if(b!=sample){sample=b;changed=now;}
 int s=decide(b,now-changed);
 digitalWrite(LEDPIN,(s==5 || (s==4 && ((now/250)%2)==1)) ? HIGH : LOW);
 if(s!=lastShown||now-lastLog>=600){
 Serial.printf("SEAT=%d METAL=%d %s OLED=0x%02X\n",b&1,(b>>1)&1,label[s],addr);lastLog=now;
 }
 if(addr&&((s*4+b!=drawn&&now-changed>=40)||now-lastDraw>=800)){
 showScreen(s,b);drawn=s*4+b;lastDraw=now;
 }
 lastShown=s;delay(5);
}
