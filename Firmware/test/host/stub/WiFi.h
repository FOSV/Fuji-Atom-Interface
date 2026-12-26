#pragma once
// Simulated radio: networks around, scan and connection times, hotspot
#include "Arduino.h"
#include <vector>

enum { WL_CONNECTED = 3, WL_DISCONNECTED = 6 };
enum { WIFI_SCAN_RUNNING = -1, WIFI_SCAN_FAILED = -2 };
enum { WIFI_AUTH_OPEN = 0, WIFI_AUTH_WPA2_PSK = 3 };
enum { WIFI_REASON_ASSOC_LEAVE = 8, WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT = 15, WIFI_REASON_NO_AP_FOUND = 201,
       WIFI_REASON_AUTH_FAIL = 202, WIFI_REASON_HANDSHAKE_TIMEOUT = 204 };
enum arduino_event_id_t { ARDUINO_EVENT_WIFI_STA_DISCONNECTED };
struct arduino_event_info_t { struct { uint8_t reason; } wifi_sta_disconnected; };

struct Router { String ssid, pwd; int rssi; bool hidden; };

struct FakeWiFi {
  std::vector<Router> air;                 // what is around now
  std::function<void(arduino_event_id_t, arduino_event_info_t)> cb;
  bool     up = false, ap = false, scanBusy = false, joining = false;
  int      stations = 0, scans = 0, joins = 0;
  uint32_t scanEnd = 0, joinEnd = 0;
  bool     staleStatus = false;            // status() keeps saying "connected" after the connection is lost
  struct { FakeWiFi *w; bool hasIP() { return w->up; } } STA{this};
  bool     portalOpenAtJoin = false, scanWhileJoining = false;
  int      portals = 0;                    // open servers on port 80
  String   ssid, pwd, cur, apPwd;
  std::vector<Router> found;

  template <class F> void onEvent(F f, arduino_event_id_t) { cb = f; }
  int  status() { return up || staleStatus ? WL_CONNECTED : WL_DISCONNECTED; }
  bool disconnect() { staleStatus = up = joining = false; return true; }
  void begin(const char *s, const char *p) { ssid = s; pwd = p; joining = true; joins++; joinEnd = fakeMs + 3000; portalOpenAtJoin |= portals > 0; }
  void scanDelete() { found.clear(); }
  int  scanNetworks(bool, bool) { scanWhileJoining |= joining; scans++; scanBusy = true; scanEnd = fakeMs + 3000; return WIFI_SCAN_RUNNING; }
  int  scanComplete() { return scanBusy ? WIFI_SCAN_RUNNING : (int)found.size(); }
  String SSID() { return cur; }
  String SSID(int i) { return found[i].hidden ? String("") : found[i].ssid; }
  int  RSSI(int i) { return found[i].rssi; }
  int  encryptionType(int i) { return found[i].pwd.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK; }
  bool softAPConfig(IPAddress, IPAddress, IPAddress) { return true; }
  bool softAP(const char *, const char *p) { apPwd = p; return ap = true; }
  bool softAPdisconnect(bool) { ap = false; return true; }
  int  softAPgetStationNum() { return ap ? stations : 0; }

  void fail(uint8_t r) { arduino_event_info_t i; i.wifi_sta_disconnected.reason = r; cb(ARDUINO_EVENT_WIFI_STA_DISCONNECTED, i); }
  void step() {
    if (scanBusy && fakeMs >= scanEnd) { scanBusy = false; found = air; }
    if (joining && fakeMs >= joinEnd) {
      joining = false;
      for (auto &r : air) if (r.ssid == ssid) {
        if (r.pwd == pwd) { up = true; cur = ssid; } else fail(WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT);
        return;
      }
      fail(WIFI_REASON_NO_AP_FOUND);
    }
    if (up) {
      bool there = false;
      for (auto &r : air) there |= r.ssid == cur;
      if (!there) { up = false; fail(WIFI_REASON_NO_AP_FOUND); }
    }
  }
};
extern FakeWiFi WiFi;
