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

// Connected, after the silence that comes before a frame
static void start(FujiHeatPump &hp) {
  bus.rx.clear();
  hp.connect(&bus, true, 1, 2);
  fakeMillis += 50;
  hp.waitForFrame();
}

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

// Byte 5 of the answer of the Atom to a frame with this byte 5; hp gets a new temperature before it if "write"
static int byte5(bool slave, byte source, byte b5, bool write, byte room = 0x2D) {
  FujiHeatPump hp;
  bus = HardwareSerial();
  hp.connect(&bus, slave, 1, 2);
  fakeMillis += 50;
  hp.waitForFrame();
  if (write) hp.setTemp(21);
  for (byte b : {source, (byte)(0x80 | (slave ? 33 : 32)), (byte)0, (byte)0x08, (byte)0x17, b5, room, (byte)0}) bus.rx.push_back(b ^ 0xFF);
  hp.waitForFrame();
  fakeMillis += 60;
  hp.sendPendingFrame();
  if (bus.tx.size() != 8 || !((bus.tx[2] ^ 0xFF) & 8) == write) return -1;
  return bus.tx[5] ^ 0xFF;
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

// Frames of a real RDG30LMLE duct unit with a wired remote at 16.5 degrees, heard from byte "start" on.
// Before the first whole byte there is the damaged one, read from its middle.
static const byte REAL[2][8] = {{0x00, 0xA0, 0x00, 0x08, 0x17, 0xA0, 0x03, 0x20}, {0x20, 0xA1, 0x00, 0x08, 0x17, 0x80, 0x21, 0x00}};
static int wrongFrames, goodFrames, louver;
static void heard(const byte raw[8], const FujiFrame &ff) {
  if (!memcmp(raw, REAL[0], 8) || !memcmp(raw, REAL[1], 8)) goodFrames++; else wrongFrames++;
  if (ff.swingStep) louver++;
}
static void listen(int start, int gap) {
  FujiHeatPump hp;
  bus = HardwareSerial();
  hp.onFrame = heard;
  hp.connect(&bus, true, 1, 2);
  wrongFrames = goodFrames = louver = 0;
  unsigned long t = fakeMillis;
  for (int i = 0; i < 48; i++) {               // 22 ms for each byte
    if (i % 16 == 8) t += gap;
    if (i % 16 == 0) t += 400;
    t += 22;
    if (i == start) bus.line.push_back({t, 0x82 ^ 0xFF});
    if (i > start) bus.line.push_back({t, (byte)(REAL[i / 8 % 2][i % 8] ^ 0xFF)});
  }
  size_t sent = 0;
  bool answered = true;
  for (; fakeMillis < t + 500; fakeMillis++) {
    int before = goodFrames;
    if (!hp.waitForFrame()) continue;
    fakeMillis += 60;
    hp.sendPendingFrame();
    if (bus.tx.size() != sent && goodFrames == before) answered = false;
    sent = bus.tx.size();
  }
  ok(answered, "no answer to something that is not a frame");
  ok(!wrongFrames && !louver, "reading that starts in the middle of a frame");
  ok(goodFrames >= 3 && sent >= 16, "the next frames are read and answered");
}

int main() {
  {
    FujiHeatPump hp;
    fakeMillis = 300;
    hp.connect(&bus, true, 1, 2);
    ok(!hp.isBound(), "not connected before the first frame");
    fakeMillis = 5000;
  }
  {
    FujiHeatPump hp;                           // Master: the unit calls 32, the first answer is a login
    bus = HardwareSerial();
    hp.connect(&bus, false, 1, 2);
    fakeMillis += 50;
    hp.waitForFrame();
    for (byte b : {0x00, 0xA0, 0x00, 0x08, 0x17, 0x00, 0x02, 0x00}) bus.rx.push_back(b ^ 0xFF);
    hp.waitForFrame();
    fakeMillis += 60;
    hp.sendPendingFrame();
    ok(bus.tx.size() == 8 && (bus.tx[0] ^ 0xFF) == 32 && (bus.tx[2] ^ 0xFF) >> 4 == 2 && hp.isBound(), "a Master logs in");
  }
  for (int gap : {60, 100, 180})
    for (int start = 0; start < 16; start++) listen(start, gap);
  ok(byte5(true, 32, 0x80, true) == 0x80, "a write keeps the sensor of the wired remote in use");
  ok(byte5(true, 32, 0x80, true, 0x2C) == 0xA0, "also when the room temperature has no half degree");
  ok(byte5(true, 32, 0x00, true) == 0x00, "a write does not turn it on");
  ok(byte5(true, 32, 0x90, true) == 0x90, "a write keeps the horizontal swing");
  ok(byte5(true, 32, 0x9E, true) == 0x96, "the horizontal step is not repeated");
  ok(byte5(true, 32, 0x90, false) == 0x00, "the other answers have none of them");
  ok(byte5(false, 0, 0xB0, true) == 0x10, "a Master keeps the swing and has no sensor");
  Unit w, off = {0, 3, 24}, on = {1, 3, 24};
  {
    // memory full of ones before the object is created
    alignas(FujiHeatPump) static byte mem[sizeof(FujiHeatPump)];
    memset(mem, 0xFF, sizeof(mem));
    FujiHeatPump &hp = *new (mem) FujiHeatPump;
    start(hp);
    ok(!exchange(hp, off, w), "no write after power on without a command");
  }
  {
    FujiHeatPump hp;
    start(hp);
    ok(answers(hp, 0) == 8 && answers(hp, 2) == 8, "state and login frames are answered");
    bool quiet = true;
    for (byte t = 3; t < 16; t++) quiet = quiet && !answers(hp, t);
    ok(quiet && !answers(hp, 1), "the other types are not");
  }
  FujiHeatPump hp;
  start(hp);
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
