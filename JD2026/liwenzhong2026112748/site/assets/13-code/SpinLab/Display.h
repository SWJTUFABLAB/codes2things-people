#include "Glyphs.h"
uint8_t frame[1024],oled=0;
bool block(byte prefix,const byte* d,int n){
 Wire.beginTransmission(0x3c);Wire.write(prefix);Wire.write(d,n);return Wire.endTransmission()==0;
}
void bitmap(int x,int y,int w,int h,const byte*d){
 for(int i=0;i<w*h;i++)if(d[i/8]&(1<<(i%8))){
  int r=y+i/w;frame[r/8*128+x+i%w]|=1<<(r%8);
 }
}
void num(int x,int v){
 for(int j=2;j>=0;j--){
  if(v>=0&&j<2&&!v)break;
  bitmap(x+j*16,24,16,26,digitBits[v<0?10:v%10]);
  if(v>=0)v/=10;
 }
}
void displayState(bool link,int phase,int rpm,int left){
 if(!oled){
  const byte init[]={0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,0x20,2,0xa1,0xc8,0xda,0x12,0x81,0x86,0xd9,0xf1,0xdb,0x40,0xa4,0xa6,0xaf};
  if(!block(0,init,sizeof init))return;
 }
 memset(frame,0,sizeof frame);
 bitmap(0,0,28,14,captionBits[0]);bitmap(32,0,38,18,stateBits[link?phase:8]);
 bitmap(90,1,28,14,captionBits[1]);
 for(int i=0;i<128;i++)frame[256+i]|=16;
 num(1,link?rpm:-1);num(67,link?left:-1);
 bitmap(18,50,28,14,captionBits[3]);bitmap(86,50,28,14,captionBits[2]);
 for(int p=0;p<8;p++){
  byte pos[]={byte(0xb0+p),0,0x10};
  if(!block(0,pos,3)){oled=0;return;}
  for(int i=0;i<128;i+=16)if(!block(64,frame+128*p+i,16)){oled=0;return;}
 }
 oled=60;
}
