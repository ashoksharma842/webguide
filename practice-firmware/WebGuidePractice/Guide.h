#pragma once
#include "Control.h"

namespace bench {
struct Material {
  uint16_t clear = 0, covered = 0;
  bool ready() const {
    int d = int(covered) - int(clear);
    return clear<=4095 && covered<=4095 && (d >= 128 || d <= -128);
  }
  int coverage(int raw) const {
    int d = int(covered) - int(clear);
    if (!ready()) return clamp(raw,0,4095);
    if (d>0) return clamp((raw-int(clear))*4095/d,0,4095);
    return clamp((int(clear)-raw)*4095/-d,0,4095);
  }
  bool missing(int raw) const {
    if (!ready()) return false;
    int cov = coverage(raw);
    // At either endpoint the taught edge is out of the useful scan span.
    return cov <= 81 || cov >= 4014;
  }
};
struct Profile {
  uint16_t target = midpoint, gain = 1;
};
struct GuideConfig {
  Profile profiles[3];  // S1, S2, dual
  Material material[2];
  bool valid() const {
    for (const auto& p:profiles) if (p.target>4095 || p.gain>gainMax) return false;
    for (const auto& m:material)
      if (!m.ready() && (m.clear || m.covered)) return false;
    return true;
  }
};
inline int indexFor(int selection) { return clamp(selection-1,0,2); }
inline int guideReading(const GuideConfig& cfg,int selection,const int raw[4],int fallback1,int fallback2){
  const int a=cfg.material[0].ready()?cfg.material[0].coverage(raw[0]):fallback1;
  const int b=cfg.material[1].ready()?cfg.material[1].coverage(raw[1]):fallback2;
  // Equal beam coverage = centred web; opposite edges change in opposite directions.
  return selection==3 ? clamp(midpoint+(a-b)/2,0,4095) : selection==2 ? b : a;
}
inline bool guideMissing(const GuideConfig& cfg,int selection,const int raw[4]){
  return (selection!=2&&cfg.material[0].missing(raw[0])) ||
         (selection!=1&&cfg.material[1].missing(raw[1]));
}
inline int guideRequest(const Profile& p,int measured) {
  const int error=int(p.target)-clamp(measured,0,4095);
  if (error>=-deadband&&error<=deadband) return 0;
  return clamp(error*clamp(p.gain,0,gainMax)*200/4095,-100,100);
}
struct EdgeAlarm {
  bool latched=false, pending=false;
  uint32_t since=0;
  void reset(){ latched=pending=false; }
  int gate(bool missing,int requested,uint32_t now) {
    if (missing) {
      if (!pending) { pending=true; since=now; }
      if (uint32_t(now-since)>=300) latched=true;
    } else pending=false;
    return latched || missing ? 0 : requested;
  }
};
}
