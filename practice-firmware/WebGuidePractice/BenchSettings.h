#pragma once
#include "Control.h"
#include "Guide.h"
#include "EkrBench.h"

namespace bench {
struct SensorRange {
  uint16_t lo = 0, hi = 4095;
  bool valid() const { return hi <= 4095 && int(hi) - int(lo) >= 128; }
  int scale(int raw) const {
    if (!valid()) return clamp(raw, 0, 4095);
    int span = hi - lo;
    return (clamp(raw - lo, 0, span) * 4095 + span / 2) / span;
  }
  bool capture(bool top, int raw) {
    SensorRange next = *this;
    if (top) next.hi = clamp(raw, 0, 4095);
    else next.lo = clamp(raw, 0, 4095);
    if (!next.valid()) return false;
    *this = next;
    return true;
  }
};
struct Config {
  SensorRange sensor[3];
  uint16_t limit = 0; // 0 = disabled; otherwise % of simulated input
  bool valid() const {
    return limit <= 100 && limit % 5 == 0 &&
        sensor[0].valid() && sensor[1].valid() && sensor[2].valid();
  }
};
inline int adcPercent(int raw) { return (clamp(raw, 0, 4095) * 100 + 2047) / 4095; }
struct CurrentTrip {
  bool latched = false;
  bool above(const Config& cfg, int raw) const {
    return cfg.limit && clamp(raw, 0, 4095) * 100 > 4095 * cfg.limit;
  }
  int gate(const Config& cfg, int raw, int requested) {
    if (above(cfg, raw)) latched = true;
    return latched ? 0 : requested;
  }
  bool clear(const Config& cfg, int raw) {
    if (above(cfg, raw)) return false;
    latched = false;
    return true;
  }
};
struct Rect {
  int x,y,w,h;
  bool hit(int px,int py) const { return px>=x && px<x+w && py>=y && py<y+h; }
};
constexpr uint32_t settingsHoldMs = 1000;
}

class TFT_eSPI;
namespace BenchSettings {
enum Screen { Main, Menu, Sensors, Limit, GuidePoint, MaterialSetup, DisplaySetup, EkrMenu, EkrGuiding, EkrActuator, EkrFaultDemo, EkrInterfaces, EkrSystem };
extern Screen screen;
extern bench::Config config;
extern bench::GuideConfig guide;
extern uint16_t centreGain;
extern bench::EkrOptions ekr;
extern int demo;
bool saveGuide(const bench::GuideConfig& next);
bool saveCentreGain(uint16_t value);
extern bench::CurrentTrip trip;
void load();
void open(TFT_eSPI& tft);
void tap(TFT_eSPI& tft, int x, int y, const int raw[4]);
void live(TFT_eSPI& tft, const int raw[4]);
}
