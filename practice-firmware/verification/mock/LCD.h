#pragma once
#include "Arduino.h"
#include <string>
#include <map>
#include <utility>
enum Key {S1Key,S2Key,AutoKey,ManualKey,CentreKey,SourceKey,LeftKey,RightKey,KeyCount};
enum {TFT_BLACK,TFT_CYAN,TFT_RED,TFT_DARKGREY,TFT_GREEN,TFT_YELLOW,TFT_WHITE,TFT_SILVER,TL_DATUM,MC_DATUM};
extern int FreeMono9pt7b, touchX, touchY;
struct TFT_eSPI_Button {
 int id;
 void setFillcolor(int){}
 void drawButton(bool,const char*){}
 bool contains(int x,int y){return x==id && y==0;}
};
struct TFT_eSPI {
 int rotation=0;
 std::map<std::pair<int,int>, std::string> text;
 void init(){}
 void fillRect(int x,int y,int w,int h,int){
  for(auto i=text.begin();i!=text.end();){
   auto p=i->first;
   if(p.first>=x && p.first<x+w && p.second>=y && p.second<y+h) i=text.erase(i);
   else ++i;
  }
 }
 void fillRoundRect(int,int,int,int,int,int){}
 void fillScreen(int){text.clear();}
 void setTextDatum(int){}
 void setTextColor(int,int){}
 void setTextSize(int){}
 void drawString(const char* s,int x,int y,int){text[{x,y}]=s;}
 std::string at(int x,int y){return text[{x,y}];}
 void setRotation(int r){rotation=r;}
 void setFreeFont(const int*){}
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
