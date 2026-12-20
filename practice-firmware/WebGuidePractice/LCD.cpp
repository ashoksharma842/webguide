/**
* Module : lcd.cpp
* Project : Web Guide Controller
* Originated : 2021.11.12
*
* Overview : definations required for displaying of web guide.
*
*/
#include "LCD.h"
#include <Arduino.h>
#include <Preferences.h>

extern TFT_eSPI tft;
void touch_calibrate(bool force)
{
  uint16_t data[5] = {};
  Preferences prefs;
  bool opened = prefs.begin("wg-practice-v1", false);
  auto load = [&](const char *key) {
    return opened && prefs.getBytesLength(key) == sizeof data &&
        prefs.getBytes(key, data, sizeof data) == sizeof data &&
        data[1] && data[3] && data[4] <= 7;
  };
  if (!force && load("touch-r3")) {
    tft.setTouch(data);
  } else if (!force && load("touch")) {
    // Rotation 1 and 3 have the same dimensions. Flip both inversion
    // bits and keep the raw bounds and axis swap from the old calibration.
    data[4] ^= 0x06;
    tft.setTouch(data);
    prefs.putBytes("touch-r3", data, sizeof data); // leave the old key for rollback
  } else {
    tft.fillScreen(TFT_BLACK);
    tft.setCursor(20, 12);
    tft.setTextFont(2);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.println("Touch the four marked corners");
    tft.calibrateTouch(data, TFT_MAGENTA, TFT_BLACK, 15);
    if (opened) prefs.putBytes("touch-r3", data, sizeof data);
  }
  if (opened) prefs.end();
}

