#pragma once
#define WG_VERSION "1.3.0"
namespace BenchOTA {
 extern unsigned started,calls;
 inline void start(TFT_eSPI&){++started;}
 inline void run(){++calls;delay(3);}
}
