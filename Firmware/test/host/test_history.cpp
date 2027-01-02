// Host tests of the history in flash. From the Firmware folder:
//   g++ -std=c++17 -Wall -Iinclude test/host/test_history.cpp -o /tmp/th && /tmp/th
#include <stdio.h>
#include <stdlib.h>
#include <map>
#include <string>
#include <vector>
#include "history.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; if (fails < 20) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

// ---- fake flash: writing can only turn ones into zeros ----
static uint8_t mem[HIST_BLOCKS * HIST_BLOCK];
static int  erases[HIST_BLOCKS], lowest = HIST_BLOCKS;
static long badWrites = 0;
static int  dieAfter = -1;           // bytes still written before a power cut, -1 = no power cut
static bool fRead(uint32_t at, void *b, size_t n) {
  if (at + n > sizeof(mem)) { badWrites++; return false; }
  memcpy(b, mem + at, n);
  return true;
}
static bool fWrite(uint32_t at, const void *b, size_t n) {
  if (at + n > sizeof(mem)) { badWrites++; return false; }
  if ((int)(at / HIST_BLOCK) < lowest) lowest = at / HIST_BLOCK;
  for (size_t i = 0; i < n; i++) {
    if (!dieAfter) return true;
    if (dieAfter > 0) dieAfter--;
    uint8_t v = ((const uint8_t *)b)[i];
    if (at % HIST_BLOCK >= 8 && (v & ~mem[at + i]) && v != 0xFF && (at + i) / HIST_BLOCK >= 6) badWrites++;   // minutes: only on erased bytes
    mem[at + i] &= v;
  }
  return true;
}
static bool fErase(uint32_t at) {
  if (at % HIST_BLOCK || at >= sizeof(mem)) { badWrites++; return false; }
  if (!dieAfter) return true;
  erases[at / HIST_BLOCK]++;
  memset(mem + at, 0xFF, HIST_BLOCK);
  return true;
}
static const HistFlash FL = {fRead, fWrite, fErase};
static void clean() { memset(mem, 0xFF, sizeof(mem)); memset(erases, 0, sizeof(erases)); lowest = HIST_BLOCKS; dieAfter = -1; }

// ---- simulated unit ----
static uint32_t seed = 1;
static uint32_t rnd(uint32_t n) { seed = seed * 1103515245 + 12345; return (seed >> 8) % n; }
struct Unit {
  HistState s;
  int noise;                         // probability (per thousand) of a temperature change in a minute
  bool halves = true;
  Unit(int n) : noise(n) { s.temp = 20; }
  const HistState &step(uint32_t m) {
    if (halves && (int)rnd(1000) < noise * 2) {     // half a degree, now and then more
      int t2 = s.temp * 2 + s.half, d = rnd(20) ? 1 : 2 + rnd(6);
      t2 += t2 > 52 ? -d : t2 < 32 ? d : rnd(2) ? d : -d;
      s.temp = t2 / 2;
      s.half = t2 & 1;
    }
    if (!halves && (int)rnd(1000) < noise) s.temp += s.temp > 26 ? -1 : s.temp < 16 ? 1 : rnd(2) ? 1 : -1;
    if (!rnd(400)) s.on = !s.on;
    if (!rnd(900)) s.mode = rnd(5);
    if (!rnd(700)) s.fan = rnd(5);
    if (!rnd(800)) s.eco = !s.eco;
    if (!rnd(800)) s.set = 16 + rnd(15);
    if (s.mode > 2) s.set = 0; else if (!s.set) s.set = 21;
    return s;
  }
};

// Expected half hours, computed apart
struct Sum { int n = 0, sum = 0, lo = 99, hi = 0, on = 0; };
static void addTo(std::map<uint32_t, Sum> &m, uint32_t slot, const HistState &s) {
  Sum &x = m[slot];
  int t2 = s.temp * 2 + s.half;
  x.n++; x.sum += t2; x.on += s.on;
  if (t2 < x.lo) x.lo = t2;
  if (t2 > x.hi) x.hi = t2;
}
static int whole = 0, halfSeen = 0;      // half hours with minimum and maximum rounded to whole degrees, or with a half
static int compare(const History &h, const std::map<uint32_t, Sum> &want, uint32_t from) {
  std::map<uint32_t, HistValue> got;
  h.halves(from, [&](uint32_t t, const HistValue &v) { CHECK(!got.count(t)); got[t] = v; });
  int bad = 0;
  for (auto &w : want) {
    if (w.first < from) continue;
    auto g = got.find(w.first);
    if (g == got.end()) { bad++; continue; }
    const Sum &x = w.second;
    int a = (x.sum * 2 + x.n / 2) / x.n, lo = x.lo, hi = x.hi;
    if (a / 2 - lo > 3 || hi - (a + 1) / 2 > 3) {      // far from the average: whole degrees, 3 at most
      whole++;
      lo = lo / 2 * 2; hi = (hi + 1) / 2 * 2;
      if (a / 4 * 2 - lo > 6) lo = a / 4 * 2 - 6;
      if (hi - (a + 3) / 4 * 2 > 6) hi = (a + 3) / 4 * 2 + 6;
    } else if ((lo | hi) & 1) halfSeen++;
    if (g->second.avg4 != a || g->second.on != x.on || g->second.lo2 != lo || g->second.hi2 != hi) bad++;
  }
  CHECK(got.size() <= want.size() + 2);
  return bad;
}

int main(int argc, char **argv) {
  const uint32_t T0 = 29700000;      // June 2026
  const int DAY = 1440;

  // ---- 420 days without interruptions, then restarts at any moment ----
  for (int restarts = 0; restarts < 2; restarts++) {
    clean();
    History *h = new History;
    Unit u(8);
    std::map<uint32_t, Sum> want;
    h->begin(FL, T0, 0);
    uint32_t m = T0;
    for (; m < T0 + 420u * DAY; m++) {
      const HistState &s = u.step(m);
      if (restarts && !rnd(500)) { delete h; h = new History; h->begin(FL, m, 0); }
      h->add(m, s);
      addTo(want, m / 30, s);
    }
    int bad = compare(*h, want, (m - 62 * DAY) / 30);
    // the minutes of the hold are the only ones that a restart can lose, never more
    CHECK(restarts ? bad < 62 * 48 / 10 : bad == 0);
    uint32_t oldest = HIST_NONE;
    for (int b = 0; b < 4; b++) if (h->blockTime(b) < oldest) oldest = h->blockTime(b);
    CHECK(oldest <= (m - 366 * DAY) / 60);
    oldest = HIST_NONE;
    for (int b = 6; b < 8; b++) if (h->blockTime(b) < oldest) oldest = h->blockTime(b);
    CHECK(oldest <= m - 14 * DAY);
    printf("%s: %d half hours different, erases", restarts ? "restarts" : "no restarts", bad);
    for (int e : erases) printf(" %d", e);
    printf(", %d in whole degrees, %d with a half", whole, halfSeen);
    printf("\n");
    delete h;
  }

  // ---- half degrees that stay, in the minutes, in the values in progress and after a restart ----
  for (int t2 = 0; t2 < 127; t2++) for (int step = -4; step <= 4; step++) {
    if (t2 + step < 0 || t2 + step > 126) continue;
    clean();
    HistState a, b;
    a.temp = t2 / 2; a.half = t2 & 1;
    b.temp = (t2 + step) / 2; b.half = (t2 + step) & 1;
    History h, g;
    uint32_t m = T0 / 60 * 60;
    h.begin(FL, m, 0);
    for (int i = 0; i < 35; i++) h.add(m + i, i < 30 ? a : b);
    g.begin(FL, m + 35, 0);
    g.add(m + 35, b);
    int n = 0;
    g.halves(0, [&](uint32_t, const HistValue &v) {
      int want = n++ ? t2 + step : t2;
      CHECK(v.avg4 == want * 2 && v.lo2 == want && v.hi2 == want);
    });
    CHECK(n == 2);
    uint8_t t[HIST_TAIL];
    g.tail(1, t);
  }

  // ---- without half degrees the flash is the same that the firmware before v3.4.2 wrote ----
  {
    clean();
    seed = 7;
    Unit u(12);
    u.halves = false;
    History h;
    h.begin(FL, T0, 0);
    for (uint32_t m = T0; m < T0 + 100u * DAY; m++) { const HistState &s = u.step(m); if (m % 9000 > 40) h.add(m, s); }
    uint32_t f = 2166136261u;
    for (uint8_t b : mem) f = (f ^ b) * 16777619u;
    CHECK(f == 0x8561A777u);
  }

  // ---- no power for a while: that time is empty, before and after are right ----
  {
    clean();
    History h;
    HistState s;
    s.temp = 21;
    h.begin(FL, T0, 0);
    for (uint32_t m = T0; m < T0 + 100; m++) h.add(m, s);
    History g;
    g.begin(FL, T0 + 400, 0);
    CHECK(g.lastMinute() >= T0 + 99 - HIST_HOLD && g.lastMinute() <= T0 + 99);
    s.temp = 25;
    for (uint32_t m = T0 + 400; m < T0 + 500; m++) g.add(m, s);
    int n = 0;
    g.halves(0, [&](uint32_t t, const HistValue &v) {
      bool before = t <= (T0 + 99) / 30, after = t >= (T0 + 400) / 30;
      CHECK(before || after);
      CHECK(v.avg4 == (before ? 84 : 100));
      n++;
    });
    CHECK(n >= 7 && n <= 8);
  }

  // ---- power cuts in the middle of a write ----
  for (int i = 0; i < 3000; i++) {
    clean();
    Unit u(300);
    History h;
    uint32_t m = T0 + rnd(60), start = m;
    h.begin(FL, m, 0);
    dieAfter = rnd(1500);
    while (dieAfter) { h.add(m, u.step(m)); m++; }
    dieAfter = -1;
    m += rnd(3) ? rnd(8) : rnd(3000);
    History g;
    g.begin(FL, m, 0);
    CHECK(!g.lastMinute() || (g.lastMinute() >= start && g.lastMinute() <= m + 1));
    m += 2;
    HistState s;
    s.temp = 30;
    for (int k = 0; k < 120; k++) g.add(m++, s);
    int last = 0;
    g.halves((m - 60) / 30 + 1, [&](uint32_t t, const HistValue &v) { CHECK(t <= m / 30 && v.avg4 == 120); last++; });
    CHECK(last == 1 || last == 2);
  }

  // ---- old or foreign content, blocks covered by a crash report ----
  for (int busy = 0; busy <= HIST_BLOCKS; busy++) {
    clean();
    for (auto &b : mem) b = rnd(256);
    History h;
    Unit u(30);
    h.begin(FL, T0, busy);
    for (uint32_t m = T0; m < T0 + 90u * DAY; m++) h.add(m, u.step(m));
    CHECK(lowest >= busy);
    for (int b = 0; b < busy; b++) CHECK(!h.usable(b) && !erases[b]);
    // when the report goes away the blocks are used again
    History g;
    g.begin(FL, T0 + 90 * DAY, 0);
    for (uint32_t m = T0 + 90u * DAY; m < T0 + 95u * DAY; m++) g.add(m, u.step(m));
    int n = 0;
    g.halves((T0 + 91 * DAY) / 30, [&](uint32_t, const HistValue &) { n++; });
    CHECK(n == 4 * 48);
  }

  // ---- clock: the same minute twice, back a little, from the future ----
  {
    clean();
    History h;
    HistState s;
    s.temp = 20;
    h.begin(FL, T0 + 100000, 0);
    for (uint32_t m = 0; m < 200; m++) h.add(T0 + 100000 + m, s);
    h.add(T0 + 100199, s);
    h.add(T0 + 100150, s);
    CHECK(h.lastMinute() == T0 + 100199);
    h.begin(FL, T0, 0);
    CHECK(h.lastMinute() == 0);
    s.temp = 22;
    for (uint32_t m = 0; m < 200; m++) h.add(T0 + m, s);
    int n = 0;
    h.halves(0, [&](uint32_t t, const HistValue &v) { if (t <= (T0 + 199) / 30) { n++; CHECK(v.avg4 == 88); } });
    CHECK(n == 7);
  }
  CHECK(badWrites == 0);

  // ---- with a file name: writes what /api/history would send and the expected minutes (for a check with the page) ----
  if (argc > 2) {
    clean();
    uint32_t end = (uint32_t)atol(argv[2]), m = end - 400u * DAY;
    History *h = new History;
    Unit u(10);
    h->begin(FL, m, 0);
    FILE *o = fopen(argv[1], "wb"), *e = fopen((std::string(argv[1]) + ".csv").c_str(), "w");
    for (; m <= end; m++) {
      const HistState &s = u.step(m);
      if (m % 50000 < 700) continue;                    // no power
      if (!rnd(3000)) { delete h; h = new History; h->begin(FL, m, 0); }
      h->add(m, s);
      if (m > end - 90 * DAY) fprintf(e, "%u,%g,%d,%d,%d,%d,%d,%d\n", m, s.temp + s.half / 2., s.on, s.settings() >> 8 ? (s.settings() >> 8) + 15 : 0, s.on ? s.mode : 0, s.on ? s.fan : 0, s.on && s.eco, s.on && s.swing);
    }
    fwrite(mem, 1, sizeof(mem), o);
    uint8_t t[HIST_TAIL];
    for (int k = 0; k < 2; k++) { h->tail(k, t); fwrite(t, 1, HIST_TAIL, o); }
    fclose(o); fclose(e);
    delete h;
  }

  printf("%d checks, %d failed\n", checks, fails);
  return fails != 0;
}
