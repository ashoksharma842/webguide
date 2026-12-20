#pragma once
#include "LCD.h"
#include "BenchSettings.h"
#include "SensorDisplay.h"
#include "UiIcons.h"
#include "DisplayPrefs.h"
#include <cstdio>

namespace home {
using bench::Rect;
constexpr Rect keys[KeyCount]={{41,66,111,88},{168,66,111,88},
 {31,25,83,31},{118,25,83,31},{205,25,83,31},
 {75,183,44,32},{8,183,58,32},{254,183,58,32}};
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
class Display {
 State old_{};
 bool dirty_=true;
 template<class D> static void txt(D&t,const char*s,int x,int y,uint16_t ink,uint16_t paper,int font=1,int datum=TL_DATUM){
  t.setTextFont(font);t.setTextSize(1);t.setTextDatum(datum);t.setTextColor(ink,paper);t.drawString(s,x,y,font);
 }
 template<class D> static void tile(D&t,Rect r,uint16_t fill,uint16_t border){
  t.fillRoundRect(r.x,r.y,r.w,r.h,5,fill);
  t.drawRoundRect(r.x,r.y,r.w,r.h,5,border);
 }
 template<class D> static void mode(D&t,Key k,bool active,const char*s,ui::Icon icon){
  const Rect r=keys[k];const uint16_t fill=active?visual::amber():visual::button(), ink=active?visual::selectedInk():visual::white();
  tile(t,r,fill,active?visual::amber():visual::outline());
  ui::drawIcon(t,icon,r.x+5,r.y+4,1,ink,fill);
  txt(t,s,r.x+32,r.y+8,ink,fill,2);
 }
 template<class D> static void sensor(D&t,int channel,int pct,int gp,bool active,bool frame,bool number,bool field){
  const Rect r=keys[channel-1];const bool right=channel==2;const auto color=active?visual::cyan():visual::dim();
  if(frame){
   tile(t,r,visual::panel(),active?visual::cyan():visual::outline());
   txt(t,right?"S2":"S1",r.x+9,72,color,visual::panel(),2);
  }
  if(frame||number){
   char s[16];snprintf(s,sizeof s,"%d%%",pct);
   t.fillRect(r.x+64,69,39,20,visual::panel());
   txt(t,s,r.x+102,79,visual::white(),visual::panel(),2,MR_DATUM);
  }
  if(frame||field){
   t.fillRect(r.x+7,92,r.w-14,58,visual::panel());
   const int xa=r.x+10, xb=r.x+101, jaw=right?xb:xa;
   t.fillRect(xa,94,xb-xa+1,2,color);t.fillRect(xa,128,xb-xa+1,2,color);
   t.fillRect(jaw,94,2,36,color);
   const int first=r.x+18,last=first+72;
   for(int i=0;i<bench::beamCount;++i)
    if(bench::visibleBeam(right,i,pct))t.fillRect(first+8*i,100,2,23,color);
   if(gp>=0){
    char s[20];snprintf(s,sizeof s,"GP %d%%",gp);
    const int x=bench::guideMarkX(right,first,last,gp);
    t.fillTriangle(x,132,x-3,138,x+3,138,visual::marker());
    txt(t,s,r.x+r.w/2,145,visual::marker(),visual::panel(),1,MC_DATUM);
   }else txt(t,"STANDBY",r.x+r.w/2,145,visual::muted(),visual::panel(),1,MC_DATUM);
  }
 }
 template<class D> static void meter(D&t,int x,const char*name,int value,bool percent,bool first,bool warning){
  if(first){tile(t,{x,66,29,88},visual::panel(),visual::outline());txt(t,name,x+14,77,visual::muted(),visual::panel(),1,MC_DATUM);}
  t.fillRoundRect(x+10,88,9,46,2,visual::outline());
  const int n=(46*bench::clamp(value,0,100)+50)/100;
  if(n)t.fillRoundRect(x+10,134-n,9,n,n>2?2:0,warning?visual::fault():visual::cyan());
  char s[16];snprintf(s,sizeof s,"%d%s",value,percent?"%":"");
  t.fillRect(x+2,137,25,14,visual::panel());
  txt(t,s,x+14,145,warning?visual::fault():visual::white(),visual::panel(),1,MC_DATUM);
 }
 template<class D> static void arrow(D&t,Key k,bool held){
  const Rect r=keys[k];const int x=r.x+r.w/2,y=r.y+r.h/2,sign=k==LeftKey?-1:1;
  const uint16_t ink=held?visual::selectedInk():visual::white();
  tile(t,r,held?visual::amber():visual::button(),held?visual::amber():visual::outline());
  t.fillRect(x-7,y-1,15,3,ink);
  t.fillTriangle(x+sign*2,y-5,x+sign*10,y,x+sign*2,y+5,ink);
 }
 public:
 void invalidate(){dirty_=true;}
 template<class D> void draw(D&t,const State&s){
  const bool first=dirty_;
  t.startWrite();
  if(first){
   t.fillScreen(visual::bg());
   txt(t,"WEB GUIDE",8,3,visual::white(),visual::bg(),2);
   
   t.fillRect(8,20,304,1,visual::outline());t.fillRect(8,176,304,1,visual::outline());
  }
  if(first||old_.selected!=s.selected){
   tile(t,{266,4,46,14},visual::button(),visual::outline());txt(t,s.selected==3?"BOTH":"BENCH",289,11,s.selected==3?visual::cyan():visual::muted(),visual::button(),1,MC_DATUM);
  }
  if(first||old_.mode!=s.mode){
   mode(t,AutoKey,s.mode==bench::Auto,"Auto",ui::Icon::Auto);
   mode(t,ManualKey,s.mode==bench::Manual,"Manual",ui::Icon::Hand);
   mode(t,CentreKey,s.mode==bench::Centre,"Centre",ui::Icon::Centre);
  }
  const bool f=first||old_.selected!=s.selected;
  sensor(t,1,s.a,s.goal1,s.selected!=2,f,old_.a!=s.a,
         bench::coveredBeams(old_.a)!=bench::coveredBeams(s.a)||old_.goal1!=s.goal1);
  sensor(t,2,s.b,s.goal2,s.selected!=1,f,old_.b!=s.b,
         bench::coveredBeams(old_.b)!=bench::coveredBeams(s.b)||old_.goal2!=s.goal2);
  if(first||s.current!=old_.current||(s.alarm==2)!=(old_.alarm==2))meter(t,5,"CUR",s.current,true,first,s.alarm==2);
  if(first||s.gain!=old_.gain)meter(t,286,"GAIN",s.gain,false,first,false);
  const int delta=fromGp(s.measured,s.target);
  if(first||delta!=fromGp(old_.measured,old_.target)){
   t.fillRect(51,157,224,17,visual::bg());txt(t,"FROM GP",77,165,visual::muted(),visual::bg(),1,MC_DATUM);
   t.fillRect(118,165,105,2,visual::outline());t.fillRect(170,160,1,10,visual::muted());
   const int marker=170+bench::clamp(delta*52/50,-52,52);
   t.fillRoundRect(marker-2,161,4,8,1,visual::marker());
   char sgn[16];snprintf(sgn,sizeof sgn,"%+d pp",delta);txt(t,sgn,274,165,visual::white(),visual::bg(),1,MR_DATUM);
  }
  if(first||(s.held==LeftKey)!=(old_.held==LeftKey))arrow(t,LeftKey,s.held==LeftKey);
  if(first||(s.held==RightKey)!=(old_.held==RightKey))arrow(t,RightKey,s.held==RightKey);
  if(first||s.mode!=old_.mode||s.unavailable!=old_.unavailable){
   tile(t,keys[SourceKey],visual::button(),visual::outline());
   txt(t,s.mode==bench::Centre?(s.unavailable?"FB":"NMR"):"F/N",97,199,visual::white(),visual::button(),2,MC_DATUM);
  }
  if(first||s.feedback!=old_.feedback){
   t.fillRect(128,181,119,31,visual::bg());
   txt(t,s.feedback<0?"FB N/A":"NMR",130,188,visual::muted(),visual::bg(),1,TL_DATUM);
   t.fillRoundRect(130,200,114,7,2,visual::outline());
   if(s.feedback>=0){
    char v[8];snprintf(v,sizeof v,"%d%%",s.feedback);txt(t,v,244,190,visual::white(),visual::bg(),1,MR_DATUM);
    const int w=(114*s.feedback+50)/100;if(w)t.fillRoundRect(130,200,w,7,w>2?2:0,visual::cyan());
   }
  }
  if(first||s.alarm!=old_.alarm||s.mode!=old_.mode){
   static const char* status[]={"USB BENCH","PWM ERROR","OVER CURRENT","EDGE LOST","GAIN NOT SAVED","MOTOR TIMEOUT","LEFT LIMIT","RIGHT LIMIT",
     "24 V RANGE","INTERLOCK","PANEL LOCK","PANEL LINK LOST","S3 LINE LOST","MOTOR DRIVER FAULT"};
   t.fillRect(0,221,320,19,visual::panel());t.fillRect(0,221,320,1,visual::outline());
   txt(t,status[s.alarm],8,226,s.alarm?visual::fault():visual::muted(),visual::panel(),1);
   if(s.alarm>=8)txt(t,"DEMO | Tap Manual",312,230,visual::white(),visual::panel(),1,MR_DATUM);
   else if(s.alarm==bench::RunTimeout)txt(t,"Reverse to recover",312,230,visual::white(),visual::panel(),1,MR_DATUM);
   else if(s.mode==bench::Manual)txt(t,"Hold Manual for settings",312,230,visual::white(),visual::panel(),1,MR_DATUM);
  }
  t.endWrite();old_=s;dirty_=false;
 }
};
}

