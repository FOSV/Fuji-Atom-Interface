#pragma once
// Weekly schedule: text format and date logic.
// Plain C++ without Arduino dependencies, so it can be tested on a computer
// (see test/host/test_schedule.cpp).
//
// Text format, used both in NVS and by the web API: items separated by ';',
// each one with 7 integers separated by ','
//   enabled   0|1
//   days      bit mask, bit 0 = Monday ... bit 6 = Sunday
//   minute    minute of the day, local time (0-1439)
//   action    0 = turn off, 1 = turn on, 2 = change temperature only
//   mode      0 auto, 1 cool, 2 heat, 3 dry, 4 fan   (used by "turn on")
//   temp      setpoint in degrees C                  (used by "turn on" and "change temperature")
//   fan       0 = leave as it is, 1 auto, 2 quiet, 3 low, 4 medium, 5 high   (used by "turn on")

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define SCHED_MAX   28          // 2 on + 2 off per day, all days different
#define SCHED_GRACE 600         // seconds: an event missed by more than this is skipped

enum SchedAction { SA_OFF = 0, SA_ON = 1, SA_TEMP = 2 };

struct SchedItem {
  bool     en;
  uint8_t  days;
  uint16_t min;
  uint8_t  act, mode, temp, fan;
};

struct Schedule {
  SchedItem item[SCHED_MAX];
  int       n = 0;
  uint32_t  skip[7] = {0};      // per weekday: date (yyyymmdd) to skip once, 0 = none
};

// Parse the text format. On any error returns false and leaves the schedule untouched.
static bool schedParse(const char *s, Schedule &out, int tMin, int tMax) {
  SchedItem it[SCHED_MAX];
  int n = 0;
  while (*s) {
    if (n == SCHED_MAX) return false;
    int v[7];
    for (int i = 0; i < 7; i++) {
      if (*s < '0' || *s > '9') return false;
      int x = 0;
      while (*s >= '0' && *s <= '9') {
        x = x * 10 + (*s++ - '0');
        if (x > 9999) return false;
      }
      v[i] = x;
      if (i < 6 && *s++ != ',') return false;
    }
    if (*s == ';') { s++; if (!*s) return false; }
    else if (*s) return false;
    if (v[0] > 1 || v[1] < 1 || v[1] > 127 || v[2] > 1439 || v[3] > 2 || v[4] > 4 ||
        v[5] < tMin || v[5] > tMax || v[6] > 5) return false;
    it[n++] = {v[0] == 1, (uint8_t)v[1], (uint16_t)v[2], (uint8_t)v[3], (uint8_t)v[4], (uint8_t)v[5], (uint8_t)v[6]};
  }
  memcpy(out.item, it, sizeof(SchedItem) * n);
  out.n = n;
  return true;
}

// Noon of the local day "d" days after the one containing "now"
static struct tm schedDay(time_t now, int d) {
  struct tm t;
  localtime_r(&now, &t);
  t.tm_mday += d;
  t.tm_hour = 12; t.tm_min = 0; t.tm_sec = 0; t.tm_isdst = -1;
  mktime(&t);                               // normalizes the date, sets tm_wday
  return t;
}

static int      schedWday(const struct tm &t)    { return (t.tm_wday + 6) % 7; }   // Monday = 0
static uint32_t schedDateKey(const struct tm &t) { return (t.tm_year + 1900) * 10000u + (t.tm_mon + 1) * 100u + t.tm_mday; }

// Instant of a local time on a given day. Every event has exactly one instant
// per day, also when daylight saving time starts or ends.
static time_t schedInstant(struct tm day, int minute) {
  day.tm_hour = minute / 60; day.tm_min = minute % 60; day.tm_sec = 0; day.tm_isdst = -1;
  return mktime(&day);
}

static bool schedRuns(const Schedule &s, const SchedItem &it, const struct tm &day) {
  int wd = schedWday(day);
  return it.en && (it.days >> wd & 1) && s.skip[wd] != schedDateKey(day);
}

struct SchedDue { time_t t; int idx; };

// Events with from < t <= to, in time order. The interval must be shorter than one day.
static int schedDue(const Schedule &s, time_t from, time_t to, SchedDue *out, int maxOut) {
  int n = 0;
  for (int d = -1; d <= 0; d++) {
    struct tm day = schedDay(to, d);
    for (int i = 0; i < s.n; i++) {
      if (!schedRuns(s, s.item[i], day)) continue;
      time_t t = schedInstant(day, s.item[i].min);
      if (t <= from || t > to || n == maxOut) continue;
      int k = n++;
      while (k > 0 && out[k - 1].t > t) { out[k] = out[k - 1]; k--; }
      out[k] = {t, i};
    }
  }
  return n;
}

// Next event after "now" (within two weeks). idx = -1 if there is none.
static SchedDue schedNext(const Schedule &s, time_t now) {
  SchedDue best = {0, -1};
  for (int d = 0; d <= 14 && best.idx < 0; d++) {
    struct tm day = schedDay(now, d);
    for (int i = 0; i < s.n; i++) {
      if (!schedRuns(s, s.item[i], day)) continue;
      time_t t = schedInstant(day, s.item[i].min);
      if (t > now && (best.idx < 0 || t < best.t)) best = {t, i};
    }
  }
  return best;
}

// Days to skip once: "mask" has one bit per weekday, each one refers to the
// next date with that weekday (today included).
static void schedSetSkip(Schedule &s, uint8_t mask, time_t now) {
  for (int d = 0; d < 7; d++) {
    struct tm day = schedDay(now, d);
    int wd = schedWday(day);
    s.skip[wd] = (mask >> wd & 1) ? schedDateKey(day) : 0;
  }
}

static uint8_t schedSkipMask(const Schedule &s, time_t now) {
  uint32_t today = schedDateKey(schedDay(now, 0));
  uint8_t m = 0;
  for (int i = 0; i < 7; i++) if (s.skip[i] >= today) m |= 1 << i;
  return m;
}
