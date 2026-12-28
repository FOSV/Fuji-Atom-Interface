// Tests of bus_info.h that run on a computer:
//   g++ -std=c++17 -I include test/host/test_info.cpp -o /tmp/test_info && /tmp/test_info
#include <stdio.h>
#include <string.h>
#include "bus_info.h"

static int checks = 0, failed = 0;
static void ok(bool c, const char *what) { checks++; if (!c) { failed++; printf("FAIL %s\n", what); } }

static BusInfo info;
static uint32_t now = 100000;
static void hear(const uint8_t (&f)[8], int seconds = 0) {
  for (int i = 0; i <= seconds * 2; i++) { info.frame(f, now); now += 500; }
}

int main() {
  // frames recorded on a real RDG30LMLE duct unit
  const uint8_t REMOTE[8] = {0x20, 0xA1, 0x00, 0x08, 0x17, 0x80, 0x2C, 0x00};
  const uint8_t UNIT[8]   = {0x00, 0xA0, 0x00, 0x08, 0x17, 0xA0, 0x03, 0x20};
  const uint8_t TYPE4[8]  = {0x00, 0x80, 0x40, 0x80, 0x00, 0x00, 0x00, 0x00};
  auto with = [](const uint8_t (&f)[8], int i, uint8_t v) { struct { uint8_t b[8]; } r; memcpy(r.b, f, 8); r.b[i] = v; return r; };

  hear(REMOTE, 5); hear(UNIT, 5); hear(TYPE4, 5); hear(UNIT);
  ok(!info.pause(now) && !info.filter(now) && !info.error(now) && !info.code(now), "recorded frames: nothing to report");
  ok(!info.half(22, now), "22.0 degrees");
  hear(with(REMOTE, 6, 0x2D).b);
  ok(info.half(22, now), "22.5 degrees");
  ok(!info.half(21, now), "the half is not added to other degrees");
  ok(!info.half(22, now + 20000), "old temperature");

  hear(with(UNIT, 2, 0x08).b, 1); hear(UNIT);
  ok(!info.pause(now), "a blink is not a pause");
  hear(with(UNIT, 2, 0x08).b, 4);
  ok(info.pause(now), "pause");
  hear(with(REMOTE, 2, 0x08).b, 5);
  ok(info.pause(now), "still a pause: commands of the remote do not count");
  hear(UNIT, 4);
  ok(!info.pause(now), "end of the pause");
  hear(with(REMOTE, 2, 0x08).b, 5); hear(UNIT);
  ok(!info.pause(now), "a command of the remote is not a pause");

  hear(with(UNIT, 7, 0x60).b, 4);
  ok(info.filter(now) && !info.pause(now), "filter");
  hear(with(REMOTE, 7, 0x40).b); hear(UNIT, 4);
  ok(!info.filter(now), "filter reset");

  const uint8_t ERR[8] = {0x00, 0xA0, 0x10, 0x01, 0x41, 0x00, 0x00, 0x00};
  hear(with(UNIT, 3, 0x88).b, 4);
  ok(info.error(now) && !info.code(now), "error, code not known yet");
  hear(ERR);
  ok(info.code(now) == 0x41, "error code");
  hear(with(UNIT, 3, 0x88).b, 4);
  ok(info.code(now) == 0x41, "the code stays");
  hear(UNIT, 4);
  ok(!info.error(now) && !info.code(now), "error over");
  hear(ERR); hear(with(UNIT, 3, 0x88).b, 4);
  ok(info.code(now) == 0x41, "code before the bit");
  hear(UNIT, 4);

  hear(with(UNIT, 1, 0x20).b, 4); hear(with(with(UNIT, 2, 0x08).b, 1, 0xB4).b, 4);
  ok(!info.pause(now), "damaged frames");
  hear(with(UNIT, 2, 0x08).b, 4);
  ok(info.pause(now) && !info.pause(now + 20000), "bus lost");
  now += 60000;
  hear(UNIT);
  ok(!info.pause(now), "after a loss it starts again");

  struct { uint8_t c; const char *t; } codes[] = {{0x11, "11"}, {0x0B, "0B"}, {0x26, "26"}, {0x3A, "3A"}, {0x5F, "5U"},
    {0x9A, "9A"}, {0xA4, "A4"}, {0xAB, "AC"}, {0xAC, "AF"}, {0xAD, "AJ"}, {0xB1, "C1"}, {0xC1, "F1"}, {0xD1, "J1"}, {0, ""}};
  for (auto &c : codes) { char s[3]; BusInfo::text(c.c, s); ok(!strcmp(s, c.t), c.t); }
  printf("%d checks, %d failed\n", checks, failed);
  return failed != 0;
}
