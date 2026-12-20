#include "sketch.h"
#include "Preferences.h"
#include <cassert>
uint32_t tick=0;
bool holdCentre=false;
int pins[40],adc[40],pwmLog,adcReads,FreeMono9pt7b,touchX=-1,touchY=0;
SerialStub Serial;
unsigned BenchOTA::started=0,BenchOTA::calls=0;
std::vector<unsigned char> Preferences::saved;
bool Preferences::fail=false;
void waitTime(unsigned ms){const auto start=millis();while(millis()-start<ms)loop();}
void tap(int x,int y){touchX=-1;waitTime(100);touchX=x;touchY=y;waitTime(8);}
void release(){touchX=-1;waitTime(105);}
int main(int argc,char**){
 if(argc>1){
  holdCentre=true;setup();waitTime(100);
  assert(tft.rotation==3&&BenchOTA::started==1&&BenchOTA::calls>0&&adcReads==0&&pwmLog==0);
  puts("OTA mode bypasses analog and motor control");return 0;
 }
 assert(bench::settingsAvailable(Manual,245,217));
 assert(!bench::settingsAvailable(Auto,245,217)&&!bench::settingsAvailable(Centre,245,217));
 adc[32]=400;adc[33]=1800;adc[35]=3000;adc[25]=1024;
 setup();waitTime(110);
 assert(mode==Manual && tft.at(281,227)=="SETTINGS");
 tap(RightKey,0);assert(pwmLog==204);release();assert(pwmLog==0);
 tap(280,228);assert(BenchSettings::screen==BenchSettings::Menu&&pwmLog==0);
 tap(150,74);assert(BenchSettings::screen==BenchSettings::Sensors);
 assert(tft.at(137,54)==" 400"&&tft.at(137,80)=="1800"&&tft.at(137,106)=="3000"&&tft.at(137,132)=="1024");
 pins[5]=LOW;waitTime(40);assert(mode==Manual&&pwmLog==0);pins[5]=HIGH;waitTime(40);
 tap(34,212);assert(BenchSettings::config.sensor[0].lo==400);
 adc[32]=460;tap(100,212);assert(BenchSettings::config.sensor[0].hi==4095); // span too small
 adc[32]=3600;tap(100,212);
 assert(BenchSettings::config.sensor[0].hi==3600&&BenchSettings::config.sensor[0].scale(2000)==2048);
 assert(tft.at(137,54)=="3600"); // raw stays raw after calibration
 BenchSettings::config=bench::Config{};BenchSettings::load();
 assert(BenchSettings::config.sensor[0].hi==3600);
 tap(45,80);adc[33]=800;Preferences::fail=true;tap(34,212);
 assert(BenchSettings::config.sensor[1].lo==0);Preferences::fail=false;
 tap(275,210);tap(150,125);assert(BenchSettings::screen==BenchSettings::Limit);
 for(int i=0;i<10;++i)tap(270,104);
 tap(50,210);assert(BenchSettings::config.limit==50);
 tap(275,210);tap(150,190);assert(BenchSettings::screen==BenchSettings::Main&&pwmLog==0);
 assert(tft.at(281,227)=="SETTINGS");
 assert(tft.at(76,90)=="100%"); // calibrated readout restored after leaving settings
 adc[25]=2200;waitTime(20);assert(pwmLog==0&&BenchSettings::trip.latched);
 assert(tft.at(81,226)=="OVER CURRENT"); // annunciates even with no jog
 tap(RightKey,0);assert(pwmLog==0);
 adc[25]=1200;waitTime(20);assert(pwmLog==0&&BenchSettings::trip.latched);
 tap(280,228);tap(150,125);
 adc[25]=2400;tap(150,210);assert(BenchSettings::trip.latched);
 adc[25]=1200;tap(150,210);assert(!BenchSettings::trip.latched&&pwmLog==0);
 tap(275,210);tap(150,190);assert(pwmLog==0);
 tap(AutoKey,0);assert(mode==Auto&&tft.at(281,227).empty());
 tap(280,228);assert(BenchSettings::screen==BenchSettings::Main);
 puts("Manual gate, raw ADC, sensor setup, persistence, and PWM trip passed");
}
