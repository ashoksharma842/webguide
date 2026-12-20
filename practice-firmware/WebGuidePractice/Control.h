// Pure control math: shared by the Arduino sketch and desktop regressions.
#pragma once
#include <stdint.h>
namespace bench {
constexpr int midpoint = 2048;
constexpr int deadband = 24;
constexpr int gainMax = 100;
constexpr int jogPercent = 80;
constexpr uint32_t dirBlankMs = 30;
enum Mode { Manual, Auto, Centre };
enum Source { NamurPot, PositionUnavailable };

inline int clamp(int x, int lo, int hi) {
  return x < lo ? lo : x > hi ? hi : x;
}
inline int correction(int adc, int gain) {
  const int error = midpoint - clamp(adc, 0, 4095);
  return (error >= -deadband && error <= deadband) ? 0 :
    clamp(error * clamp(gain, 0, gainMax) * 200 / 4095, -100, 100);
}
inline int demand(Mode mode, int edge, int namur, Source source, int gain, int jog) {
  if (mode == Manual) return clamp(jog, -1, 1) * jogPercent;
  if (mode == Auto) return correction(edge, gain);
  if (mode == Centre && source == NamurPot) return correction(namur, gain);
  return 0;
}

struct Drive {
  int direction, duty;
};
class Sequencer {
  int lastDirection_ = 0;
  uint32_t stoppedAt_ = 0;
  bool moving_ = false;
 public:
  Drive step(int request, uint32_t now) {
    int pct = clamp(request, -100, 100);
    int dir = (pct > 0) - (pct < 0);
    if (moving_ && dir != lastDirection_) {
      moving_ = false;
      stoppedAt_ = now;
      return {0, 0};
    }
    if (!dir || (lastDirection_ && dir != lastDirection_ &&
                 uint32_t(now - stoppedAt_) < dirBlankMs)) return {0, 0};
    lastDirection_ = dir;
    moving_ = true;
    return {dir, (pct * dir) * 255 / 100};
  }
};
}
