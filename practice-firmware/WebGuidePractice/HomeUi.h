#pragma once
#include "LCD.h"
#include "BenchSettings.h"
#include "SensorDisplay.h"
#include "UiIcons.h"
#include "DisplayPrefs.h"
#include <cstdio>

namespace home {
using bench::Rect;
// One geometry for rendering and touch. The dual-active label isn't a key.
constexpr Rect keys[KeyCount]={{7,74,99,67},{214,74,99,67},
 {7,7,98,38},{111,7,98,38},{215,7,98,38},
 {7,143,306,25},{7,171,47,30},{266,171,47,30}};
inline int hit(int x,int y){
 for(int i=0;i<KeyCount;++i)if(keys[i].hit(x,y))return i;
 return -1;
}
inline int fromGp(int measured,int target){
 const int d=bench::clamp(measured-target,-4095,4095);
 return d<0 ? -bench::adcPercent(-d) : bench::adcPercent(d);
}
struct State {
 bench::Mode mode;
 int selected, a, b, goal1, goal2, measured, target, current, gain, feedback, held, alarm;
 bool unavailable;
};
namespace palette {
inline uint16_t bg(){return visual::color(0x07151a,0xf6f7f1);}
inline uint16_t panel(){return visual::color(0x142829,0xebefe8);}
inline uint16_t key(){return visual::color(0x1b3135,0xe5ebe4);}
inline uint16_t edge(){return visual::color(0x617f7a,0x768a82);}
inline uint16_t ink(){return visual::color(0xf0f7f3,0x161d20);}
inline uint16_t muted(){return visual::color(0xc0d6d1,0x3c4c49);}
inline uint16_t web(){return visual::color(0xcce4dd,0x161d20);}
inline uint16_t quiet(){return visual::color(0x9eb7b1,0x52625c);}
inline uint16_t fill(){return visual::color(0x7cf1d8,0x087267);}
inline uint16_t accent(){return visual::color(0xaff4e6,0xbbede1);}
inline uint16_t rail(){return visual::color(0x294241,0xdfe6e1);}
inline uint16_t solid(){return visual::color(0x154743,0x183b39);}
inline uint16_t solidInk(){return visual::color(0xffffff,0xfffef6);}
inline uint16_t alarmBg(){return visual::color(0x391619,0xffe9e9);}
}
class Display {
 State old_{};
 int enabled_=0, centre_=-1;
 bool dirty_=true;
 template<class D> static void txt(D&t,const char*s,int x,int y,uint16_t ink,uint16_t paper,int font=1,int datum=TL_DATUM,int scale=1){
  t.setTextFont(font);t.setTextSize(scale);t.setTextDatum(datum);
  t.setTextColor(ink,paper);t.drawString(s,x,y,font);t.setTextSize(1);
 }
 template<class D> static void tile(D&t,Rect r,uint16_t fill,uint16_t border){
  t.fillRoundRect(r.x,r.y,r.w,r.h,4,fill);
  t.drawRoundRect(r.x,r.y,r.w,r.h,4,border);
 }
 template<class D> static void mode(D&t,Key k,bool active,const char*s,ui::Icon icon){
  const Rect r=keys[k];
  const uint16_t fill=active?palette::solid():palette::key(),
                 ink=active?palette::solidInk():palette::ink();
  tile(t,r,fill,active?fill:palette::edge());
  ui::drawIcon(t,icon,r.x+5,r.y+7,1,ink,fill);
  txt(t,s,r.x+33,r.y+19,ink,fill,2,ML_DATUM);
 }
 template<class D> static void optical(D&t,const State&s,int enabled){
  const auto panel=palette::panel(), jaw=palette::web();
  t.fillRect(10,74,300,49,panel);
  for(int i=0;i<2;++i){
   const bool right=i==1, on=bool(enabled&(1<<i));
   const int gp=right?s.goal2:s.goal1, a=right?231:16, post=right?295:16;
   const auto stone=on?jaw:palette::edge();
   t.fillRect(a,75,73,9,stone);t.fillRect(a,112,73,9,stone);t.fillRect(post,84,9,28,stone);
   if(on && gp>=0) {
    const int x=bench::guideMarkX(right,right?236:29,right?290:83,gp);
    t.fillTriangle(x,83,x-4,77,x+4,77,palette::accent());
   }
  }
  const int left=87-6*((enabled&1)?bench::coveredBeams(s.a):0);
  const int right=233+6*((enabled&2)?bench::coveredBeams(s.b):0);
  t.fillRect(left,96,right-left+1,7,jaw);
  for(int i=0;i<2;++i){
   if(!(enabled&(1<<i)))continue;
   const bool rightSide=i==1, active=s.selected==3||s.selected==i+1;
   const int pct=rightSide?s.b:s.a, start=rightSide?236:29;
   for(int j=0;j<bench::beamCount;++j){
    const int x=start+j*6;
    if(bench::visibleBeam(rightSide,j,pct))t.fillRect(x,84,2,28,active?palette::fill():palette::quiet());
    else {t.fillRect(x,86,2,6,palette::edge());t.fillRect(x,106,2,4,palette::edge());}
   }
  }
  txt(t,"WEB",160,86,palette::muted(),panel,1,MC_DATUM);
 }
 template<class D> static void sensorText(D&t,bool right,int pct,int goal,bool enabled){
  const auto panel=palette::panel();
  t.fillRect(right?214:10,124,96,15,panel);
  txt(t,right?"S2":"S1",right?302:17,132,palette::ink(),panel,1,right?MR_DATUM:ML_DATUM);
  char val[16];snprintf(val,sizeof val,"%d%%",pct);
  txt(t,enabled?val:"OFF",right?266:54,132,palette::ink(),panel,2,MC_DATUM);
  if(enabled&&goal>=0){
   snprintf(val,sizeof val,"GP%d",goal);
   txt(t,val,right?219:101,132,palette::muted(),panel,1,right?ML_DATUM:MR_DATUM);
  }
 }
 template<class D> static void arrow(D&t,Key k,bool held){
  const Rect r=keys[k];const int x=r.x+r.w/2,y=r.y+r.h/2,sign=k==LeftKey?-1:1;
  const uint16_t fill=held?palette::accent():palette::solid(),
                 ink=held?palette::solid():palette::solidInk();
  tile(t,r,fill,fill);
  t.fillTriangle(x-sign*7,y-7,x+sign*8,y,x-sign*7,y+7,ink);
 }
 public:
 void invalidate(){dirty_=true;}
 template<class D> void draw(D&t,const State&s){
  using namespace palette;
  const bool first=dirty_;
  const auto canvas=bg(), paper=panel(), fg=ink();
  const int enabled=BenchSettings::ekr.enabled, centre=BenchSettings::ekr.centre;
  t.startWrite();
  if(first){
   t.fillScreen(canvas);tile(t,{7,51,306,90},paper,edge());
   tile(t,{7,171,306,30},key(),edge());
  }
  if(first||old_.mode!=s.mode){
   mode(t,AutoKey,s.mode==bench::Auto,"AUTO",ui::Icon::Auto);
   mode(t,ManualKey,s.mode==bench::Manual,"MANUAL",ui::Icon::Hand);
   mode(t,CentreKey,s.mode==bench::Centre,"CENTRE",ui::Icon::Centre);
  }
  if(first||old_.selected!=s.selected){
   t.fillRect(106,56,108,17,paper);
   txt(t,s.selected==3?"S1 + S2 ACTIVE":s.selected==2?"S2 ACTIVE":"S1 ACTIVE",160,65,fg,paper,1,MC_DATUM);
  }
  const bool sensorsChanged=first||enabled!=enabled_;
  if(sensorsChanged||old_.selected!=s.selected||old_.goal1!=s.goal1||old_.goal2!=s.goal2||
      bench::coveredBeams(old_.a)!=bench::coveredBeams(s.a)||bench::coveredBeams(old_.b)!=bench::coveredBeams(s.b))optical(t,s,enabled);
  if(sensorsChanged||old_.a!=s.a||old_.goal1!=s.goal1)sensorText(t,false,s.a,s.goal1,enabled&1);
  if(sensorsChanged||old_.b!=s.b||old_.goal2!=s.goal2)sensorText(t,true,s.b,s.goal2,enabled&2);

  if(first||s.feedback!=old_.feedback||s.unavailable!=old_.unavailable||s.mode!=old_.mode||centre!=centre_){
   t.fillRect(7,143,306,25,canvas);
   const bool unavailable=s.unavailable||s.feedback<0;
   txt(t,unavailable?"FB N/A":"NMR POS",9,155,fg,canvas,2,ML_DATUM);
   tile(t,{77,150,154,11},rail(),edge());
   char b[12];
   if(!unavailable){
    if(const int w=(152*bench::clamp(s.feedback,0,100)+50)/100)t.fillRect(78,151,w,9,fill());
    t.fillRect(78+151*centre/100,147,2,17,fg);
    snprintf(b,sizeof b,"%d%%",s.feedback);
   }else snprintf(b,sizeof b,"--");
   txt(t,b,240,155,fg,canvas,2,ML_DATUM);
   if(s.mode==bench::Centre)txt(t,"SWAP",307,156,muted(),canvas,1,MR_DATUM);
  }
  if(first||s.gain!=old_.gain){
   char b[12];snprintf(b,sizeof b,"%d",s.gain);
   t.fillRect(58,173,46,27,key());
   txt(t,"GAIN",67,175,muted(),key());
   txt(t,b,67,183,fg,key(),2);
   t.fillRect(67,197,31,2,edge());
   if(const int n=31*bench::clamp(s.gain,0,100)/100)t.fillRect(67,197,n,2,fill());
  }
  if(first||s.current!=old_.current||(s.alarm==2)!=(old_.alarm==2)){
   char b[12];snprintf(b,sizeof b,"%d%%",s.current);
   const auto cur=s.alarm==2?visual::fault():fg;
   t.fillRect(215,173,49,27,key());
   txt(t,"CUR",253,180,s.alarm==2?cur:muted(),key(),1,MR_DATUM);
   txt(t,b,253,190,cur,key(),2,MR_DATUM);
   t.fillRect(220,197,33,2,edge());
   if(const int n=33*bench::clamp(s.current,0,100)/100)t.fillRect(220,197,n,2,s.alarm==2?cur:fill());
  }
  const int delta=fromGp(s.measured,s.target);
  if(first||delta!=fromGp(old_.measured,old_.target)||s.target!=old_.target){
   t.fillRect(105,173,109,27,key());
   char b[26];snprintf(b,sizeof b,"GUIDE POINT %d%%",bench::adcPercent(s.target));
   txt(t,b,160,180,muted(),key(),1,MC_DATUM);
   snprintf(b,sizeof b,"FROM GP %+d pp",delta);txt(t,b,160,192,fg,key(),1,MC_DATUM);
  }
  if(first||(s.held==LeftKey)!=(old_.held==LeftKey))arrow(t,LeftKey,s.held==LeftKey);
  if(first||(s.held==RightKey)!=(old_.held==RightKey))arrow(t,RightKey,s.held==RightKey);
  if(first||s.alarm!=old_.alarm||s.mode!=old_.mode){
   static const char* status[]={"BENCH OK","PWM ERROR","OVER CURRENT","EDGE LOST","GAIN NOT SAVED","MOTOR TIMEOUT","LEFT LIMIT","RIGHT LIMIT",
      "24 V RANGE","INTERLOCK","PANEL LOCK","PANEL LINK LOST","S3 LINE LOST","MOTOR DRIVER FAULT"};
   const bool fault=s.alarm>0&&unsigned(s.alarm)<sizeof(status)/sizeof(*status);
   const auto bar=fault?alarmBg():solid();
   t.fillRect(0,208,320,32,bar);
   if(!fault){
    t.fillTriangle(10,222,28,222,19,232,accent());
    t.fillTriangle(10,222,14,217,21,222,accent());t.fillTriangle(17,222,24,217,28,222,accent());
   }
   txt(t,fault?status[s.alarm]:status[0],fault?8:35,225,fault?visual::fault():solidInk(),bar,2,ML_DATUM);
   const char* help=s.alarm>=8?"DEMO | TAP MANUAL":s.alarm==bench::RunTimeout?"REVERSE TO RECOVER":
     s.mode==bench::Auto?"ARROWS SET GAIN":s.mode==bench::Manual?"HOLD MANUAL: SETTINGS":"NMR: TAP TO SWAP";
   txt(t,help,312,225,fault?fg:accent(),bar,1,MR_DATUM);
  }
  t.endWrite();old_=s;dirty_=false;enabled_=enabled;centre_=centre;
 }
};
}
