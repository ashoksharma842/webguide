#pragma once
#include <stdint.h>
namespace bench {
struct EkrOptions {
  uint8_t enabled = 3, reverseAuto = 0, reverseCentre = 0;
  uint8_t limits = 0, left = 10, right = 90, centre = 50;
  uint8_t seconds = 50; // continuous movement in one direction
  bool valid() const {
    return enabled >= 1 && enabled <= 3 && reverseAuto <= 1 && reverseCentre <= 1 &&
        limits <= 1 && left < centre && centre < right && right <= 100 &&
        seconds >= 5 && seconds <= 90 && seconds % 5 == 0;
  }
  bool supports(int mask) const {return mask>=1 && mask<=3 && (enabled&mask)==mask;}
  int pick(int mask) const {return supports(mask)?mask:enabled==2?2:1;}
};
enum EkrDisplay { RunTimeout=5, LeftLimit=6, RightLimit=7, SupplyRange=8,
  ControlLock=9, PanelLock=10, PanelLink=11, LineLost=12, DriverFault=13 };
struct MotorTimer {
  int latched=0, tracking=0;
  uint32_t began=0;
  int gate(int req) const {return req*latched>0?0:req;}
  void observe(int actual, uint32_t now, uint32_t limitMs) {
    if(!actual){tracking=0;return;}
    if(actual!=tracking){
      if(latched*actual<0)latched=0;
      tracking=actual;began=now;return;
    }
    if(uint32_t(now-began)>=limitMs)latched=actual;
  }
};
inline int travelLimit(const EkrOptions& p,int percent,int req) {
  if(!p.limits)return 0;
  if(percent<=p.left && req<=0)return LeftLimit;
  if(percent>=p.right && req>=0)return RightLimit;
  return 0;
}
}
