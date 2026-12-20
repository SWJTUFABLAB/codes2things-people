#include "Arduino.h"
#include "../PillBox/PillBox.ino"
void tick(int n){while(n--)loop();}
void sendLine(const char*s){char text[128];snprintf(text,sizeof(text),"%s\r\n",s);Serial.rx=text;tick(1);Serial.rx="";}
int count(const char*s){int n=0; const char*p=Serial.log;while((p=strstr(p,s))){n++;p+=strlen(s);}return n;}
int main(){
  setup();assert(pins[9]==1 && pins[4] && pins[5] && pins[6] && !pins[7] && !pins[8]);sendLine("T 07:59:50");assert(!running);sendLine("J -10");tick(550);assert(slot==0 && writes==10 && pins[9] && !pins[2]);sendLine("H 8");tick(1000);assert(stable==VACANT);sendLine("T 24:00:00");assert(!running);
  puts("01 OK init, jog, alignment, invalid clock");
  rawReading=300;tick(700);rawReading=1900;tick(400);rawReading=3800;tick(1100);assert(count("REFILL")==0&&count("TAKEN")==0);
  puts("02 OK short disturbance and ambiguous signal");
  rawReading=100;tick(1000);assert(count("REFILL")==1);rawReading=3900;tick(900);assert(count("TAKEN")==1);
  puts("03 OK refill, then removal");
  sendLine("T 07:59:50");tick(9999);assert(!pending);tick(1);assert(pending&&motion==WARNING&&pins[15]&&pins[11]);
  sendLine("N");assert(motion==WARNING);int before=reads;tick(2650);assert(motion==TURNING);rawReading=120;tick(820);assert(reads==before);tick(1600);assert(slot==1&&stable==LOADED&&pending&&pins[15]&&writes==410&&pins[9]&&pins[2]);assert(count("REFILL")==1&&count("TAKEN")==1);
  puts("04 OK due 08:00, alarm GPIO, rotate, ignore in transit, FULL baseline");
  rawReading=3600;tick(1000);assert(count("TAKEN")==2&&!pending&&!pins[11]&&!pins[15]);tick(60000);assert(count("DUE")==1);
  puts("05 OK acknowledge and no duplicate within minute");
  nowMs+=((12*3600-2)-secondsToday)*1000U;tick(10000);assert(slot==2&&pending&&stable==VACANT&&count("TAKEN")==2);rawReading=100;tick(1200);assert(count("REFILL")==2&&pending);
  puts("06 OK noon alarm on empty slot, replenishment alone cannot acknowledge");
  nowMs+=((18*3600-2)-secondsToday)*1000U;tick(10000);assert(conflict&&!running&&slot==2&&motion==REST);sendLine("T 18:10:00");assert(!running);sendLine("STOP");assert(!pending&&!conflict);
  puts("07 OK 18:00 conflict holds previous slot");
  int n0=writes;for(int i=0;i<8;i++){sendLine("N");tick(4100);assert(motion==REST&&pins[9]&&writes-n0==400*(i+1));}assert(writes-n0==3200&&slot==2);
  puts("08 OK 8 sectors of 400 STEP rising edges = 3200, EN released");
  sendLine("N");tick(650);sendLine("STOP");assert(slot==0&&motion==REST);sendLine("N");assert(motion==REST);
  puts("09 OK interrupted motion invalidates position");
  nowMs=0xfffff000;sendLine("H 8");sendLine("T 23:59:58");tick(5100);assert(secondsToday==3);nowMs+=(8*3600-5)*1000U;tick(9000);assert(slot==1&&pending&&count("DUE")==3);
  puts("10 OK midnight, millis wrap, next morning");
  puts(Serial.log);
}
