#include <cassert>
#include "sketch.h"
uint32_t tick;
bool holdCentreAtBoot=false;
unsigned BenchOTA::entered=0, BenchOTA::ticks=0;
int pins[40], adc[40], pwmLog, FreeMono9pt7b, hitKey=-1;
SerialStub Serial;

void waitTicks(int n){ while(n-->0) loop(); }
void touch(int k){ hitKey=k; waitTicks(55); }
void letGo(){ touch(-1); }
void physicalPress(int p){ pins[p]=LOW; waitTicks(20); pins[p]=HIGH; waitTicks(20); }

int main(int argc, char**){
  if(argc>1){
    holdCentreAtBoot=true;
    setup();
    holdCentreAtBoot=false;
    hitKey=RightKey;
    adc[32]=0;
    waitTicks(50);
    assert(BenchOTA::entered==1 && BenchOTA::ticks==50);
    assert(pwmLog==0 && !pins[26] && !pins[27] && !pins[13]);
    puts("OTA boot bypasses jog and ADC loop");
    return 0;
  }
  adc[32]=adc[33]=adc[35]=2048;
  setup();
  assert(mode==Manual && pwmLog==0 && !pins[26] && !pins[27]);
  letGo(); touch(RightKey);
  assert(pwmLog==204 && pins[26] && !pins[27]);
  touch(LeftKey); // sliding from one jog to the other must stop
  assert(!pwmLog && !pins[26] && !pins[27]);
  letGo(); touch(LeftKey);
  assert(pwmLog==204 && !pins[26] && pins[27]);
  hitKey=-1; loop();
  assert(pwmLog==0 && !pins[26] && !pins[27]);

  letGo(); physicalPress(5);
  assert(mode==Auto && pwmLog==0);
  adc[32]=0; waitTicks(5);
  assert(pwmLog>0 && pins[26]);
  adc[32]=2048; waitTicks(50);
  assert(pwmLog==0 && !pins[26] && !pins[27]); // stays centred
  adc[33]=0; physicalPress(22);
  assert(selected==2 && pwmLog>0);
  touch(RightKey); assert(gain==2); letGo();
  for(int i=0;i<3;i++){ touch(LeftKey); letGo(); }
  assert(gain==0 && pwmLog==0);
  touch(RightKey); letGo();
  physicalPress(17);
  assert(mode==Centre && selected==2 && pwmLog==0);
  adc[35]=0; waitTicks(10);
  assert(pwmLog>0);
  letGo(); touch(SourceKey); assert(source==PositionUnavailable && pwmLog==0); letGo();
  physicalPress(5); assert(selected==2 && pwmLog>0);
  letGo(); touch(ManualKey); assert(mode==Manual && pwmLog==0); letGo();
  touch(RightKey); assert(pwmLog==204);
  puts("Classic ESP32 sketch integration replay passed");
}
