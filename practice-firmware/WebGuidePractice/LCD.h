#pragma once
#include "src/TFT/TFT_eSPI.h"
enum Key { S1Key, S2Key, AutoKey, ManualKey, CentreKey, SourceKey, LeftKey, RightKey, KeyCount };
void touch_calibrate(bool force);
