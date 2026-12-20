#include "sketch.h"
#include "Preferences.h"
#include <cassert>
uint32_t tick=0;
bool holdCentre=false;
int pins[40],adc[40],pwmLog,adcReads,FreeMono9pt7b,touchX=-1,touchY=0;
SerialStub Serial;
unsigned BenchOTA::started=0,BenchOTA::calls=0;
std::map<std::string,std::vector<unsigned char>> Preferences::saved;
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
 adc[32]=400;adc[33]=1800;adc[35]=3000;adc[25]=1024;
 setup();waitTime(110);
 assert(mode==Manual && tft.at(183,230)=="HOLD HAND: SETTINGS");
 tap(RightKey,0);assert(pwmLog==204);release();assert(pwmLog==0);
 tap(280,228);release();assert(BenchSettings::screen==BenchSettings::Main);
 tap(ManualKey,0);waitTime(450);release();assert(BenchSettings::screen==BenchSettings::Main);
 tap(ManualKey,0);waitTime(500);touchX=CentreKey;waitTime(900);
 assert(BenchSettings::screen==BenchSettings::Main&&mode==Manual);release();
 tap(ManualKey,0);waitTime(settingsHoldMs-40);assert(BenchSettings::screen==BenchSettings::Main);
 waitTime(60);assert(BenchSettings::screen==BenchSettings::Menu&&pwmLog==0);
 waitTime(1200);assert(BenchSettings::screen==BenchSettings::Menu); // held touch not a menu action
 assert(tft.at(40,162)=="Sensors"&&tft.at(120,154)=="Guide"&&tft.at(120,171)=="point");
 assert(tft.at(200,154)=="Material"&&tft.at(200,171)=="teach");
 assert(tft.at(280,154)=="Max"&&tft.at(280,171)=="current");
 tap(40,162);assert(BenchSettings::screen==BenchSettings::Sensors); // tapping caption works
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
 tap(275,210);tap(280,110);assert(BenchSettings::screen==BenchSettings::Limit);
 for(int i=0;i<10;++i)tap(270,104);
 tap(50,210);assert(BenchSettings::config.limit==50);
 tap(275,210);tap(265,210);assert(BenchSettings::screen==BenchSettings::Main&&pwmLog==0);
 assert(tft.at(183,230)=="HOLD HAND: SETTINGS");
 assert(tft.at(76,90)=="100%"); // calibrated readout restored after leaving settings
 adc[25]=2200;waitTime(20);assert(pwmLog==0&&BenchSettings::trip.latched);
 assert(tft.at(10,230)=="OVER CURRENT"); // annunciates even with no jog
 tap(RightKey,0);assert(pwmLog==0);
 adc[25]=1200;waitTime(20);assert(pwmLog==0&&BenchSettings::trip.latched);
 release();pins[16]=LOW;waitTime(settingsHoldMs+40);
 assert(BenchSettings::screen==BenchSettings::Menu);
 pins[16]=HIGH;waitTime(125);tap(280,110);
 adc[25]=2400;tap(150,210);assert(BenchSettings::trip.latched);
 adc[25]=1200;tap(150,210);assert(!BenchSettings::trip.latched&&pwmLog==0);
 tap(275,210);tap(265,210);assert(pwmLog==0);
 tap(AutoKey,0);assert(mode==Auto&&tft.at(183,230).empty());
 adc[32]=1800;waitTime(60);
 const int base=activeGain(), before=pwmLog;
 tap(RightKey,0);assert(activeGain()==base+1&&pwmLog>before);
 BenchSettings::guide=bench::GuideConfig{};BenchSettings::load();
 assert(mode==Auto&&activeGain()==base+1); // reboot reads saved value without entering Manual
 waitTime(1200);assert(activeGain()==base+1); // one step per tap
 Preferences::fail=true;tap(RightKey,0);assert(activeGain()==base+1&&guideSaveFailed);
 assert(tft.at(10,230)=="GAIN NOT SAVED");
 Preferences::fail=false;
 tap(LeftKey,0);assert(activeGain()==base&&pwmLog==before);
 tap(LeftKey,0);tap(LeftKey,0);assert(activeGain()==0&&pwmLog==0);
 tap(ManualKey,0);waitTime(settingsHoldMs+60);
 assert(mode==Manual&&BenchSettings::screen==BenchSettings::Main); // starts in Auto: only selects Manual
 tap(CentreKey,0);assert(mode==Centre&&tft.at(183,230).empty());
 tap(RightKey,0);assert(activeGain()==2);
 BenchSettings::centreGain=1;BenchSettings::load();assert(activeGain()==2);
 release();pins[16]=LOW;waitTime(settingsHoldMs+60);
 assert(mode==Manual&&BenchSettings::screen==BenchSettings::Main); // physical press from Centre too
 pins[16]=HIGH;waitTime(125);
 BenchSettings::guide=bench::GuideConfig{};
 BenchSettings::load();
 assert(BenchSettings::guide.profiles[0].gain==0 && BenchSettings::guide.profiles[1].gain==1);
 tap(ManualKey,0);waitTime(settingsHoldMs+60);tap(201,105);
 assert(BenchSettings::screen==BenchSettings::MaterialSetup);
 adc[32]=500;tap(65,122);
 adc[32]=599;tap(232,122);
 assert(!BenchSettings::guide.material[0].ready()); // insufficient contrast
 adc[32]=3500;tap(232,122);
 assert(BenchSettings::guide.material[0].ready());
 tap(150,48);adc[33]=3500;tap(65,122);adc[33]=500;tap(232,122);
 assert(BenchSettings::guide.material[1].ready()); // reversed polarity
 tap(276,210);tap(120,110);assert(BenchSettings::screen==BenchSettings::GuidePoint);
 tap(263,47); // dual
 adc[32]=2100;adc[33]=1600;
 tap(160,212);tap(52,211);assert(BenchSettings::guide.profiles[2].target==1844);
 assert(BenchSettings::guide.profiles[0].target==2048);
 tap(276,210);tap(262,213);
 // Touch is single-point: a quick tap on each real icon selects both.
 tap(S1Key,0);tap(S2Key,0);assert(selected==3 && tft.at(137,69)=="BOTH");
 tap(S1Key,0);waitTime(440);assert(selected==1);
 tap(S2Key,0);waitTime(440);assert(selected==2);
 release();
 // Press real buttons staggered within the window: no interim single selection.
 pins[12]=LOW;waitTime(50);assert(selected==2 && sensorPick.waiting());
 pins[22]=LOW;waitTime(36);assert(selected==3 && !sensorPick.waiting());
 pins[12]=pins[22]=HIGH;waitTime(200);assert(selected==3);
 pins[12]=LOW;waitTime(160);assert(selected==1);
 pins[12]=HIGH;waitTime(30);
 pins[12]=pins[22]=LOW;waitTime(35);assert(selected==3);
 pins[12]=pins[22]=HIGH;waitTime(40);
 tap(AutoKey,0);
 assert(mode==Auto&&selected==3&&pwmLog==0); // taught offset has zero error
 adc[33]=2000;waitTime(70);assert(pwmLog>0);
 tap(RightKey,0);assert(BenchSettings::guide.profiles[2].gain==2);
 assert(BenchSettings::guide.profiles[0].gain==0&&BenchSettings::guide.profiles[1].gain==1);
 adc[33]=3500;waitTime(40);
 assert(!edgeAlarm.latched&&pwmLog==0); // inhibit immediately, debounce warning
 adc[33]=2000;waitTime(60);
 assert(!edgeAlarm.latched&&pwmLog>0); // transient didn't latch
 adc[33]=3500;waitTime(340);
 assert(edgeAlarm.latched&&pwmLog==0&&tft.at(10,230)=="EDGE LOST");
 adc[33]=2000;waitTime(80);assert(edgeAlarm.latched&&pwmLog==0);
 tap(ManualKey,0);release();assert(mode==Manual&&!edgeAlarm.latched);
 tap(AutoKey,0);assert(pwmLog>0);
 BenchSettings::guide=bench::GuideConfig{};BenchSettings::load();
 assert(BenchSettings::guide.profiles[2].target==1844 && BenchSettings::guide.profiles[2].gain==2 &&
        BenchSettings::guide.material[0].ready() && BenchSettings::guide.material[1].ready());
 // During an unresolved touch no Auto PWM; a quick pair should retain dual.
 tap(S1Key,0);assert(pwmLog==0 && selected==3);
 tap(S2Key,0);assert(selected==3 && pwmLog>0);
 tap(S2Key,0);tap(ManualKey,0);waitTime(450);
 assert(mode==Manual && selected==3 && !sensorPick.waiting()); // mode switch cancels pending
 // Scan slot rendering: clear = ten beams, 30% = seven, full = none.
 drawSensorSlot(1,30,50);drawSensorSlot(2,0,75);
 assert(tft.beams[0]==7&&tft.beams[1]==10);
 assert(tft.at(72,145)=="GP 50%"&&tft.at(204,145)=="GP 75%");
 drawSensorSlot(2,100,-1);assert(tft.beams[1]==0&&tft.at(204,145).empty());
 for(int i=0;i<=10;++i){
   int a=0,b=0;
   for(int x=0;x<10;++x){a+=bench::visibleBeam(false,x,i*10);b+=bench::visibleBeam(true,x,i*10);}
   assert(a==10-i&&b==10-i);
 }
 assert(!bench::visibleBeam(true,0,10)&&bench::visibleBeam(false,0,10));
 assert(bench::goalForSensor(1,2,1234,1000,2500)==-1);
 assert(bench::goalForSensor(3,1,2148,1700,1900)==1900);
 assert(bench::goalForSensor(3,2,2148,1700,1900)==1700);
 bench::SensorPick pick;
 assert(!pick.touch(2,UINT32_MAX-99) && pick.touch(1,25)==3); // millis wraps safely
 puts("Ten-beam graphics, guide markers, instant gain save and UI regressions passed");
}
