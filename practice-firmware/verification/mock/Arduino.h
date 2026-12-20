#pragma once
#include <cstdint>
#include <cstdio>
enum {LOW,HIGH,INPUT_PULLUP,OUTPUT};
extern uint32_t tick;
extern bool holdCentre;
extern int pins[40], adc[40], pwmLog, adcReads;
inline uint32_t millis(){return tick;}
inline void delay(uint32_t d){tick+=d;}
inline void digitalWrite(int p,int v){pins[p]=v;}
inline int digitalRead(int p){return p==17 && holdCentre?LOW:pins[p];}
inline void pinMode(int p,int m){if(m==INPUT_PULLUP)pins[p]=HIGH;}
inline int analogRead(int p){++adcReads;return adc[p];}
inline void analogReadResolution(int){}
inline bool ledcAttach(int p,int h,int b){return p==14 && h==20000 && b==8;}
inline void ledcWrite(int p,int d){if(p==14)pwmLog=d;}
struct SerialStub {
 void begin(int){}
 void println(const char*){}
 template<class... A> void printf(const char*,A...){}
};
extern SerialStub Serial;
