#include "BenchSettings.h"
#include "LCD.h"
#include "UiIcons.h"
#include <Preferences.h>
#include <cstdio>

namespace BenchSettings {
using namespace bench;
Screen screen = Main;
Config config;
CurrentTrip trip;
namespace {
int row = 0, pendingLimit = 0;
uint32_t lastUpdate = 0;
int shown[4] = {-1,-1,-1,-1};
constexpr Rect sensorMenu{15,81,82,82}, currentMenu{119,81,82,82}, menuBack{223,81,82,82};
constexpr Rect minKey{8,199,72,32}, maxKey{86,199,72,32}, resetKey{164,199,72,32}, backKey{242,199,70,32};
constexpr Rect minusKey{12,84,62,40}, plusKey{246,84,62,40};
constexpr Rect saveKey{8,199,86,32}, clearKey{101,199,132,32};
const uint8_t gpio[] = {32,33,35,25};
const char* names[] = {"S1","S2","NAMUR","CURRENT"};

void label(TFT_eSPI& t, int x, int y, const char* str, uint16_t ink=TFT_WHITE, uint16_t bg=TFT_BLACK) {
  t.setTextSize(1);
  t.setTextDatum(TL_DATUM);
  t.setTextColor(ink,bg);
  t.drawString(str,x,y,2);
}
void button(TFT_eSPI& t, Rect r, const char* str) {
  t.fillRoundRect(r.x,r.y,r.w,r.h,4,TFT_CYAN);
  t.setTextSize(1);
  t.setTextDatum(MC_DATUM);
  t.setTextColor(TFT_BLACK,TFT_CYAN);
  t.drawString(str,r.x+r.w/2,r.y+r.h/2,2);
  t.setTextDatum(TL_DATUM);
}
void tile(TFT_eSPI& t, Rect r, ui::Icon icon, const char* text) {
  t.fillRect(r.x,r.y,r.w,r.h,TFT_CYAN);
  t.fillRect(r.x+2,r.y+2,r.w-4,r.h-4,TFT_WHITE);
  ui::drawIcon(t,icon,r.x+17,r.y+17,2,TFT_BLACK,TFT_WHITE);
  t.setTextSize(1);
  t.setTextDatum(MC_DATUM);
  t.setTextColor(TFT_WHITE,TFT_BLACK);
  t.drawString(text,r.x+r.w/2,r.y+r.h+15,2);
  t.setTextDatum(TL_DATUM);
}
int rowY(int i) { return 51+i*26; }
void message(TFT_eSPI& t,const char* s,uint16_t ink=TFT_YELLOW) {
  t.fillRect(8,172,304,23,TFT_BLACK);
  label(t,10,174,s,ink);
}
bool persist(const Config& next) {
  Preferences prefs;
  if (!prefs.begin("wg-bench-cfg", false)) return false;
  return prefs.putBytes("config-v1",&next,sizeof next)==sizeof next;
}
void draw(TFT_eSPI& t, const int raw[4]) {
  t.fillScreen(TFT_BLACK);
  for (int& s : shown) s=-1;
  if (screen==Menu) {
    label(t,12,12,"MANUAL SETTINGS",TFT_YELLOW);
    label(t,12,35,"Select a tile. Bench PWM is off.");
    tile(t,sensorMenu,ui::Icon::Sensor,"SENSORS");
    tile(t,currentMenu,ui::Icon::Current,"MAX CURRENT");
    tile(t,menuBack,ui::Icon::Back,"BACK");
  } else if (screen==Sensors) {
    label(t,10,6,"ADC / SENSOR SETUP  (PWM OFF)",TFT_YELLOW);
    label(t,10,30,"INPUT / PIN"); label(t,135,30,"RAW"); label(t,221,30,"MIN / MAX");
    for (int i=0;i<4;++i) {
      int y=rowY(i);
      char buf[32];
      t.fillRect(8,y,118,22,TFT_DARKGREY);
      snprintf(buf,sizeof buf,"%s  GPIO%d",names[i],gpio[i]);
      label(t,11,y+3,buf,i==row?TFT_YELLOW:TFT_WHITE,TFT_DARKGREY);
      if (i<3) snprintf(buf,sizeof buf,"%4u / %4u",unsigned(config.sensor[i].lo),unsigned(config.sensor[i].hi));
      else snprintf(buf,sizeof buf,"SIM ONLY");
      label(t,220,y+3,buf);
    }
    message(t,"Turn each pot; raw range 0-4095");
    button(t,minKey,"SET MIN"); button(t,maxKey,"SET MAX");
    button(t,resetKey,"RESET"); button(t,backKey,"BACK");
  } else if (screen==Limit) {
    label(t,10,8,"MAX CURRENT (SIMULATED)",TFT_YELLOW);
    label(t,10,30,"Bench PWM trip only. Not motor protection.");
    label(t,10,53,"Limit as % of the CURRENT pot:");
    button(t,minusKey,"- 5"); button(t,plusKey,"+ 5");
    char buf[26];
    if (pendingLimit) snprintf(buf,sizeof buf,"%d%%",pendingLimit);
    else snprintf(buf,sizeof buf,"OFF");
    label(t,143,95,buf,TFT_CYAN);
    message(t,trip.latched?"TRIPPED: lower pot, then CLEAR":"PWM is off while in Settings");
    button(t,saveKey,"SAVE"); button(t,clearKey,"CLEAR TRIP"); button(t,backKey,"BACK");
  }
  lastUpdate=millis()-100;
  if(raw) live(t,raw);
}
}
void load() {
  Config candidate;
  Preferences prefs;
  if (prefs.begin("wg-bench-cfg", true) && prefs.getBytesLength("config-v1")==sizeof candidate &&
      prefs.getBytes("config-v1",&candidate,sizeof candidate)==sizeof candidate &&
      candidate.valid()) config=candidate;
}
void open(TFT_eSPI& t) {
  screen=Menu;
  draw(t,nullptr);
}
void tap(TFT_eSPI& t, int x, int y, const int raw[4]) {
  if (screen==Menu) {
    if (menuBack.hit(x,y)) {screen=Main; return;}
    if (sensorMenu.hit(x,y)) screen=Sensors;
    else if (currentMenu.hit(x,y)) {screen=Limit; pendingLimit=config.limit;}
    else return;
    draw(t,raw);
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
    if (!persist(next)) {message(t,"Not saved; settings unchanged",TFT_RED);return;}
    config=next;draw(t,raw);message(t,reset?"Range reset":"Sensor range saved",TFT_GREEN);
  } else if (screen==Limit) {
    if (backKey.hit(x,y)) {screen=Menu;draw(t,raw);return;}
    if (minusKey.hit(x,y) || plusKey.hit(x,y)) {
      pendingLimit=clamp(pendingLimit+(plusKey.hit(x,y)?5:-5),0,100);draw(t,raw);
    } else if (saveKey.hit(x,y)) {
      Config next=config;next.limit=pendingLimit;
      if (!persist(next)) {message(t,"Not saved; settings unchanged",TFT_RED);return;}
      config=next;draw(t,raw);message(t,"Current limit saved",TFT_GREEN);
    } else if (clearKey.hit(x,y)) {
      if (trip.clear(config,raw[3])) {draw(t,raw);message(t,"Trip cleared",TFT_GREEN);}
      else message(t,"Lower CURRENT pot before clearing",TFT_RED);
    }
  }
}
void live(TFT_eSPI& t,const int raw[4]) {
  if (uint32_t(millis()-lastUpdate)<100) return;
  lastUpdate=millis();
  if (screen==Sensors) {
    for (int i=0;i<4;++i) {
      if(raw[i]==shown[i]) continue;
      shown[i]=raw[i];
      char buf[12];snprintf(buf,sizeof buf,"%4d",raw[i]);
      t.fillRect(134,rowY(i),70,22,TFT_BLACK);
      label(t,137,rowY(i)+3,buf,TFT_CYAN);
    }
  } else if (screen==Limit && raw[3]!=shown[3]) {
    shown[3]=raw[3];
    char buf[45];
    snprintf(buf,sizeof buf,"CURRENT raw %d / 4095   (%d%%)",raw[3],adcPercent(raw[3]));
    t.fillRect(8,137,304,23,TFT_BLACK);
    label(t,10,139,buf,TFT_CYAN);
    t.fillRect(8,155,304,16,TFT_BLACK);
    if (trip.above(config,raw[3])) label(t,10,155,"OVER CURRENT",TFT_RED);
  }
}
}
