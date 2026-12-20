#pragma once
#include "Arduino.h"
enum Key {S1Key,S2Key,AutoKey,ManualKey,CentreKey,SourceKey,LeftKey,RightKey,KeyCount};
enum {TFT_BLACK,TFT_CYAN,TFT_RED,TFT_DARKGREY,TFT_GREEN,TFT_YELLOW,TFT_WHITE,TFT_SILVER,TL_DATUM,FreeMono9pt7b_placeholder};
extern int FreeMono9pt7b, hitKey;
struct TFT_eSPI_Button {
  int id;
  void setFillcolor(int){}
  void drawButton(bool,const char*){}
  bool contains(int x,int) {return x==id;}
};
struct TFT_eSPI {
  void init(){}
  void fillRect(int,int,int,int,int){}
  void fillScreen(int){}
  void setTextDatum(int){}
  void setTextColor(int,int){}
  void drawString(const char*,int,int,int){}
  void setRotation(int){}
  void setFreeFont(const int*){}
  int width(){return 320;}
  int height(){return 240;}
  bool getTouch(uint16_t*x, uint16_t*y) {*x=hitKey; *y=0; return hitKey>=0;}
  int getTouchRawZ(){return hitKey<0 ? 0 : 400;}
};
inline void touch_calibrate(bool){}
inline void drawButtons(TFT_eSPI_Button*k){for(int i=0;i<KeyCount;++i) k[i].id=i;}
inline uint16_t width_per100(int a){return a*320/100;}
inline uint16_t height_per75(int a){return a*240/75;}
inline void displaySensor(int, int){}
