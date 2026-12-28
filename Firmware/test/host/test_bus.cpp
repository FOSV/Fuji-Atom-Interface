// Tests of the bus library that run on a computer:
//   g++ -std=c++17 -I test/host/fake -I lib/FujiHeatPump/src test/host/test_bus.cpp lib/FujiHeatPump/src/FujiHeatPump.cpp -o /tmp/test_bus && /tmp/test_bus
#include <new>
#include <stdio.h>
#include <string.h>
#include "FujiHeatPump.h"

unsigned long fakeMillis = 5000;
FakeSerial Serial;
static HardwareSerial bus;
static int checks = 0, failed = 0;
static void ok(bool c, const char *what) { checks++; if (!c) { failed++; printf("FAIL %s\n", what); } }

struct Unit { byte on, mode, temp; };

// The unit sends its state; returns true if the answer of the Atom is a write, decoded in w
static bool exchange(FujiHeatPump &hp, Unit u, Unit &w) {
  byte f[8] = {1, 33, 0, (byte)(u.on | u.mode << 1), u.temp, 0, 26 << 1, 0};
  bus.rx.clear(); bus.tx.clear();
  for (byte b : f) bus.rx.push_back(b ^ 0xFF);
  fakeMillis += 300;
  hp.waitForFrame();
  fakeMillis += 60;
  hp.sendPendingFrame();
  byte r[8] = {0};
  for (size_t i = 0; i < 8 && i < bus.tx.size(); i++) r[i] = bus.tx[i] ^ 0xFF;
  w = {(byte)(r[3] & 1), (byte)(r[3] >> 1 & 7), (byte)(r[4] & 127)};
  return r[2] & 8;
}

// Number of bytes that the Atom answers to a frame of this type
static size_t answers(FujiHeatPump &hp, byte type) {
  byte f[8] = {0, 0x80 | 33, (byte)(type << 4), 0x07, 24, 0, 26 << 1, 0};
  bus.rx.clear(); bus.tx.clear();
  for (byte b : f) bus.rx.push_back(b ^ 0xFF);
  fakeMillis += 300;
  hp.waitForFrame();
  fakeMillis += 60;
  hp.sendPendingFrame();
  return bus.tx.size();
}

int main() {
  Unit w, off = {0, 3, 24}, on = {1, 3, 24};
  {
    // memory full of ones before the object is created
    alignas(FujiHeatPump) static byte mem[sizeof(FujiHeatPump)];
    memset(mem, 0xFF, sizeof(mem));
    FujiHeatPump &hp = *new (mem) FujiHeatPump;
    hp.connect(&bus, true, 1, 2);
    ok(!exchange(hp, off, w), "no write after power on without a command");
  }
  {
    FujiHeatPump hp;
    hp.connect(&bus, true, 1, 2);
    ok(answers(hp, 0) == 8 && answers(hp, 2) == 8, "state and login frames are answered");
    bool quiet = true;
    for (byte t = 3; t < 16; t++) quiet = quiet && !answers(hp, t);
    ok(quiet && !answers(hp, 1), "the other types are not");
  }
  FujiHeatPump hp;
  hp.connect(&bus, true, 1, 2);
  hp.setOnOff(true);
  ok(exchange(hp, off, w) && w.on == 1 && w.temp == 24, "on");
  ok(!exchange(hp, off, w), "a write is sent once");
  hp.setTemp(25);
  ok(exchange(hp, off, w) && w.on == 1 && w.temp == 25, "a new temperature does not undo 'on'");
  hp.setOnOff(false);
  ok(exchange(hp, off, w) && w.on == 0 && w.temp == 25, "off after on");
  exchange(hp, off, w);                    // old state: it is not the answer to "off"
  exchange(hp, on, w);                      // now the unit reports the "on"
  hp.setFanMode(2);
  ok(exchange(hp, on, w) && w.on == 0, "on, off and a third command: stays off");
  for (int i = 0; i < 25; i++) exchange(hp, on, w);
  hp.setTemp(22);
  ok(exchange(hp, on, w) && w.on == 1 && w.temp == 22, "old commands expire");
  exchange(hp, {1, 3, 22}, w);
  hp.setMode(4);
  ok(exchange(hp, {0, 3, 20}, w) && w.on == 0 && w.temp == 20 && w.mode == 4, "changes reported by the unit are not repeated");

  for (int i = 0; i < 25; i++) exchange(hp, on, w);
  hp.setTemp(21);
  ok(!exchange(hp, {0, 0, 0}, w), "no write from a frame without a mode");
  ok(exchange(hp, on, w) && w.on == 1 && w.mode == 3 && w.temp == 21, "the write is sent with the next frame");
  for (int i = 0; i < 25; i++) exchange(hp, on, w);
  hp.setTemp(20);
  int n = 0;
  while (n < 10 && !exchange(hp, {1, 0, 24}, w)) n++;
  ok(n == 3, "a write waits three frames at most");
  printf("%d checks, %d failed\n", checks, failed);
  return failed != 0;
}
