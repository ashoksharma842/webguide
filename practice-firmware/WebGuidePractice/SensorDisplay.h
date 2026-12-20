#pragma once
#include "Guide.h"
namespace bench {
constexpr int beamCount=10;
inline int coveredBeams(int pct){return clamp(pct,0,100)/10;}
inline bool visibleBeam(bool right,int index,int pct) {
  const int covered=coveredBeams(pct);
  return right ? index>=covered : index<beamCount-covered;
}
inline int goalForSensor(int selected,int sensor,int target,int a,int b){
  if(selected!=3)return sensor==selected?target:-1;
  // A dual target specifies the difference. Keep the live mean coverage
  // constant when drawing the two implied positions (assumes symmetric sensors).
  const int mean=(a+b)/2, offset=target-midpoint;
  return clamp(mean+(sensor==1?offset:-offset),0,4095);
}
inline int guideMarkX(bool right,int first,int last,int pct){
  const int steps=last-first;
  return right ? first+steps*pct/100 : last-steps*pct/100;
}
}
