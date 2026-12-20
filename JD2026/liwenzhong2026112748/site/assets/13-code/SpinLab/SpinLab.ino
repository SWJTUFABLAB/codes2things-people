#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <WebServer.h>
#include <Wire.h>
#include "Local.h"
#include "Page.h"
#include "Display.h"
// USB-only test build. No pulse generator.
// 请把下面两个数组改成你自己的两块板的 STA MAC（占位值仅作示例；两块板烧同一程序，两个值相同）。
const uint8_t panel[]={0x00,0x00,0x00,0x00,0x00,0x01}, motor[]={0x00,0x00,0x00,0x00,0x00,0x02};
const uint8_t *peer;
bool ui=false;
WebServer web(80);
enum Phase {READY,WAITING,UP,HOLD,DOWN,DONE,STOPPED,LOST};
struct Msg{
 uint32_t boot,echo,seq;
 int cmd,rpm,hold,wait,phase,left,speed;
};
Msg tx={},rx={};
QueueHandle_t inbox;
uint32_t lastRx,lastTx,startAt,issued;
bool seen=false;
void receive(const esp_now_recv_info_t *info,const uint8_t *d,int n){
 if(n==sizeof(Msg)&&!memcmp(info->src_addr,peer,6))xQueueOverwrite(inbox,d);
}
bool online(){return seen && millis()-lastRx<1000 && rx.echo==tx.boot;}
bool active(int p){return p>=WAITING&&p<=DOWN;}
void stopSim(int p){tx.phase=p;tx.speed=tx.left=0;}
void updateMotor(){
 if(!online()){if(active(tx.phase))stopSim(LOST);return;}
 if(rx.seq!=tx.seq){
  tx.seq=rx.seq;
  if(rx.cmd==2)stopSim(STOPPED);
  if(rx.cmd==1&&!active(tx.phase)&&rx.rpm>=60&&rx.rpm<=600&&rx.hold>=1&&rx.hold<=300&&rx.wait>=0&&rx.wait<=60){
   tx.rpm=rx.rpm;tx.hold=rx.hold;tx.wait=rx.wait;startAt=millis();tx.phase=WAITING;
  }
 }
 if(!active(tx.phase))return;
 if(!digitalRead(0)){stopSim(STOPPED);return;}
 int t=int(millis()-startAt)-tx.wait*1000;
 int ramp=tx.rpm*1000/75, end=2*ramp+tx.hold*1000;
 if(t>=end){stopSim(DONE);return;}
 tx.left=(end-t+999)/1000;
 if(t<0){tx.phase=WAITING;tx.speed=0;}
 else if(t<ramp){tx.phase=UP;tx.speed=tx.rpm*t/ramp;}
 else if(t<end-ramp){tx.phase=HOLD;tx.speed=tx.rpm;}
 else {tx.phase=DOWN;tx.speed=tx.rpm*(end-t)/ramp;}
}
bool pending(){return tx.cmd&&rx.seq!=tx.seq;}
int number(const char* name,int hi){
 String s=web.arg(name);if(!s.length()||s.length()>3)return -1;
 for(char c:s)if(c<'0'||c>'9')return -1;
 int v=s.toInt();return v<=hi?v:-1;
}
void api(){
 web.sendHeader("Cache-Control","no-store");
 char b[220];
 snprintf(b,sizeof b,"{\"online\":%d,\"pending\":%d,\"phase\":%d,\"rpm\":%d,\"left\":%d,\"target\":%d,\"sim\":1,\"oled\":%d}",online(),pending(),rx.phase,rx.speed,rx.left,rx.rpm,oled);
 web.send(200,"application/json",b);
}
void command(bool run){
 if(web.hostHeader()!="192.168.4.1" || web.header("X-Spin")!="1"){web.send(403);return;}
 if(run){
  int r=number("rpm",600),h=number("hold",300),w=number("wait",60);
  if(r<60||h<1||w<0){web.send(400);return;}
  if(!online()||active(rx.phase)||pending()){web.send(409);return;}
  tx.rpm=r;tx.hold=h;tx.wait=w;
 }
 tx.cmd=run?1:2;tx.seq++;issued=millis();lastTx=millis()-100;
 api();
}
void setup(){
 Serial.begin(115200);pinMode(0,INPUT_PULLUP);
 WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setSleep(false);
 uint8_t mac[6];esp_wifi_get_mac(WIFI_IF_STA,mac);
 ui=!memcmp(mac,panel,6);
 if(!ui&&memcmp(mac,motor,6))while(true)delay(500);
 peer=ui?motor:panel;tx.boot=esp_random()|1;
 if(ui){
  Wire.begin(33,35,100000);Wire.setTimeOut(30);
  WiFi.mode(WIFI_AP_STA);WiFi.softAP("SpinLab",pass,6);
  const char *keys[]={"X-Spin"};web.collectHeaders(keys,1);
  web.on("/",HTTP_GET,[]{web.send_P(200,"text/html; charset=utf-8",page);});
  web.on("/state",HTTP_GET,api);
  web.on("/start",HTTP_POST,[]{command(true);});
  web.on("/stop",HTTP_POST,[]{command(false);});web.begin();
 }else{digitalWrite(3,LOW);pinMode(3,OUTPUT);esp_wifi_set_channel(6,WIFI_SECOND_CHAN_NONE);}
 WiFi.setSleep(false);
 inbox=xQueueCreate(1,sizeof(Msg));
 esp_now_peer_info_t p={};memcpy(p.peer_addr,peer,6);p.channel=6;p.ifidx=WIFI_IF_STA;p.encrypt=true;memcpy(p.lmk,key16,16);
 if(esp_now_init()!=ESP_OK||esp_now_add_peer(&p)!=ESP_OK||esp_now_register_recv_cb(receive)!=ESP_OK)while(true)delay(500);
}
void loop(){
 Msg m;
 if(xQueueReceive(inbox,&m,0)){
  if(tx.echo!=m.boot){
   if(ui)tx.cmd=0;else{stopSim(READY);tx.seq=m.seq;}
   tx.echo=m.boot;
  }
  rx=m;lastRx=millis();seen=true;
 }
 if(ui){
  if(tx.cmd&&(!online()||!pending()||millis()-issued>900))tx.cmd=0;
  web.handleClient();
 }else updateMotor();
 if(millis()-lastTx>=100){lastTx=millis();esp_now_send(peer,(uint8_t*)&tx,sizeof tx);}
 static uint32_t stamp;
 if(ui&&millis()-stamp>=320){stamp=millis();displayState(online(),rx.phase,rx.speed,rx.left);}
 if(Serial&&Serial.read()=='?')Serial.printf("SIM ui=%d link=%d phase=%d RPM=%d left=%d OLED=%d\n",ui,online(),rx.phase,rx.speed,rx.left,oled);
 delay(1);
}
