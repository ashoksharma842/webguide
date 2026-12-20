#include "../WebGuidePractice/Control.h"
#include <cassert>
#include <cstdio>
#include <climits>
using namespace bench;
#define CHECK(x) do { assert((x)); ++checks; } while (0)
int main() {
  unsigned checks = 0;
  for (int gain = 0; gain <= gainMax; ++gain) {
    for (int adc = 0; adc <= 4095; ++adc) {
      int q = correction(adc, gain);
      CHECK(q >= -100 && q <= 100);
      if (!gain || (adc >= midpoint - deadband && adc <= midpoint + deadband)) CHECK(q == 0);
      if (adc > 0) CHECK(q <= correction(adc - 1, gain));
      if (gain > 0) {
        int old = correction(adc, gain - 1);
        CHECK(q*q >= old*old);
      }
    }
  }
  CHECK(correction(0, 100) == 100);
  CHECK(correction(4095, 100) == -100);
  CHECK(correction(600, -1) == 0);
  CHECK(correction(600, 101) == correction(600, 100));
  CHECK(demand(Manual, 0, 4095, NamurPot, 100, 0) == 0);
  CHECK(demand(Manual, 0, 4095, NamurPot, 0, -1) == -80);
  CHECK(demand(Manual, 0, 4095, NamurPot, 0, 1) == 80);
  CHECK(demand(Auto, 0, 4095, NamurPot, 100, 1) > 0);
  CHECK(demand(Auto, midpoint, 4095, NamurPot, 100, 1) == 0);
  CHECK(demand(Centre, 0, 4095, NamurPot, 100, 1) < 0);
  CHECK(demand(Centre, 0, midpoint, NamurPot, 100, 1) == 0);
  CHECK(demand(Centre, 0, 4095, PositionUnavailable, 100, 1) == 0);
  Sequencer s;
  auto expect = [&](int req, uint32_t now, int dir, int pwm) {
    Drive a = s.step(req, now);
    CHECK(a.direction == dir && a.duty == pwm);
  };
  expect(0, 0, 0, 0);
  expect(256, 1, 1, 255);  // old narrowing produced zero
  expect(200, 2, 1, 255);  // old narrowing reduced duty
  expect(0, 3, 0, 0);
  expect(0, 4, 0, 0);     // centred next tick stays stopped
  expect(-80, 5, 0, 0);   // direction reversal remains blank
  expect(-80, 32, 0, 0);
  expect(-80, 33, -1, 204);
  expect(0, 34, 0, 0);    // manual release
  expect(-80, 35, -1, 204);
  expect(INT_MAX, 300, 0, 0); // long gap cannot bypass off-time
  expect(INT_MIN, 305, -1, 255);
  expect(INT_MAX, UINT32_MAX-5, 0, 0);
  expect(80, 23, 0, 0);
  expect(80, 24, 1, 204);  // time wrap
  std::printf("%u assertions passed (control math and drive sequencer)\n", checks);
}
