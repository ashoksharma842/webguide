#include "OtaWifiKey.h"
#include "mock/Preferences.h"
#include <cassert>
#include <cstdio>
std::map<std::string,std::vector<unsigned char>> Preferences::saved;
bool Preferences::fail=false;
static uint32_t seed=3, draws=0;
uint32_t testRandom(){++draws;return seed++;}
int main(){
 char first[otaWifi::keyLength+1], next[sizeof first];
 Preferences p;
 assert(otaWifi::loadOrCreate(p,testRandom,first));
 assert(draws==12 && strlen(first)==12);
 for(auto ch: std::string(first))assert(otaWifi::validChar(ch));
 Preferences restarted;
 assert(otaWifi::loadOrCreate(restarted,testRandom,next));
 assert(strcmp(first,next)==0&&draws==12);
 Preferences::saved[otaWifi::keyName][0]=';';
 assert(otaWifi::loadOrCreate(restarted,testRandom,next));
 assert(strcmp(first,next)!=0&&draws==24);
 Preferences::saved.clear();
 Preferences::fail=true;
 assert(!otaWifi::loadOrCreate(restarted,testRandom,next)&&!next[0]);
 assert(restarted.getBytesLength(otaWifi::keyName)==0);
 puts("OTA Wi-Fi credential survives restart; save failure withholds Wi-Fi key");
}
