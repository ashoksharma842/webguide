#pragma once
#include <cstring>
#include <vector>
#include <map>
#include <string>
struct Preferences {
 static std::map<std::string,std::vector<unsigned char>> saved;
 static bool fail;
 bool begin(const char*,bool){return true;}
 size_t getBytesLength(const char* key) {return saved[key].size();}
 size_t getBytes(const char* key,void*p,size_t n){
  auto& bytes=saved[key];
  if(n!=bytes.size())return 0;
  std::memcpy(p,bytes.data(),n);return n;
 }
 size_t putBytes(const char* key,const void*p,size_t n){
  if(fail)return 0;
  auto b=static_cast<const unsigned char*>(p);
  saved[key].assign(b,b+n);return n;
 }
};
