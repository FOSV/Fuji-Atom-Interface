#pragma once
// History of room temperature and unit state: format in flash.
// Plain C++ without Arduino dependencies, so it can be tested on a computer
// (see test/host/test_history.cpp). The other half of the format is take() in HISTORY_PAGE.
//
// It uses 8 blocks of 4096 bytes. Every block starts with its first time (4 bytes, little endian,
// in units of the group since 1970) and HIST_MAGIC. Each group is a ring: when it is full the oldest block is erased.
//  0-3  hours, 4-5 half hours: bits, first the highest of each byte. For each value:
//       change of the average x4, zigzag (a block starts from 20 degrees): n ones, a zero, n bits; 9 ones and a zero =
//       no data for the next (14 bits) values; 10 ones = end
//       0 = minimum and maximum are the average rounded down and up; 1 = other degrees below (2 bits) and above (2 bits).
//       Here the unit is one degree, half a degree, one degree... : it changes at each "no data for the next 0 values"
//       minutes on: 0 = as before; 10 = from off to always on, or from on to off; 11 = number (6 bits)
//       only if on: 0 = settings as before; 1 = set - 15 (4 bits, 0 = none), mode (3), fan (3), economy (1), swing (1, not recorded since 3.1.2),
//       the ones used longest
//  6-7  minutes, only the changes: one byte 0ttddddd, d minutes after the previous one: t 0 nothing changed (at least
//       every 10 minutes), 1 temperature +1, 2 temperature -1, 3 half a degree added or taken away; or 4 bytes, first bits 10,
//       with d (5 bits), temperature (6), on (1), the settings (12), half a degree more (1), then 5 zeros; or C0 and the time (4 bytes): restart, unknown until then. FF = end.
//
// The half degrees were added in v3.4.2. Older blocks have none of them and are still valid, and older firmware reads
// the new ones too: in the minutes it ignores the halves, in hours and half hours only minimum and maximum can be wrong.
//
// Flash can turn ones into zeros without erasing, so values are appended in place: a block is erased only when the
// ring gets back to it. The minutes are written at every change; hours and half hours in progress are not written,
// after a restart they are computed again from the minutes. A power cut loses at most the last HIST_HOLD minutes.

#include <math.h>
#include <stdint.h>
#include <string.h>

#define HIST_BLOCK   4096u
#define HIST_BLOCKS  8
#define HIST_MAGIC   0x31484146u     // "FAH1"
#define HIST_HOLD    10              // minutes without news before the state is unknown
#define HIST_TAIL    16              // bytes of the value in progress, see tail()
#define HIST_NONE    0xFFFFFFFFu

struct HistState {                   // one minute
  uint8_t temp = 0;                  // room temperature, 0-63
  bool    half = false;              // half a degree more
  bool    on = false;
  uint8_t set = 0;                   // 16-30, 0 = none
  uint8_t mode = 0, fan = 0;         // 0-4, in the order of MODE_KEYS and FAN_KEYS
  bool    eco = false, swing = false;
  uint16_t settings() const {
    return on ? (set >= 16 && set <= 30 ? set - 15 : 0) << 8 | (mode & 7) << 5 | (fan & 7) << 2 | eco << 1 | swing : 0;
  }
  bool operator==(const HistState &o) const { return temp == o.temp && half == o.half && on == o.on && settings() == o.settings(); }
};

struct HistValue {                   // one hour or half hour
  uint8_t  avg4 = 0, on = 0;         // average x4, minutes on
  uint8_t  lo2 = 0, hi2 = 0;         // minimum and maximum x2
  uint16_t settings = 0;             // as above, 0 if off
};

// Access to the 8 blocks. Addresses are relative to the first one.
struct HistFlash {
  bool (*read)(uint32_t at, void *buf, size_t len);
  bool (*write)(uint32_t at, const void *buf, size_t len);
  bool (*erase)(uint32_t at);        // one block
};

class History {
 public:
  // To call when the time is known. now: minutes since 1970. busy: first blocks that must not be used.
  void begin(const HistFlash &f, uint32_t now, int busy) {
    fl = f;
    lastMin = 0;
    known = false;
    Ring def[3] = {{0, 4, 60}, {4, 2, 30}, {6, 2, 1}};
    for (int k = 0; k < 3; k++) {
      Ring &r = ring[k];
      r = def[k];
      int cut = busy - r.first;
      if (cut > 0) { r.first += cut; r.n -= cut; }
      if (r.n < 0) r.n = 0;
      r.cur = -1;
      for (int i = 0; i < r.n; i++) {
        uint32_t t = blockTime(r.first + i);
        // a time in the future comes from a wrong clock: the block will be used again
        if (t == HIST_NONE || t > now / r.len + 1) continue;
        if (r.cur < 0 || t > blockTime(r.first + r.cur)) r.cur = i;
      }
    }
    for (int k = 0; k < 2; k++) {
      Coder &c = coder[k];
      c = Coder();
      acc[k] = Acc();
      if (ring[k].cur < 0) continue;
      scan(k, ring[k].first + ring[k].cur, c, [](uint32_t, const HistValue &) {});
      if (c.next > now / ring[k].len + 1) {      // damaged (power cut while writing): go on in another block
        c.pos = HIST_BLOCK * 8;
        c.next = now / ring[k].len;
      }
    }
    replay(now);
  }

  // State of the unit in a minute
  void add(uint32_t now, const HistState &s) {
    if (known && now <= lastMin) return;
    bool gap = !known || now - lastMin > HIST_HOLD;
    if (!gap) for (uint32_t m = lastMin + 1; m < now; m++) collect(m, last);
    collect(now, s);
    log(now, s, gap);
    last = s;
    lastMin = now;
    known = true;
  }

  uint32_t lastMinute() const { return known ? lastMin : 0; }

  // First time of a block, HIST_NONE if it has no history
  uint32_t blockTime(int b) const {
    uint32_t h[2];
    if (!fl.read(b * HIST_BLOCK, h, 8) || h[1] != HIST_MAGIC) return HIST_NONE;
    return h[0];
  }
  bool usable(int b) const {
    for (auto &r : ring) if (b >= r.first && b < r.first + r.n) return true;
    return false;
  }

  // The hour (k 0) or half hour (k 1) in progress, as a very short block
  void tail(int k, uint8_t out[HIST_TAIL]) const {
    memset(out, 0xFF, HIST_TAIL);
    if (!acc[k].n) return;
    putTime(out, acc[k].slot);
    Coder c;
    Bits b;
    encode(c, acc[k].value(), ring[k].len, b);
    if (b.n > 64) {                  // no room (below 5 or above 35 degrees): without the halves
      c = Coder();
      b = Bits();
      encode(c, acc[k].value(), ring[k].len, b, false);
    }
    memcpy(out + 8, b.data, sizeof(b.data) < 8 ? sizeof(b.data) : 8);
  }

  // All the half hours from a time on, including the one in progress: fn(half hour since 1970, value)
  template <typename F>
  void halves(uint32_t from, F fn) const {
    for (int i = 0; i < ring[1].n; i++) {
      Coder c;
      uint32_t t = blockTime(ring[1].first + i);
      if (t != HIST_NONE) scan(1, ring[1].first + i, c, [&](uint32_t t, const HistValue &v) { if (t >= from) fn(t, v); });
    }
    if (acc[1].n && acc[1].slot >= from) fn(acc[1].slot, acc[1].value());
  }

 private:
  struct Ring { int first = 0, n = 0; uint32_t len = 1; int cur = -1; };
  struct Coder {                     // previous value of the block
    uint8_t  avg4 = 80, on = 0;
    uint16_t settings = 0xFFFF;      // none yet
    bool     half = false;           // unit of minimum and maximum: half a degree
    uint32_t next = 0;               // time of the next value
    uint32_t pos = HIST_BLOCK * 8;   // in bits; full = a new block is needed
  };
  struct Bits {
    uint8_t data[12];
    int n = 0;
    Bits() { memset(data, 0xFF, sizeof(data)); }
    void put(uint32_t v, int len) {
      while (len--) {
        if (!(v >> len & 1)) data[n >> 3] &= ~(0x80 >> (n & 7));
        n++;
      }
    }
  };
  struct Acc {                       // value in progress
    uint32_t slot = 0;
    uint16_t sum = 0;                // of the temperatures x2
    uint8_t  n = 0, lo2 = 0, hi2 = 0, on = 0, mode[5] = {0}, fan[5] = {0}, set[16] = {0}, eco = 0, swing = 0;
    void add(const HistState &s) {
      uint8_t t2 = s.temp * 2 + s.half;
      if (!n || t2 < lo2) lo2 = t2;
      if (!n || t2 > hi2) hi2 = t2;
      sum += t2;
      n++;
      if (!s.on) return;
      on++;
      if (s.mode < 5) mode[s.mode]++;
      if (s.fan < 5) fan[s.fan]++;
      set[s.settings() >> 8]++;
      eco += s.eco;
      swing += s.swing;
    }
    static int top(const uint8_t *a, int len) {
      int b = 0;
      for (int i = 1; i < len; i++) if (a[i] > a[b]) b = i;
      return b;
    }
    HistValue value() const {
      HistValue v;
      v.avg4 = (sum * 2u + n / 2) / n;
      v.lo2 = lo2; v.hi2 = hi2; v.on = on;
      if (on) v.settings = top(set, 16) << 8 | top(mode, 5) << 5 | top(fan, 5) << 2 | (eco * 2 >= on) << 1 | (swing * 2 >= on);
      return v;
    }
  };

  HistFlash fl = {};
  Ring      ring[3];                 // hours, half hours, minutes
  Coder     coder[2];
  Acc       acc[2];
  HistState last;                    // last minute and its state
  uint32_t  lastMin = 0;
  bool      known = false;
  HistState logged;                  // last state written in the minutes
  uint32_t  logMin = 0, logPos = HIST_BLOCK;

  static void putTime(uint8_t *p, uint32_t t) { for (int i = 0; i < 4; i++) p[i] = t >> 8 * i; }

  // Moves a ring to its next block and prepares it
  bool newBlock(Ring &r, uint32_t t) {
    if (r.n < 1) return false;
    r.cur = (r.cur + 1) % r.n;
    uint32_t at = (r.first + r.cur) * HIST_BLOCK, h[2] = {t, HIST_MAGIC};
    return fl.erase(at) && fl.write(at, h, 8);
  }

  // ---- hours and half hours ----

  static void encode(Coder &c, const HistValue &v, uint32_t full, Bits &b, bool halves = true) {
    // minimum and maximum in half degrees if they need it, unless they are too far from the average
    bool fit = halves && v.avg4 / 2 - v.lo2 < 4 && v.hi2 - (v.avg4 + 1) / 2 < 4, half = fit && (c.half || (v.lo2 | v.hi2) & 1);
    if (half != c.half) { b.put(0x3FE, 10); b.put(0, 14); c.half = half; }
    int d = v.avg4 - c.avg4, z = d < 0 ? -2 * d - 1 : 2 * d, n = 0;
    while ((z + 1) >> (n + 1)) n++;
    for (int i = 0; i < n; i++) b.put(1, 1);
    b.put(0, 1);
    b.put(z + 1 - (1 << n), n);
    int lo = half ? v.avg4 / 2 - v.lo2 : v.avg4 / 4 - v.lo2 / 2;
    int hi = half ? v.hi2 - (v.avg4 + 1) / 2 : (v.hi2 + 1) / 2 - (v.avg4 + 3) / 4;
    lo = lo < 0 ? 0 : lo > 3 ? 3 : lo;
    hi = hi < 0 ? 0 : hi > 3 ? 3 : hi;
    if (lo || hi) { b.put(1, 1); b.put(lo, 2); b.put(hi, 2); } else b.put(0, 1);
    if (v.on == c.on) b.put(0, 1);
    else if (v.on == (c.on ? 0 : full)) b.put(2, 2);
    else { b.put(3, 2); b.put(v.on, 6); }
    if (v.on) {
      if (v.settings == c.settings) b.put(0, 1);
      else { b.put(1, 1); b.put(v.settings, 12); c.settings = v.settings; }
    }
    c.avg4 = v.avg4;
    c.on = v.on;
  }

  // Reads a block of hours or half hours. At the end c is ready to append to it.
  template <typename F>
  void scan(int k, int block, Coder &c, F fn) const {
    uint8_t buf[64];
    uint32_t base = block * HIST_BLOCK, have = HIST_NONE;
    bool ok = true;
    c = Coder();
    c.pos = 64;
    c.next = blockTime(block);
    auto bits = [&](int n) {
      uint32_t v = 0;
      while (n--) {
        uint32_t by = c.pos >> 3;
        int x = 1;
        if (by < HIST_BLOCK) {
          if (by / sizeof(buf) != have) { have = by / sizeof(buf); ok = ok && fl.read(base + have * sizeof(buf), buf, sizeof(buf)); }
          x = buf[by % sizeof(buf)] >> (7 - (c.pos & 7)) & 1;
        }
        v = v << 1 | x;
        c.pos++;
      }
      return v;
    };
    while (ok) {
      uint32_t start = c.pos;
      int n = 0;
      while (n < 10 && bits(1)) n++;
      if (n > 9) { c.pos = start; return; }
      if (n == 9) {
        uint32_t skip = bits(14);
        c.next += skip;
        if (!skip) c.half = !c.half;
        continue;
      }
      int z = (1 << n) - 1 + bits(n);
      c.avg4 += z & 1 ? -(z + 1) / 2 : z / 2;
      HistValue v;
      v.avg4 = c.avg4;
      int u = c.half ? 1 : 2;        // half degrees in a unit
      v.lo2 = c.avg4 / (2 * u) * u;
      v.hi2 = (c.avg4 + 2 * u - 1) / (2 * u) * u;
      if (bits(1)) { v.lo2 -= bits(2) * u; v.hi2 += bits(2) * u; }
      if (bits(1)) c.on = bits(1) ? bits(6) : c.on ? 0 : ring[k].len;
      v.on = c.on;
      if (c.on) {
        if (bits(1)) c.settings = bits(12);
        v.settings = c.settings;
      }
      if (c.pos > HIST_BLOCK * 8) { c.pos = HIST_BLOCK * 8; return; }   // damaged
      fn(c.next++, v);
    }
    c.pos = HIST_BLOCK * 8;          // not readable: do not write here
  }

  void append(int k, uint32_t t, const HistValue &v) {
    Ring &r = ring[k];
    Coder &c = coder[k];
    if (r.cur >= 0 && c.pos < HIST_BLOCK * 8 && t >= c.next && t - c.next < 1 << 14) {
      Coder n = c;
      Bits b;
      if (t > c.next) { b.put(0x3FE, 10); b.put(t - c.next, 14); }
      encode(n, v, r.len, b);
      if (c.pos + b.n <= HIST_BLOCK * 8) {
        write(r, c.pos, b);
        n.pos = c.pos + b.n;
        n.next = t + 1;
        c = n;
        return;
      }
    }
    c = Coder();
    c.next = t + 1;
    if (!newBlock(r, t)) return;     // next time it tries with another block
    Bits b;
    encode(c, v, r.len, b);
    write(r, 64, b);
    c.pos = 64 + b.n;
  }

  // Adds bits after pos: the bits of the first byte already written stay as they are
  void write(const Ring &r, uint32_t pos, const Bits &b) {
    uint8_t out[sizeof(b.data) + 1];
    int sh = pos & 7, len = (sh + b.n + 7) / 8;
    for (int i = 0; i < len; i++) {
      uint8_t hi = i ? b.data[i - 1] : 0xFF, lo = i < (int)sizeof(b.data) ? b.data[i] : 0xFF;
      out[i] = (uint8_t)((hi << 8 | lo) >> sh);
    }
    fl.write((r.first + r.cur) * HIST_BLOCK + (pos >> 3), out, len);
  }

  void collect(uint32_t minute, const HistState &s) {
    for (int k = 0; k < 2; k++) {
      uint32_t slot = minute / ring[k].len;
      if (slot < coder[k].next) continue;              // already written
      if (acc[k].n && acc[k].slot != slot) {
        append(k, acc[k].slot, acc[k].value());
        acc[k] = Acc();
      }
      acc[k].slot = slot;
      acc[k].add(s);
    }
  }

  // ---- minutes ----

  void log(uint32_t now, const HistState &s, bool gap) {
    Ring &r = ring[2];
    bool same = s.on == logged.on && s.settings() == logged.settings();
    int d = s.temp - logged.temp;
    bool flip = s.half != logged.half;
    if (!gap && same && !d && !flip && now - logMin < HIST_HOLD) return;
    bool small = !gap && same && d >= -1 && d <= 1 && now - logMin < 32;
    uint8_t b[9];
    int n = 0;
    uint32_t dt = now - logMin;
    if (r.cur < 0 || logPos + (small ? 1 + (d && flip) : 9) > HIST_BLOCK) {
      logPos = HIST_BLOCK;
      if (!newBlock(r, now)) return;
      logPos = 8;
      small = false;
      dt = 0;
    } else if (gap) {
      b[n++] = 0xC0;
      putTime(b + n, now);
      n += 4;
      dt = 0;
    }
    if (small) {
      if (d || !flip) { b[n++] = (d > 0 ? 1 : d < 0 ? 2 : 0) << 5 | dt; dt = 0; }
      if (flip) b[n++] = 3 << 5 | dt;
    } else {
      uint32_t v = 2u << 30 | dt << 25 | (uint32_t)(s.temp & 63) << 19 | (uint32_t)s.on << 18 | (uint32_t)s.settings() << 6 | (uint32_t)s.half << 5;
      for (int i = 0; i < 4; i++) b[n++] = v >> (24 - 8 * i);
    }
    fl.write((r.first + r.cur) * HIST_BLOCK + logPos, b, n);
    logPos += n;
    logMin = now;
    logged = s;
  }

  // Reads the minutes again after a restart, for the hours and half hours that were in progress
  void replay(uint32_t now) {
    Ring &r = ring[2];
    logPos = HIST_BLOCK;
    if (r.cur < 0) return;
    bool have = false;
    HistState s;
    uint32_t m = 0, pos = 8;
    for (int i = 1; i <= r.n; i++) {
      int blk = r.first + (r.cur + i) % r.n;
      uint32_t t = blockTime(blk);
      if (t == HIST_NONE || t > now + 1) continue;
      if (have && t >= m && t - m <= HIST_HOLD) while (m < t) collect(m++, s);
      m = t;
      have = false;
      uint8_t buf[64 + 8];
      uint32_t base = 0;
      bool loaded = false;
      for (pos = 8; pos < HIST_BLOCK;) {
        if (!loaded || pos - base >= 64) {
          base = pos;
          memset(buf, 0xFF, sizeof(buf));
          uint32_t len = HIST_BLOCK - base < sizeof(buf) ? HIST_BLOCK - base : sizeof(buf);
          if (!fl.read(blk * HIST_BLOCK + base, buf, len)) { pos = HIST_BLOCK; break; }
          loaded = true;
        }
        const uint8_t *p = buf + (pos - base);
        if (p[0] == 0xFF) break;
        if (p[0] == 0xC0) {
          uint32_t t = p[1] | p[2] << 8 | p[3] << 16 | (uint32_t)p[4] << 24;
          have = false;
          pos += 5;
          if (t < m || t > now + 1) { pos = HIST_BLOCK; break; }        // damaged
          m = t;
          continue;
        }
        bool full = p[0] & 0x80;
        uint32_t v = (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3], to = m + (full ? v >> 25 & 31 : p[0] & 31);
        if (to > now + 1) { pos = HIST_BLOCK; break; }
        if (have) while (m < to) collect(m++, s);
        m = to;
        if (full) {
          s.temp = v >> 19 & 63;
          s.half = v >> 5 & 1;
          s.on = v >> 18 & 1;
          uint16_t q = v >> 6 & 0xFFF;
          s.set = q >> 8 ? (q >> 8) + 15 : 0;
          s.mode = q >> 5 & 7;
          s.fan = q >> 2 & 7;
          s.eco = q >> 1 & 1;
          s.swing = q & 1;
          have = true;
          pos += 4;
        } else {
          int t = p[0] >> 5;
          s.temp += t == 1 ? 1 : t == 2 ? -1 : 0;
          if (t == 3) s.half = !s.half;
          pos++;
        }
      }
    }
    logPos = pos;
    if (!have) return;
    collect(m, s);
    logged = last = s;
    logMin = lastMin = m;
    known = true;
  }
};
