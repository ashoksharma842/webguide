#include "../WebGuidePractice/OtaImage.h"
#include <cassert>
#include <cstdio>
using namespace ota;
int main(int argc,char** argv) {
  assert(argc==2);
  uint8_t buffer[64];
  FILE* f=fopen(argv[1],"rb");
  assert(f && fread(buffer,1,sizeof buffer,f)==sizeof buffer); fclose(f);
  assert(isEsp32App(buffer,sizeof buffer));
  assert(!isEsp32App(buffer,headerSize-1));
  buffer[12]=9; // S3 chip identifier
  assert(!isEsp32App(buffer,sizeof buffer));
  buffer[12]=0; buffer[34]=0;
  assert(!isEsp32App(buffer,sizeof buffer));
  assert(parseLength("1048576",1310720)==1048576);
  assert(parseLength("1310720",1310720)==1310720);
  assert(!parseLength("1310721",1310720));
  assert(!parseLength("9999999999999999999999999",1310720));
  assert(!parseLength("36E0",1310720));
  assert(!parseLength("-36",1310720));
  assert(!parseLength("35",1310720));
  puts("ESP32 app-header and OTA length tests passed");
}
