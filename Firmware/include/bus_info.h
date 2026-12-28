#pragma once
// Readings of the 3-wire bus that lib/FujiHeatPump does not handle: half degree of the room
// temperature, technical pause, filter to be cleaned, error code. It only listens, it never sends.
// Plain C++ without Arduino dependencies, so it can be tested on a computer (see test/host/test_info.cpp).
//
// Bits decoded by https://github.com/Omniflux/esphome-fujitsu-halcyon (Packet.h) and, for the pause, also by
// https://github.com/nlegz37/Retro-Fujitsu-ESPHome (PROTOCOL.md). Bytes 0-7, already inverted:
//  type 0 from the unit (source 0): byte 2 bit 3 = pause (defrost, oil recovery...), byte 3 bit 7 = error, byte 7 bit 6 = filter
//  type 0 from a wired remote (source 32, 33): byte 6 bits 6-0 = room temperature x2
//  type 1 from the unit: byte 4 = error code

#include <stdint.h>

#define INFO_STEADY_MS  3000      // a bit must keep its value this long: the pause blinks when the unit turns on or off
#define INFO_GONE_MS   15000      // without frames the readings are forgotten

class BusInfo {
 public:
  void frame(const uint8_t b[8], uint32_t now) {
    uint8_t type = b[2] >> 4, dest = b[1] & 0x7F;
    bool remote = b[0] == 32 || b[0] == 33;
    if (!(b[1] & 0x80) || (dest != 1 && dest != 32 && dest != 33) || dest == b[0]) return;   // damaged, or read from the middle
    if (type == 0) {
      uint8_t mode = b[3] >> 1 & 7;
      if (mode < 1 || mode > 5 || b[2] & 7) return;
      if (remote) { room2 = b[6] & 0x7F; roomAt = now; }
      if (b[0]) return;
      if (now - unitAt > INFO_GONE_MS) pauseBit = filterBit = errorBit = Steady();
      unitAt = now;
      pauseBit.set(b[2] & 0x08, now);
      filterBit.set(b[7] & 0x40, now);
      errorBit.set(b[3] & 0x80, now);
      if (!errorBit.value && !errorBit.next) errCode = 0;
    } else if (type == 1 && b[0] == 0 && b[4]) {
      errCode = b[4];
      if (!errorBit.value) errorBit.set(true, now);     // the code can come before the bit
    }
  }

  bool pause(uint32_t now) const  { return fresh(now) && pauseBit.value; }
  bool filter(uint32_t now) const { return fresh(now) && filterBit.value; }
  bool error(uint32_t now) const  { return fresh(now) && errorBit.value; }
  uint8_t code(uint32_t now) const { return error(now) ? errCode : 0; }
  // half degree to add to the whole degrees read by the library
  bool half(uint8_t degrees, uint32_t now) const { return room2 & 1 && room2 >> 1 == degrees && now - roomAt <= INFO_GONE_MS; }

  // Error code as on the display of the wired remote: two characters. Units before the G series use hexadecimal digits,
  // up to 38; the others skip some letters (A, C, F, J, U = 10, 11, 12, 13, 15) and have none below 3A.
  static void text(uint8_t code, char out[3]) {
    const char *d = code < 0x30 ? "0123456789ABCDEF" : "0123456789ACFJEU";
    out[0] = code ? d[code >> 4] : 0;
    out[1] = code ? d[code & 15] : 0;
    out[2] = 0;
  }

 private:
  struct Steady {
    bool value = false, next = false;
    uint32_t since = 0;
    void set(bool v, uint32_t now) {
      if (v != next) { next = v; since = now; }
      if (next != value && now - since >= INFO_STEADY_MS) value = next;
    }
  };
  bool fresh(uint32_t now) const { return unitAt && now - unitAt <= INFO_GONE_MS; }

  Steady pauseBit, filterBit, errorBit;
  uint32_t unitAt = 0, roomAt = 0;
  uint8_t room2 = 0, errCode = 0;
};
