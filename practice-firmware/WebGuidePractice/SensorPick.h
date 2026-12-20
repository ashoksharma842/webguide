#pragma once
#include <stdint.h>

namespace bench {
// Profile numbers also serve as a bitmask: S1=1, S2=2, both=3.
class SensorPick {
  enum Input { None, Buttons, Touch };
  Input from_=None;
  int pending_=0;
  uint32_t at_=0;
  int finish(int value) { cancel(); return value; }
 public:
  static constexpr uint32_t buttonWindow=120, touchWindow=420;
  void cancel(){ from_=None;pending_=0; }
  bool waiting()const{return pending_!=0;}
  int buttons(int pressed,int held,uint32_t now){
    if(!pressed)return 0;
    if(held==3)return finish(3);
    from_=Buttons;pending_=pressed;at_=now;
    return 0;
  }
  int touch(int sensor,uint32_t now){
    if(from_==Touch && uint32_t(now-at_)<touchWindow)
      return finish(pending_|sensor);
    from_=Touch;pending_=sensor;at_=now;
    return 0;
  }
  int poll(uint32_t now){
    if(waiting() && uint32_t(now-at_) >= (from_==Buttons?buttonWindow:touchWindow))
      return finish(pending_);
    return 0;
  }
};
}
