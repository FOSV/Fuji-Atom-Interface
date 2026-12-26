#pragma once
// Just enough of the Arduino core to run wifi_manager.h on a computer
#include <stdint.h>
#include <string.h>
#include <algorithm>
#include <functional>
#include <string>
using std::min;
#define constrain(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))

extern uint32_t fakeMs;
static inline uint32_t millis() { return fakeMs; }

struct String : std::string {
  using std::string::string;
  String(const std::string &s = "") : std::string(s) {}
  explicit String(int v) : std::string(std::to_string(v)) {}
};

struct IPAddress {
  uint8_t b[4];
  IPAddress(int a = 0, int c = 0, int d = 0, int e = 0) : b{(uint8_t)a, (uint8_t)c, (uint8_t)d, (uint8_t)e} {}
  uint8_t operator[](int i) const { return b[i]; }
  bool operator==(const IPAddress &o) const { return !memcmp(b, o.b, 4); }
  String toString() const { return std::to_string(b[0]) + "." + std::to_string(b[1]) + "." + std::to_string(b[2]) + "." + std::to_string(b[3]); }
};
