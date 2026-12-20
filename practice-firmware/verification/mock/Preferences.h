#pragma once
#include <cstring>
#include <vector>
struct Preferences {
 static std::vector<unsigned char> saved;
 static bool fail;
 bool begin(const char*,bool){return true;}
 size_t getBytesLength(const char*) {return saved.size();}
 size_t getBytes(const char*,void*p,size_t n){
  if(n!=saved.size())return 0;
  std::memcpy(p,saved.data(),n);return n;
 }
 size_t putBytes(const char*,const void*p,size_t n){
  if(fail)return 0;
  auto b=static_cast<const unsigned char*>(p);
  saved.assign(b,b+n);return n;
 }
};
