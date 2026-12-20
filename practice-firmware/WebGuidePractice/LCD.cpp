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
extern int32_t height, width;
uint16_t width_per100(uint8_t widthPer100)
{
  uint16_t widthInPixel = (widthPer100 * width) / 100;
  return widthInPixel;
}
uint16_t height_per75(uint8_t heightPer75)
{
  uint16_t heightInPixel = (heightPer75 * height) / 75;
  return heightInPixel;
}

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

void drawButtons(TFT_eSPI_Button key[])
{

  key[0].initButtonUL(&tft, width_per100(11), height_per75(20), width_per100(30), height_per75(35), TFT_BLACK, TFT_BLACK, TFT_BLACK, "", KEY_TEXTSIZE);
  key[1].initButtonUL(&tft, width_per100(61), height_per75(20), width_per100(30), height_per75(35), TFT_BLACK, TFT_BLACK, TFT_BLACK, "", KEY_TEXTSIZE);
  key[2].initButtonUL(&tft, width_per100(29), height_per75(8),  width_per100(12), height_per75(10), TFT_BLACK, TFT_CYAN, TFT_BLACK, "", KEY_TEXTSIZE);
  key[3].initButtonUL(&tft, width_per100(45), height_per75(8),  width_per100(12), height_per75(10), TFT_BLACK, TFT_YELLOW, TFT_BLACK, "", KEY_TEXTSIZE);
  key[4].initButtonUL(&tft, width_per100(61), height_per75(8),  width_per100(12), height_per75(10), TFT_BLACK, TFT_CYAN, TFT_BLACK, "", KEY_TEXTSIZE);
  key[5].initButtonUL(&tft, width_per100(45), height_per75(49), width_per100(12), height_per75(10), TFT_BLACK, TFT_GREEN, TFT_BLACK, "", KEY_TEXTSIZE);
  key[6].initButtonUL(&tft, width_per100(4), height_per75(61),  width_per100(19), height_per75(10), TFT_BLACK, TFT_CYAN, TFT_BLACK, "", KEY_TEXTSIZE);
  key[7].initButtonUL(&tft, width_per100(79), height_per75(61),  width_per100(19), height_per75(10), TFT_BLACK, TFT_CYAN, TFT_BLACK, "", KEY_TEXTSIZE);

  key[DualKey].initButtonUL(&tft, 133, 65, 58, 22, TFT_BLACK, TFT_CYAN, TFT_BLACK, "", KEY_TEXTSIZE);

  key[0].setLabelDatum(-10, 0, ML_DATUM);
  key[1].setLabelDatum(-10, 0, ML_DATUM);
  key[2].setLabelDatum(-5, 0, ML_DATUM);
  key[3].setLabelDatum(-5, 0, ML_DATUM);
  key[4].setLabelDatum(-5, 0, ML_DATUM);
  key[5].setLabelDatum(-15, 0, ML_DATUM);
  key[6].setLabelDatum(-5, 0, ML_DATUM);
  key[7].setLabelDatum(-5, 0, ML_DATUM);
  
  key[0].drawButton(false, "S1");
  key[1].drawButton(false, "S2");
  key[5].drawButton(false, "F/N");
  key[6].drawButton(false, "<");
  key[7].drawButton(false, ">");
}
void displaySensor(uint8_t guidingMode, uint16_t color){
  if(guidingMode == 1){
    tft.fillRect(width_per100(11), height_per75(20), width_per100(30), height_per75(6), color);
    tft.fillRect(width_per100(11), height_per75(26), width_per100(7), height_per75(23), color);
    tft.fillRect(width_per100(11), height_per75(49), width_per100(30), height_per75(6), color);
  }else{
    tft.fillRect(width_per100(60), height_per75(20), width_per100(30), height_per75(6), color);
    // tft.fillRect(width_per100(84), height_per75(26), width_per100(7), height_per75(23), color);
    tft.fillRect(width_per100(84), height_per75(26), width_per100(6)+1, height_per75(23), color);
    tft.fillRect(width_per100(60), height_per75(49), width_per100(30), height_per75(6), color);
  }
}

