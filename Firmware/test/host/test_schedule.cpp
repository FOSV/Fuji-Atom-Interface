// Host tests of the weekly schedule logic. From the Firmware folder:
//   g++ -std=c++17 -Wall -Iinclude test/host/test_schedule.cpp -o /tmp/ts && /tmp/ts
#include <stdlib.h>
#include "schedule.h"

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static time_t at(int y, int mo, int d, int h, int mi, int s = 0) {
  struct tm t = {};
  t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d;
  t.tm_hour = h; t.tm_min = mi; t.tm_sec = s; t.tm_isdst = -1;
  return mktime(&t);
}

// Runs the engine second by second (step) and counts the events
static int countRuns(const Schedule &s, time_t from, time_t to, int step = 1) {
  SchedDue due[SCHED_MAX];
  int n = 0;
  for (time_t t = from; t < to; t += step) n += schedDue(s, t, t + step, due, SCHED_MAX);
  return n;
}

int main() {
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
  tzset();
  Schedule s;
  SchedDue due[SCHED_MAX];

  // ---- parser ----
  CHECK(schedParse("", s, 16, 30) && s.n == 0);
  CHECK(schedParse("1,31,420,1,2,21,0;0,127,1380,0,0,24,0", s, 16, 30) && s.n == 2);
  CHECK(s.item[0].en && s.item[0].days == 31 && s.item[0].min == 420 && s.item[0].act == SA_ON && s.item[0].mode == 2 && s.item[0].temp == 21);
  CHECK(!s.item[1].en && s.item[1].act == SA_OFF);
  const char *bad[] = {"x", "1,31,420,1,2,21", "1,31,420,1,2,21,0;", "1,0,420,1,2,21,0", "1,128,420,1,2,21,0", "1,31,1440,1,2,21,0",
                       "1,31,420,3,2,21,0", "1,31,420,1,5,21,0", "1,31,420,1,2,15,0", "1,31,420,1,2,31,0", "1,31,420,1,2,21,6",
                       "2,31,420,1,2,21,0", "1,31,420,1,2,21,0,", "1,31,420,1,2,21,0 ", "1,31,-1,1,2,21,0", "1,31,99999999999,1,2,21,0", ";"};
  for (auto b : bad) { CHECK(!schedParse(b, s, 16, 30)); }
  CHECK(s.n == 2);                                   // unchanged after errors
  char big[1024] = "";
  for (int i = 0; i < SCHED_MAX; i++) { strcat(big, i ? ";" : ""); strcat(big, "1,127,1439,1,4,30,5"); }
  CHECK(schedParse(big, s, 16, 30) && s.n == SCHED_MAX);
  strcat(big, ";1,127,1439,1,4,30,5");
  CHECK(!schedParse(big, s, 16, 30));

  // ---- weekdays: 2026-12-24 is a Thursday ----
  schedParse("1,8,480,1,2,21,0", s, 16, 30);         // Thursday 08:00
  CHECK(schedDue(s, at(2026,12,24,7,59,59), at(2026,12,24,8,0,0), due, SCHED_MAX) == 1 && due[0].idx == 0);
  CHECK(schedDue(s, at(2026,12,24,8,0,0), at(2026,12,24,8,0,1), due, SCHED_MAX) == 0);   // only once
  CHECK(schedDue(s, at(2026,12,25,7,59), at(2026,12,25,8,1), due, SCHED_MAX) == 0);
  CHECK(schedNext(s, at(2026,12,24,8,0)).t == at(2026,12,31,8,0));
  CHECK(schedNext(s, at(2026,12,24,7,0)).t == at(2026,12,24,8,0));
  CHECK(countRuns(s, at(2026,12,20,0,0), at(2027,1,3,0,0), 60) == 2);

  // ---- same instant and midnight ----
  schedParse("1,127,1439,0,0,24,0;1,127,0,1,1,24,0;1,127,0,2,1,26,0", s, 16, 30);
  int n = schedDue(s, at(2026,12,24,23,55), at(2026,12,25,0,2), due, SCHED_MAX);
  CHECK(n == 3 && due[0].idx == 0 && due[1].idx == 1 && due[2].idx == 2);
  CHECK(schedDue(s, at(2026,12,31,23,59,30), at(2027,1,1,0,0,30), due, SCHED_MAX) == 2);  // new year

  // ---- daylight saving time: one run per day, never zero or two ----
  schedParse("1,127,150,1,1,24,0", s, 16, 30);       // 02:30 every day
  CHECK(countRuns(s, at(2026,3,28,12,0), at(2026,3,29,12,0)) == 1);     // 02:30 does not exist
  CHECK(countRuns(s, at(2026,10,24,12,0), at(2026,10,25,12,0)) == 1);   // 02:30 happens twice
  schedParse("1,127,420,1,1,24,0", s, 16, 30);
  CHECK(schedNext(s, at(2026,3,28,12,0)).t == at(2026,3,29,7,0));
  CHECK(schedNext(s, at(2026,10,24,12,0)).t == at(2026,10,25,7,0));

  // ---- days to skip once ----
  schedParse("1,127,480,1,2,21,0", s, 16, 30);
  time_t thu = at(2026,12,24,10,0);
  schedSetSkip(s, 1 << 4 | 1 << 3, thu);             // Friday and Thursday (today)
  CHECK(schedSkipMask(s, thu) == (1 << 4 | 1 << 3));
  CHECK(schedNext(s, thu).t == at(2026,12,26,8,0));
  CHECK(schedSkipMask(s, at(2026,12,25,1,0)) == 1 << 4);
  CHECK(schedSkipMask(s, at(2026,12,26,1,0)) == 0);  // expired
  CHECK(schedNext(s, at(2026,12,31,9,0)).t == at(2027,1,1,8,0));        // next Friday runs again
  schedSetSkip(s, 0, thu);
  CHECK(schedNext(s, thu).t == at(2026,12,25,8,0));

  // ---- disabled items, empty schedule ----
  schedParse("0,127,480,1,2,21,0", s, 16, 30);
  CHECK(schedNext(s, thu).idx == -1);
  schedParse("", s, 16, 30);
  CHECK(schedNext(s, thu).idx == -1 && schedDue(s, thu, thu + 600, due, SCHED_MAX) == 0);

  printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
