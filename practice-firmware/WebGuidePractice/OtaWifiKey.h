#pragma once
#include <stddef.h>
#include <stdint.h>

namespace otaWifi {
constexpr size_t keyLength=12;
constexpr char alphabet[]="23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
static_assert(sizeof alphabet==33,"Use exactly 32 QR-safe characters");
constexpr char keyName[]="wifi-key-v1";

inline bool validChar(char c) {
  for(size_t j=0;j<32;++j) if(c==alphabet[j])return true;
  return false;
}
template<class Store>
bool loadOrCreate(Store& prefs, uint32_t (*randomWord)(), char (&out)[keyLength+1]) {
  out[keyLength]='\0';
  if(prefs.getBytesLength(keyName)==keyLength &&
     prefs.getBytes(keyName,out,keyLength)==keyLength) {
    bool good=true;
    for(size_t i=0;i<keyLength;++i) if(!validChar(out[i]))good=false;
    if(good)return true;
  }
  // Draw from the ESP hardware random source after starting Wi-Fi.
  // The 32-symbol alphabet uses exactly 5 unbiased bits per character.
  for(size_t i=0;i<keyLength;++i) out[i]=alphabet[randomWord() & 31u];
  if(prefs.putBytes(keyName,out,keyLength)==keyLength)return true;
  out[0]='\0';
  return false;
}
}
