#pragma once
#include <stdint.h>

namespace visual {
struct Prefs {
  uint8_t light=0, level=100;
  bool valid() const { return light<=1 && level>=60 && level<=100 && level%10==0; }
};
extern Prefs prefs;
inline uint16_t scaledColor(uint32_t rgb, int level) {
  const unsigned r=((rgb>>16)&255)*level/100;
  const unsigned g=((rgb>>8)&255)*level/100;
  const unsigned b=(rgb&255)*level/100;
  return ((r&248)<<8)|((g&252)<<3)|(b>>3);
}
inline uint16_t color(uint32_t dark,uint32_t light){return scaledColor(prefs.light?light:dark,prefs.level);}
inline uint16_t bg(){return color(0x07101b,0xffffff);}
inline uint16_t panel(){return color(0x101e2e,0xeef4f8);}
inline uint16_t button(){return color(0x1a2b44,0xd9e6ef);}
inline uint16_t outline(){return color(0x526983,0x506579);}
inline uint16_t white(){return color(0xffffff,0x101822);}
inline uint16_t muted(){return color(0xc6d6e7,0x29445b);}
inline uint16_t cyan(){return color(0x5be6f1,0x00566c);}
inline uint16_t amber(){return color(0xffd45b,0xffca48);}
inline uint16_t marker(){return color(0xffd45b,0x6d4200);}
inline uint16_t dim(){return color(0xadc1d6,0x43617a);}
inline uint16_t fault(){return color(0xff8389,0xa30d23);}
inline uint16_t selectedInk(){return color(0x08141c,0x08141c);}
}
