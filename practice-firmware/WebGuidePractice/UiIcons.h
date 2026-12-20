#pragma once
#include <stdint.h>

namespace ui {
enum class Icon { Auto, Hand, Centre, Sensor, Current, Back };
// Make the symbols from primitives, so the same artwork fits both
// controller buttons and the larger settings tiles without bitmaps.
template<class Display>
void drawIcon(Display& t, Icon icon, int x, int y, int s, uint16_t ink, uint16_t bg) {
  auto line=[&](int a,int b,int c,int d) {
    for(int i=0;i<s;++i)
      t.drawLine(x+a*s+i,y+b*s,x+c*s+i,y+d*s,ink);
    for(int i=1;i<s;++i)
      t.drawLine(x+a*s,y+b*s+i,x+c*s,y+d*s+i,ink);
  };
  auto triangle=[&](int a,int b,int c,int d,int e,int f) {
    t.fillTriangle(x+a*s,y+b*s,x+c*s,y+d*s,x+e*s,y+f*s,ink);
  };
  auto box=[&](int a,int b,int w,int h) {
    t.fillRect(x+a*s,y+b*s,w*s,h*s,ink);
  };
  switch(icon) {
    case Icon::Auto:
      for(int i=0;i<=s;++i) t.drawCircle(x+12*s,y+13*s,8*s-i,ink);
      t.fillRect(x+12*s,y+3*s,6*s,7*s,bg);
      triangle(16,3,19,10,11,9);
      break;
    case Icon::Hand: {
      const uint8_t corners[][2]={{8,21},{5,18},{3,13},{3,12},{5,11},{8,15},
        {8,5},{9,4},{11,5},{11,11},{11,3},{12,2},{14,3},{14,10},
        {14,4},{15,3},{17,4},{17,11},{17,6},{18,5},{20,6},{20,16},{17,21},{8,21}};
      for(unsigned i=1;i<sizeof corners/sizeof corners[0];++i)
        line(corners[i-1][0],corners[i-1][1],corners[i][0],corners[i][1]);
      break;
    }
    case Icon::Centre:
      box(11,3,2,18);
      box(2,11,20,2);
      triangle(5,7,10,12,5,17);
      triangle(19,7,14,12,19,17);
      break;
    case Icon::Sensor:
      box(4,4,16,3);box(4,17,16,3);box(4,4,3,16);
      line(12,8,12,15);line(15,8,15,15);line(18,8,18,15);
      break;
    case Icon::Current:
      line(3,18,3,12);line(3,12,6,8);line(6,8,11,6);
      line(11,6,17,7);line(17,7,21,11);line(21,11,21,18);
      box(3,18,19,1);line(12,16,16,10);
      box(11,15,3,2);
      break;
    case Icon::Back:
      triangle(3,12,10,6,10,18);box(9,11,13,2);
      break;
  }
}
}
