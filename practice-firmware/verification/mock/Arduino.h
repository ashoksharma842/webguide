#pragma once
#include <cstdint>
#include <cstdio>
enum {LOW, HIGH, INPUT_PULLUP, OUTPUT};
extern uint32_t tick;
extern bool holdCentreAtBoot;
extern int pins[40], adc[40], pwmLog;
inline uint32_t millis() {return tick;}
inline void delay(uint32_t n) {tick += n;}
inline void digitalWrite(int p, int v) {pins[p]=v;}
inline int digitalRead(int p) {return p==17 && holdCentreAtBoot ? LOW : pins[p];}
inline void pinMode(int p, int m) {if (m==INPUT_PULLUP) pins[p]=HIGH;}
inline int analogRead(int p) {return adc[p];}
inline void analogReadResolution(int) {}
inline bool ledcAttach(int pin, int freq, int bits) {return pin==14 && freq==20000 && bits==8;}
inline void ledcWrite(int pin, int duty) {if(pin==14) pwmLog=duty;}
struct SerialStub {
  void begin(int){}
  void println(const char*){}
  template<class... Args> void printf(const char*, Args...){}
};
extern SerialStub Serial;
