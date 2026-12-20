#pragma once
#include "src/TFT/TFT_eSPI.h"
enum Key { S1Key, S2Key, AutoKey, ManualKey, CentreKey, SourceKey, LeftKey, RightKey, DualKey, KeyCount };
void touch_calibrate(bool force);
void drawButtons(TFT_eSPI_Button key[]);
uint16_t width_per100(uint8_t v);
uint16_t height_per75(uint8_t v);
void displaySensor(uint8_t number, uint16_t color);
constexpr int KEY_TEXTSIZE = 1;
