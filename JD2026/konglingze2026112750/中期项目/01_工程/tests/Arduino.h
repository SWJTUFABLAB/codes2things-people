#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <assert.h>
#define LOW 0
#define HIGH 1
#define OUTPUT 1
#define INPUT 0
uint32_t nowMs=0;
uint32_t millis(){return nowMs;}
uint32_t micros(){return nowMs*1000U;}
void delay(int d){nowMs+=d;}
int rawReading=3800, reads=0, writes=0, pins[48]={};
void delayMicroseconds(int u){assert(u>=2);}
void pinMode(int,int){}
void digitalWrite(int p,int s){pins[p]=s;if(p==3 && s){assert(pins[9]==0 && pins[6] && !pins[7] && !pins[8] && pins[4] && pins[5]);writes++;}}
int analogRead(int p){assert(p==1);reads++;return rawReading;}
void analogReadResolution(int n){assert(n==12);}
struct MockSerial {
  const char *rx="";
  char log[32768]={};
  void begin(int){}
  int available(){return *rx!=0;}
  int read(){return *rx++;}
  void printf(const char* fmt,...){va_list args; va_start(args,fmt);vsnprintf(log+strlen(log),sizeof(log)-strlen(log),fmt,args);va_end(args);}
  void println(const char* s){printf("%s\n",s);}
} Serial;
