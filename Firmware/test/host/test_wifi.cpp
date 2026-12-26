// Host tests of the saved networks and of the hotspot logic, with a simulated radio. From the Firmware folder:
//   g++ -std=c++17 -Wall -Itest/host/stub -Iinclude test/host/test_wifi.cpp -o /tmp/tw && /tmp/tw
#include <stdio.h>
#include <memory>
#include "wifi_manager.h"

uint32_t fakeMs;
FakeWiFi WiFi;

static int fails = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static WifiManager *mgr;

struct Sim {
  std::unique_ptr<WifiManager> m{new WifiManager};
  Sim(std::vector<Router> air, std::vector<std::pair<const char *, const char *>> saved, bool openNow = false, uint32_t t0 = 1000) {
    fakeMs = t0;
    WiFi = FakeWiFi();
    WiFi.STA.w = &WiFi;
    WiFi.air = air;
    for (auto &s : saved) wifiPut(m->known, s.first, s.second);
    mgr = m.get();
    m->onJoined = [](const WifiNet &w) { wifiPut(mgr->known, w.ssid, w.pwd); };       // as main.cpp does
    m->begin("FujiAtom-TEST", "fujiatom", 8080, "/wifi", openNow);
  }
  // HomeSpan needs port 80 as soon as WiFi is up, and the radio does one thing at a time
  ~Sim() { CHECK(!WiFi.portalOpenAtJoin && !WiFi.scanWhileJoining); }
  void join(const char *ssid, const char *pwd) {
    WifiNet w = {};
    strcpy(w.ssid, ssid);
    strcpy(w.pwd, pwd);
    m->join(w);
  }
  void run(uint32_t sec) { for (uint32_t i = 0; i < sec * 20; i++) { fakeMs += 50; WiFi.step(); m->tick(); } }
  // seconds until the condition, or -1
  template <class F> int until(F f, int maxSec) { for (int i = 0; i < maxSec; i++) { if (f()) return i; run(1); } return f() ? maxSec : -1; }
};
static bool ap() { return WiFi.ap; }
static bool up() { return WiFi.up; }

int main() {
  // ---- list ----
  WifiList l = {};
  CHECK(wifiPut(l, "a", "12345678") == 0 && wifiPut(l, "b", "") == 1 && wifiPut(l, "a", "87654321") == 0 && l.n == 2);
  CHECK(wifiPut(l, "", "12345678") < 0 && wifiPut(l, "c", "short") < 0 && wifiPut(l, "123456789012345678901234567890123", "") < 0);
  for (auto s : {"c", "d", "e"}) CHECK(wifiPut(l, s, "") >= 0);
  CHECK(wifiPut(l, "f", "") < 0 && wifiPut(l, "e", "12345678") == 4);
  CHECK(wifiRemove(l, "b") && !wifiRemove(l, "b") && l.n == 4 && wifiFind(l, "c") == 1);
  WifiSeen seen[] = {{"d", -40, true}, {"a", -80, true}, {"x", -20, true}, {"a", -50, true}};
  uint8_t o[WIFI_KNOWN_MAX];
  CHECK(wifiOrder(l, seen, 4, o) == 2 && o[0] == 2 && o[1] == 0);
  CHECK(wifiOrder(l, seen, 0, o) == 0 && o[0] == 0 && o[3] == 3);

  const Router home{"Home", "password1", -60, false}, office{"Office", "password2", -50, false}, other{"Neighbour", "xxxxxxxx", -40, false};
  const Router hidden{"Hidden", "password3", -55, true};

  { // no saved network: hotspot at once, portal open, networks listed, stays open
    Sim s({other, home}, {});
    CHECK(s.until(ap, 5) <= 1);
    s.run(10);
    CHECK(WiFi.portals == 1 && s.m->nSeen == 2 && WiFi.joins == 0);
    s.run(3600);
    CHECK(WiFi.ap && WiFi.joins == 0);
    // the phone saves the network: it connects, the hotspot closes after a minute
    WiFi.stations = 1;
    s.m->used();
    s.join("Home", "password1");
    CHECK(s.m->connecting());
    int t = s.until(up, 30);
    CHECK(t >= 0 && t < 8 && WiFi.ap);
    s.run(30); CHECK(WiFi.ap);
    s.run(35); CHECK(!WiFi.ap && WiFi.portals == 0);
  }
  { // wrong password from the phone, then the right one
    Sim s({home}, {});
    s.run(5);
    WiFi.stations = 1; s.m->used();
    s.join("Home", "wrongpass");
    s.run(12);
    CHECK(s.m->error() == WifiManager::ERR_PASSWORD && WiFi.ap && WiFi.portals == 1 && !s.m->connecting());
    CHECK(!s.m->known.n && !strcmp(s.m->rejected(), "Home"));                       // not saved
    int j = WiFi.joins;
    s.run(200); CHECK(WiFi.joins == j);              // paused: the page is in use
    s.m->used();
    s.join("Home", "password1");
    CHECK(s.until(up, 30) >= 0);
  }
  { // a wrong password does not replace the one already saved; a right one does
    Sim s({other}, {{"Home", "password1"}, {"Office", "oldpassword"}});
    s.run(30); WiFi.stations = 1; s.m->used();
    WiFi.air = {office};
    s.join("Office", "wrongpass"); s.run(12);
    CHECK(s.m->known.n == 2 && !strcmp(s.m->known.item[1].pwd, "oldpassword") && !strcmp(s.m->rejected(), "Office"));
    s.m->used(); s.join("Office", "password2");
    CHECK(!s.m->rejected()[0] && s.until(up, 30) >= 0);
    CHECK(s.m->known.n == 2 && !strcmp(s.m->known.item[1].pwd, "password2"));
  }
  { // a refused network does not stop the search of the saved ones for ever
    Sim s({other}, {{"Home", "password1"}});
    s.run(30); WiFi.stations = 1; s.m->used();
    s.join("Neighbour", "wrongpass"); s.run(30);
    CHECK(s.m->known.n == 1 && s.m->error() == WifiManager::ERR_PASSWORD);
    WiFi.air = {home};
    CHECK(s.until(up, 400) >= 0 && WiFi.cur == "Home");
  }
  { // saved and visible: connects, never opens the hotspot; strongest first
    Sim s({other, home, office}, {{"Home", "password1"}, {"Office", "password2"}});
    CHECK(s.until([] { return WiFi.up || WiFi.ap; }, 60) < 10 && WiFi.up && !WiFi.ap && WiFi.cur == "Office");
    // the router dies for a day: no hotspot, then it connects to the other network at once
    WiFi.air = {};
    s.run(86400); CHECK(!WiFi.ap && !WiFi.up && WiFi.scans > 1000);
    WiFi.air = {home};
    CHECK(s.until(up, 90) >= 0 && WiFi.cur == "Home");
  }
  { // none of the saved ones is visible
    Sim s({other}, {{"Home", "password1"}});
    int t = s.until(ap, 60);
    CHECK(t >= 0 && t <= 5);
    s.run(15); CHECK(s.m->error() == WifiManager::ERR_ABSENT);
    // power cut: the router comes back 3 minutes later, nobody is on the hotspot
    s.run(160); WiFi.air = {other, home};
    t = s.until(up, 120);
    CHECK(t >= 0 && t <= 60);
    s.run(2); CHECK(!WiFi.ap);
  }
  { // same, with a phone that joined the hotspot by itself, page never opened
    Sim s({other}, {{"Home", "password1"}});
    WiFi.stations = 1;
    s.run(180); WiFi.air = {home};
    CHECK(s.until(up, 200) >= 0);
  }
  { // same, with the page left open or opened again and again
    Sim s({other}, {{"Home", "password1"}});
    s.run(30); WiFi.stations = 1; s.m->used();
    int j = WiFi.joins;
    for (int i = 0; i < 4; i++) { s.run(20); s.m->used(); CHECK(WiFi.portals == 1); }
    CHECK(WiFi.joins == j);                          // the phone is not disturbed
    WiFi.air = {home};
    CHECK(s.until(up, 90) >= 0);
  }
  { // same, but the saved network is hidden: tried now and then
    Sim s({other}, {{"Hidden", "password3"}});
    s.run(30); WiFi.stations = 1; s.m->used();
    WiFi.air = {hidden};
    CHECK(s.until(up, 200) >= 0);
  }
  { // router off and on with the Atom running, also when Arduino does not notice
    for (bool stale : {false, true}) for (int off : {10, 120, 1800}) {
      Sim s({home}, {{"Home", "password1"}});
      CHECK(s.until(up, 30) >= 0);
      s.run(60);
      WiFi.air = {}; s.run(1); WiFi.staleStatus = stale;
      CHECK(!s.m->connected());
      s.run(off); WiFi.air = {home};
      CHECK(s.until(up, 60) >= 0 && !WiFi.ap);
    }
  }
  { // hidden network: found by trying it
    Sim s({other, hidden}, {{"Home", "password1"}, {"Hidden", "password3"}});
    CHECK(s.until(up, 60) >= 0 && WiFi.cur == "Hidden");
    s.run(2); CHECK(!WiFi.ap);
  }
  { // the password of the router has changed
    Sim s({home}, {{"Home", "oldpassword"}});
    int t = s.until(ap, 120);
    CHECK(t > 10 && t < 60 && s.m->error() == WifiManager::ERR_PASSWORD);
  }
  { // opened with the button: the known network is left alone for 5 minutes
    Sim s({home}, {{"Home", "password1"}}, true);
    s.run(280); CHECK(WiFi.ap && WiFi.joins == 0 && WiFi.portals == 1);
    CHECK(s.until(up, 120) >= 0);
  }
  { // removing the network being tried, millis() overflow
    Sim s({other}, {{"Home", "password1"}, {"Office", "password2"}}, false, 0xFFFFFFFF - 60000);
    s.until([&] { return s.m->connecting(); }, 30);
    CHECK(s.m->remove("Home"));
    s.run(100); WiFi.air = {office};
    CHECK(s.until(up, 120) >= 0 && WiFi.cur == "Office");
  }

  printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
