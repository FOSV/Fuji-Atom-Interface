// The little of Arduino that lib/FujiHeatPump needs, for the tests on a computer
#pragma once
#include <deque>
#include <stdint.h>
#include <string.h>
#include <utility>
#include <vector>
typedef uint8_t byte;
#define SERIAL_8E1 0
#define ESP32
extern unsigned long fakeMillis;
inline unsigned long millis() { return fakeMillis; }
struct HardwareSerial {
  std::deque<byte>  rx;
  std::vector<byte> tx;
  std::deque<std::pair<unsigned long, byte>> line;   // bytes that will arrive, with their time
  void arrive() { for (; !line.empty() && line.front().first <= fakeMillis; line.pop_front()) rx.push_back(line.front().second); }
  void begin(int, int, int = 0, int = 0) {}
  void setTimeout(int) {}
  void flush() {}
  int available() { arrive(); return rx.size(); }
  size_t write(const byte *b, size_t n) { tx.insert(tx.end(), b, b + n); rx.insert(rx.end(), b, b + n); return n; }
  size_t readBytes(byte *b, size_t n) {
    size_t i = 0;
    for (; i < n; i++) {
      for (int w = 0; !available() && !line.empty() && w < 200; w++) fakeMillis++;
      if (rx.empty()) break;
      b[i] = rx.front(); rx.pop_front();
    }
    return i;
  }
};
struct FakeSerial { template <typename... A> void printf(const char *, A...) {} void print(const char *) {} };
extern FakeSerial Serial;
