#include "BenchSettings.h"
#include "LCD.h"
#include "UiIcons.h"
#include "DisplayPrefs.h"
#include <Preferences.h>
#include <cstdio>

namespace visual { Prefs prefs; }

namespace BenchSettings {
using namespace bench;
Screen screen = Main;
Config config;
GuideConfig guide;
uint16_t centreGain=1;
CurrentTrip trip;
namespace {
int row = 0, pendingLimit = 0, editProfile=0, materialSensor=0, pendingTarget=2048, capturedClear=-1;
uint32_t lastUpdate = 0;
int shown[4] = {-1,-1,-1,-1};
constexpr Rect sensorMenu{6,75,68,68}, guideMenu{86,75,68,68};
constexpr Rect displayMenu{8,194,99,36};
constexpr Rect darkKey{8,55,145,38}, lightKey{165,55,147,38};
constexpr Rect dimKey{8,117,69,38}, brightKey{243,117,69,38};
constexpr Rect teachMenu{166,75,68,68}, currentMenu{246,75,68,68}, menuBack{213,194,99,36};
constexpr Rect profileButtons[3]={{8,32,96,31},{112,32,96,31},{216,32,96,31}};
constexpr Rect captureClear{8,104,145,38}, captureCovered{165,104,147,38};
constexpr Rect teachPoint{103,199,126,32};
constexpr Rect minKey{8,199,72,32}, maxKey{86,199,72,32}, resetKey{164,199,72,32}, backKey{242,199,70,32};
constexpr Rect minusKey{12,84,62,40}, plusKey{246,84,62,40};
constexpr Rect saveKey{8,199,86,32}, clearKey{101,199,132,32};
const uint8_t gpio[] = {32,33,35,25};
const char* names[] = {"S1","S2","NAMUR","CURRENT"};

void label(TFT_eSPI& t, int x, int y, const char* str,
           uint16_t ink=visual::white(), uint16_t bg=visual::bg()) {
  t.setTextFont(2);
  t.setTextSize(1);
  t.setTextDatum(TL_DATUM);
  t.setTextColor(ink,bg);
  t.drawString(str,x,y,2);
}
void button(TFT_eSPI& t, Rect r, const char* str) {
  t.fillRoundRect(r.x,r.y,r.w,r.h,4,visual::button());
  t.drawRoundRect(r.x,r.y,r.w,r.h,4,visual::outline());
  t.setTextFont(2);
  t.setTextSize(1);
  t.setTextDatum(MC_DATUM);
  t.setTextColor(visual::white(),visual::button());
  t.drawString(str,r.x+r.w/2,r.y+r.h/2,2);
  t.setTextDatum(TL_DATUM);
}
constexpr int captionSpace=41;
bool tileHit(Rect r,int x,int y) {
  return Rect{r.x,r.y,r.w,r.h+captionSpace}.hit(x,y);
}
void tile(TFT_eSPI& t, Rect r, ui::Icon icon, const char* first, const char* second=nullptr) {
  t.fillRect(r.x,r.y,r.w,r.h,visual::cyan());
  t.fillRect(r.x+2,r.y+2,r.w-4,r.h-4,visual::panel());
  ui::drawIcon(t,icon,r.x+(r.w-48)/2,r.y+(r.h-48)/2,2,visual::white(),visual::panel());
  t.setTextFont(2); // clear any inherited GFX font before measuring/drawing
  t.setTextSize(1);
  t.setTextDatum(MC_DATUM);
  t.setTextColor(visual::white(),visual::bg());
  auto line=[&](const char* text,int y) {
    // Each line gets a separate measured, centred box under its own icon.
    const int font=t.textWidth(text,2)<=r.w-4 ? 2 : 1;
    t.drawString(text,r.x+r.w/2,y,font);
  };
  line(first,r.y+r.h+(second?11:19));
  if(second)line(second,r.y+r.h+28);
  t.setTextDatum(TL_DATUM);
}
int rowY(int i) { return 51+i*26; }
void message(TFT_eSPI& t,const char* s,uint16_t ink=visual::marker()) {
  t.fillRect(8,172,304,23,visual::bg());
  label(t,10,174,s,ink);
}
bool persist(const Config& next) {
  Preferences prefs;
  if (!prefs.begin("wg-bench-cfg", false)) return false;
  return prefs.putBytes("config-v1",&next,sizeof next)==sizeof next;
}
bool persistGuide(const GuideConfig& next) {
  Preferences prefs;
  if (!prefs.begin("wg-bench-cfg", false)) return false;
  return prefs.putBytes("guide-v1",&next,sizeof next)==sizeof next;
}
int profileReading(const int raw[4]) {
  return guideReading(guide,editProfile+1,raw,config.sensor[0].scale(raw[0]),config.sensor[1].scale(raw[1]));
}
void draw(TFT_eSPI& t, const int raw[4]) {
  t.fillScreen(visual::bg());
  for (int& s : shown) s=-1;
  if (screen==Menu) {
    label(t,12,12,"Manual settings",visual::marker());
    label(t,12,35,"PWM is off while in Settings.");
    tile(t,sensorMenu,ui::Icon::Sensor,"Sensors");
    tile(t,guideMenu,ui::Icon::Centre,"Guide","point");
    tile(t,teachMenu,ui::Icon::Auto,"Material","teach");
    tile(t,currentMenu,ui::Icon::Current,"Max","current");
    button(t,displayMenu,"DISPLAY");
    button(t,menuBack,"BACK");
  } else if (screen==DisplaySetup) {
    label(t,10,9,"DISPLAY SETTINGS",visual::marker());
    label(t,10,34,"High contrast theme");
    button(t,darkKey,visual::prefs.light?"Dark":"[ Dark ]");
    button(t,lightKey,visual::prefs.light?"[ Light ]":"Light");
    label(t,10,99,"Image brightness (software)");
    button(t,dimKey,"- 10");button(t,brightKey,"+ 10");
    char val[16];snprintf(val,sizeof val,"%u%%",unsigned(visual::prefs.level));
    label(t,145,129,val,visual::cyan());
    label(t,10,167,"LCD backlight is fixed on this board.");
    button(t,backKey,"BACK");
  } else if (screen==GuidePoint) {
    label(t,10,7,"GUIDE POINT  (PWM OFF)",visual::marker());
    button(t,profileButtons[0],editProfile==0?"[ S1 ]":"S1");
    button(t,profileButtons[1],editProfile==1?"[ S2 ]":"S2");
    button(t,profileButtons[2],editProfile==2?"[ S1+S2 ]":"S1+S2");
    button(t,minusKey,"- 1%");button(t,plusKey,"+ 1%");
    char buf[45];
    snprintf(buf,sizeof buf,"Target %d%%",adcPercent(pendingTarget));
    label(t,109,97,buf,visual::cyan());
    message(t,"Tap Teach, then Save.");
    button(t,saveKey,"SAVE");button(t,teachPoint,"TEACH");button(t,backKey,"BACK");
  } else if (screen==MaterialSetup) {
    label(t,10,7,"MATERIAL TEACH  (PWM OFF)",visual::marker());
    button(t,profileButtons[0],materialSensor==0?"[ S1 ]":"S1");
    button(t,profileButtons[1],materialSensor==1?"[ S2 ]":"S2");
    button(t,captureClear,"1. CAPTURE CLEAR");button(t,captureCovered,"2. COVERED + SAVE");
    char buf[49];const auto& m=guide.material[materialSensor];
    if (m.ready()) snprintf(buf,sizeof buf,"Saved clear %u   covered %u",unsigned(m.clear),unsigned(m.covered));
    else snprintf(buf,sizeof buf,"Not taught. Edge alarm is off.");
    label(t,10,148,buf);
    message(t,capturedClear<0?"Clear beam, or turn pot to one end.":"Cover beam, or turn pot to other end.");
    button(t,saveKey,"RESET");button(t,backKey,"BACK");
  } else if (screen==Sensors) {
    label(t,10,6,"ADC / SENSOR SETUP  (PWM OFF)",visual::marker());
    label(t,10,30,"INPUT / PIN"); label(t,135,30,"RAW"); label(t,221,30,"MIN / MAX");
    for (int i=0;i<4;++i) {
      int y=rowY(i);
      char buf[32];
      t.fillRect(8,y,118,22,visual::button());
      snprintf(buf,sizeof buf,"%s  GPIO%d",names[i],gpio[i]);
      label(t,11,y+3,buf,i==row?visual::marker():visual::white(),visual::button());
      if (i<3) snprintf(buf,sizeof buf,"%4u / %4u",unsigned(config.sensor[i].lo),unsigned(config.sensor[i].hi));
      else snprintf(buf,sizeof buf,"SIM ONLY");
      label(t,220,y+3,buf);
    }
    message(t,"Turn each pot; raw range 0-4095");
    button(t,minKey,"SET MIN"); button(t,maxKey,"SET MAX");
    button(t,resetKey,"RESET"); button(t,backKey,"BACK");
  } else if (screen==Limit) {
    label(t,10,8,"MAX CURRENT (SIMULATED)",visual::marker());
    label(t,10,30,"Bench simulation. No motor protection.");
    label(t,10,53,"Limit as % of the CURRENT pot:");
    button(t,minusKey,"- 5"); button(t,plusKey,"+ 5");
    char buf[26];
    if (pendingLimit) snprintf(buf,sizeof buf,"%d%%",pendingLimit);
    else snprintf(buf,sizeof buf,"OFF");
    label(t,143,95,buf,visual::cyan());
    message(t,trip.latched?"TRIPPED: lower pot, then CLEAR":"PWM is off while in Settings");
    button(t,saveKey,"SAVE"); button(t,clearKey,"CLEAR TRIP"); button(t,backKey,"BACK");
  }
  lastUpdate=millis()-100;
  if(raw) live(t,raw);
}
}
void load() {
  Config candidate;
  GuideConfig g;
  Preferences prefs;
  if (!prefs.begin("wg-bench-cfg", true)) return;
  if (prefs.getBytesLength("config-v1")==sizeof candidate &&
      prefs.getBytes("config-v1",&candidate,sizeof candidate)==sizeof candidate &&
      candidate.valid()) config=candidate;
  if (prefs.getBytesLength("guide-v1")==sizeof g &&
      prefs.getBytes("guide-v1",&g,sizeof g)==sizeof g && g.valid()) guide=g;
  visual::Prefs display;
  if(prefs.getBytesLength("display-v1")==sizeof display &&
     prefs.getBytes("display-v1",&display,sizeof display)==sizeof display && display.valid())
    visual::prefs=display;
  uint16_t c;
  if(prefs.getBytesLength("centre-gain")==sizeof c &&
     prefs.getBytes("centre-gain",&c,sizeof c)==sizeof c && c<=gainMax) centreGain=c;
}
bool saveGuide(const GuideConfig& next) {
  if(!next.valid()||!persistGuide(next))return false;
  guide=next;
  return true;
}
bool saveCentreGain(uint16_t value) {
  Preferences prefs;
  if(value>gainMax || !prefs.begin("wg-bench-cfg",false) ||
     prefs.putBytes("centre-gain",&value,sizeof value)!=sizeof value)return false;
  centreGain=value;
  return true;
}
void open(TFT_eSPI& t) {
  screen=Menu;
  draw(t,nullptr);
}
void tap(TFT_eSPI& t, int x, int y, const int raw[4]) {
  if (screen==Menu) {
    if (menuBack.hit(x,y)) {screen=Main; return;}
    if (tileHit(sensorMenu,x,y)) screen=Sensors;
    else if (tileHit(currentMenu,x,y)) {screen=Limit; pendingLimit=config.limit;}
    else if (tileHit(guideMenu,x,y)) {screen=GuidePoint; pendingTarget=guide.profiles[editProfile].target;}
    else if (tileHit(teachMenu,x,y)) {screen=MaterialSetup; capturedClear=-1;}
    else if (displayMenu.hit(x,y)) screen=DisplaySetup;
    else return;
    draw(t,raw);
  } else if (screen==DisplaySetup) {
    if(backKey.hit(x,y)){screen=Menu;draw(t,raw);return;}
    auto next=visual::prefs;
    if(darkKey.hit(x,y))next.light=0;
    else if(lightKey.hit(x,y))next.light=1;
    else if(dimKey.hit(x,y))next.level=clamp(next.level-10,60,100);
    else if(brightKey.hit(x,y))next.level=clamp(next.level+10,60,100);
    else return;
    if(next.light==visual::prefs.light&&next.level==visual::prefs.level)return;
    Preferences store;
    if(!store.begin("wg-bench-cfg",false)||store.putBytes("display-v1",&next,sizeof next)!=sizeof next){
      message(t,"Display settings not saved",visual::fault());return;
    }
    visual::prefs=next;
    draw(t,raw);
  } else if (screen==GuidePoint) {
    if (backKey.hit(x,y)) {screen=Menu;draw(t,raw);return;}
    for(int i=0;i<3;++i) if(profileButtons[i].hit(x,y)) {
      editProfile=i;pendingTarget=guide.profiles[i].target;draw(t,raw);return;
    }
    if(minusKey.hit(x,y)||plusKey.hit(x,y)) {
      pendingTarget=clamp(pendingTarget+(plusKey.hit(x,y)?41:-41),0,4095);
      draw(t,raw);
    } else if (teachPoint.hit(x,y)) {
      if(guideMissing(guide,editProfile+1,raw)){
        message(t,"Move the edge back into range.",visual::fault());return;
      }
      pendingTarget=profileReading(raw);draw(t,raw);message(t,"Captured. Tap SAVE to keep it.");
    } else if(saveKey.hit(x,y)) {
      GuideConfig next=guide;next.profiles[editProfile].target=pendingTarget;
      if(!persistGuide(next)){message(t,"Not saved; settings unchanged",visual::fault());return;}
      guide=next;draw(t,raw);message(t,"Guide point saved",visual::cyan());
    }
  } else if(screen==MaterialSetup) {
    if (backKey.hit(x,y)) {screen=Menu;draw(t,raw);return;}
    for(int i=0;i<2;++i) if(profileButtons[i].hit(x,y)){
      materialSensor=i;capturedClear=-1;draw(t,raw);return;
    }
    const int value=clamp(raw[materialSensor],0,4095);
    if(captureClear.hit(x,y)){capturedClear=value;draw(t,raw);return;}
    const bool reset=saveKey.hit(x,y);
    if(!reset&&!captureCovered.hit(x,y))return;
    GuideConfig next=guide;
    if(reset) next.material[materialSensor]=bench::Material{};
    else {
      if(capturedClear<0){message(t,"Capture CLEAR first",visual::fault());return;}
      auto& m=next.material[materialSensor];
      m.clear=capturedClear;m.covered=value;
      if(!m.ready()){message(t,"Too little change: need 128 counts.",visual::fault());return;}
    }
    if(!persistGuide(next)){message(t,"Not saved; settings unchanged",visual::fault());return;}
    guide=next;capturedClear=-1;
    draw(t,raw);message(t,reset?"Material setup reset":"Saved. Edge-loss alarm armed.",visual::cyan());
  } else if (screen==Sensors) {
    if (backKey.hit(x,y)) {screen=Menu;draw(t,raw);return;}
    for (int i=0;i<3;++i)
      if (Rect{8,rowY(i),118,22}.hit(x,y)) {row=i;draw(t,raw);return;}
    bool hi=maxKey.hit(x,y), lo=minKey.hit(x,y), reset=resetKey.hit(x,y);
    if (!hi && !lo && !reset) return;
    Config next=config;
    if (reset) next.sensor[row]=SensorRange{};
    else if (!next.sensor[row].capture(hi,raw[row])) {
      message(t,"Rejected: min/max too close or reversed");return;
    }
    if (!persist(next)) {message(t,"Not saved; settings unchanged",visual::fault());return;}
    config=next;draw(t,raw);message(t,reset?"Range reset":"Sensor range saved",visual::cyan());
  } else if (screen==Limit) {
    if (backKey.hit(x,y)) {screen=Menu;draw(t,raw);return;}
    if (minusKey.hit(x,y) || plusKey.hit(x,y)) {
      pendingLimit=clamp(pendingLimit+(plusKey.hit(x,y)?5:-5),0,100);draw(t,raw);
    } else if (saveKey.hit(x,y)) {
      Config next=config;next.limit=pendingLimit;
      if (!persist(next)) {message(t,"Not saved; settings unchanged",visual::fault());return;}
      config=next;draw(t,raw);message(t,"Current limit saved",visual::cyan());
    } else if (clearKey.hit(x,y)) {
      if (trip.clear(config,raw[3])) {draw(t,raw);message(t,"Trip cleared",visual::cyan());}
      else message(t,"Lower CURRENT pot before clearing",visual::fault());
    }
  }
}
void live(TFT_eSPI& t,const int raw[4]) {
  if (uint32_t(millis()-lastUpdate)<100) return;
  lastUpdate=millis();
  if(screen==GuidePoint || screen==MaterialSetup) {
    const int value=screen==GuidePoint?profileReading(raw):raw[materialSensor];
    if(value==shown[0])return;
    shown[0]=value;
    char buf[52];
    t.fillRect(8,66,304,17,visual::bg());
    if(screen==GuidePoint)
      snprintf(buf,sizeof buf,"Live %d%%   Saved gain %u",adcPercent(value),unsigned(guide.profiles[editProfile].gain));
    else if(capturedClear>=0)
      snprintf(buf,sizeof buf,"Live raw %d   captured clear %d",value,capturedClear);
    else snprintf(buf,sizeof buf,"Live raw %d / 4095",value);
    label(t,10,66,buf,visual::cyan());
  } else if (screen==Sensors) {
    for (int i=0;i<4;++i) {
      if(raw[i]==shown[i]) continue;
      shown[i]=raw[i];
      char buf[12];snprintf(buf,sizeof buf,"%4d",raw[i]);
      t.fillRect(134,rowY(i),70,22,visual::bg());
      label(t,137,rowY(i)+3,buf,visual::cyan());
    }
  } else if (screen==Limit && raw[3]!=shown[3]) {
    shown[3]=raw[3];
    char buf[45];
    snprintf(buf,sizeof buf,"CURRENT raw %d / 4095   (%d%%)",raw[3],adcPercent(raw[3]));
    t.fillRect(8,137,304,23,visual::bg());
    label(t,10,139,buf,visual::cyan());
    t.fillRect(8,155,304,16,visual::bg());
    if (trip.above(config,raw[3])) label(t,10,155,"OVER CURRENT",visual::fault());
  }
}
}
