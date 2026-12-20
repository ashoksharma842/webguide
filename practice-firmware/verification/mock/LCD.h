#pragma once
#include "Arduino.h"
#include <string>
#include <cassert>
#include <map>
#include <utility>
enum Key {S1Key,S2Key,AutoKey,ManualKey,CentreKey,SourceKey,LeftKey,RightKey,KeyCount};
enum {TFT_BLACK,TFT_CYAN,TFT_RED,TFT_DARKGREY,TFT_GREEN,TFT_YELLOW,TFT_WHITE,TFT_SILVER,TL_DATUM,MC_DATUM,MR_DATUM,ML_DATUM};
extern int FreeMono9pt7b, touchX, touchY;
struct TFT_eSPI_Button {
 int id;
 void setFillcolor(int){}
 void drawButton(bool,const char*){}
 bool contains(int x,int y){return x==id && y==0;}
};
struct TFT_eSPI {
 int rotation=0, datum=TL_DATUM;
 bool freeFont=false;
 int beams[2]={0,0};
 std::map<std::pair<int,int>, std::string> text;
 void init(){}
 void startWrite(){}
 void endWrite(){}
 void fillRect(int x,int y,int w,int h,int color){
  if(y==74 && h==49)beams[0]=beams[1]=0;
  if(y==84 && h==28 && w==2){
    assert(color!=TFT_BLACK);
    int side=x<150?0:1, first=side?236:29;
    assert(x>=first&&x<=first+54&&(x-first)%6==0);
    ++beams[side];
  }
  pixel(x,y);pixel(x+w-1,y+h-1);
  for(auto i=text.begin();i!=text.end();){
   auto p=i->first;
   if(p.first>=x && p.first<x+w && p.second>=y && p.second<y+h) i=text.erase(i);
   else ++i;
  }
 }
 void pixel(int x,int y){assert(x>=0&&x<320&&y>=0&&y<240);}
 void fillRoundRect(int x,int y,int w,int h,int,int){pixel(x,y);pixel(x+w-1,y+h-1);}
 void drawRoundRect(int x,int y,int w,int h,int,int){pixel(x,y);pixel(x+w-1,y+h-1);}
 void drawLine(int x,int y,int x2,int y2,int){pixel(x,y);pixel(x2,y2);}
 void drawCircle(int x,int y,int r,int){pixel(x-r,y-r);pixel(x+r,y+r);}
 void fillTriangle(int x,int y,int x2,int y2,int x3,int y3,int){pixel(x,y);pixel(x2,y2);pixel(x3,y3);}
 void fillScreen(int){text.clear();}
 void setTextDatum(int v){datum=v;}
 void setTextFont(int){freeFont=false;}
 int textWidth(const char* s,int f){
  const int font2[]={6,3,4,9,8,9,9,3,7,7,8,6,3,6,5,7,
    8,8,8,8,8,8,8,8,8,8,3,3,6,6,6,8,9,8,8,8,8,8,8,8,
    8,4,8,8,7,10,8,8,8,8,8,8,8,8,8,10,8,8,8,4,7,4,7,9,
    5,7,7,7,7,7,6,7,7,4,5,6,4,8,7,8,7,8,6,6,5,7,8,8,6,7,7,5,3,5,8,6};
  int w=0;
  for(;*s;++s){auto c=static_cast<unsigned char>(*s);w+=f==2&&c>=32&&c<=127?font2[c-32]:f==1&&freeFont?11:6;}
  return w;
 }
 void setTextColor(int,int){}
 void setTextSize(int){}
 void drawString(const char* s,int x,int y,int font){
   const int w=textWidth(s,font);
   const int l=datum==MC_DATUM?x-w/2:datum==MR_DATUM?x-w:x;
   const int top=(datum==TL_DATUM)?y:y-(font==2?8:4);
   assert(l>=0&&l+w<=320&&top>=0&&top+(font==2?16:8)<=240);
   if(datum==MC_DATUM&&(x==40||x==120||x==200||x==280)&&y>=152&&y<=173){
     const int center=x;
     assert(!freeFont&&font==2&&w<=64&&l>=center-34&&l+w<=center+34);
   }
   text[{x,y}]=s;
 }
 std::string at(int x,int y){return text[{x,y}];}
 void setRotation(int r){rotation=r;}
 void setFreeFont(const int*){freeFont=true;}
 int width(){return 320;}
 int height(){return 240;}
 bool getTouch(uint16_t*x,uint16_t*y){*x=touchX;*y=touchY;return touchX>=0;}
 int getTouchRawZ(){return touchX<0?0:400;}
};
inline void touch_calibrate(bool){}
inline void drawButtons(TFT_eSPI_Button*k){for(int i=0;i<KeyCount;++i)k[i].id=i;}
inline uint16_t width_per100(int a){return a*320/100;}
inline uint16_t height_per75(int a){return a*240/75;}
inline void displaySensor(int,int){}
