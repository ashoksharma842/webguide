#pragma once
#include <stddef.h>
#include <stdint.h>
namespace ota {
constexpr size_t headerSize = 36;
// ESP32 image header (24 bytes), first segment header (8 bytes), then the
// application descriptor magic. This is a type check, not authentication;
// Update.end() and the bootloader perform complete image verification.
inline bool isEsp32App(const uint8_t* p, size_t n) {
  return n >= headerSize && p[0] == 0xe9 && p[1] > 0 && p[1] <= 16 &&
    p[12] == 0 && p[13] == 0 && p[23] == 1 &&
    p[32] == 0x32 && p[33] == 0x54 && p[34] == 0xcd && p[35] == 0xab;
}
inline size_t parseLength(const char* s, size_t max) {
  size_t n = 0;
  for (; *s; ++s) {
    if (*s < '0' || *s > '9') return 0;
    size_t d = *s - '0';
    if (d > max || n > (max - d) / 10) return 0;
    n = n * 10 + d;
  }
  return n >= headerSize ? n : 0;
}
}
