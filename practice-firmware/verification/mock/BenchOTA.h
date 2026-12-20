#pragma once
#include "LCD.h"
#define WG_VERSION "1.2.1"
namespace BenchOTA {
extern unsigned entered, ticks;
inline void start(TFT_eSPI&) {++entered;}
inline void run() {++ticks;}
}
