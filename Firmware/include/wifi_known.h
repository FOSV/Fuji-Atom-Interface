#pragma once
// Saved WiFi networks: list and choice of the network to join.
// No Arduino dependency, so it can be tested on a computer (test/host/test_wifi.cpp).

#include <stdint.h>
#include <string.h>

#define WIFI_KNOWN_MAX  5
#define WIFI_SEEN_MAX   20

struct WifiNet {
  char ssid[33];
  char pwd[65];
};

struct WifiList {
  uint8_t n;
  WifiNet item[WIFI_KNOWN_MAX];
};

struct WifiSeen {            // a network found by the last scan
  char   ssid[33];           // "" = hidden
  int8_t rssi;
  bool   locked;
};

static inline bool wifiValid(const char *ssid, const char *pwd) {
  size_t s = strlen(ssid), p = strlen(pwd);
  return s >= 1 && s <= 32 && (p == 0 || (p >= 8 && p <= 64));
}

static inline int wifiFind(const WifiList &l, const char *ssid) {
  for (int i = 0; i < l.n; i++) if (!strcmp(l.item[i].ssid, ssid)) return i;
  return -1;
}

// Add a network, or replace the password of a saved one. Index, or -1 if invalid or full.
static inline int wifiPut(WifiList &l, const char *ssid, const char *pwd) {
  if (!wifiValid(ssid, pwd)) return -1;
  int i = wifiFind(l, ssid);
  if (i < 0) {
    if (l.n >= WIFI_KNOWN_MAX) return -1;
    i = l.n++;
  }
  memset(&l.item[i], 0, sizeof(WifiNet));
  strcpy(l.item[i].ssid, ssid);
  strcpy(l.item[i].pwd, pwd);
  return i;
}

static inline bool wifiRemove(WifiList &l, const char *ssid) {
  int i = wifiFind(l, ssid);
  if (i < 0) return false;
  for (; i + 1 < l.n; i++) l.item[i] = l.item[i + 1];
  l.n--;
  memset(&l.item[l.n], 0, sizeof(WifiNet));
  return true;
}

// Order in which the saved networks are tried: the visible ones first, strongest
// first, then the others, because a hidden network does not appear in the scan.
// Returns how many saved networks are visible.
static inline int wifiOrder(const WifiList &l, const WifiSeen *seen, int nSeen, uint8_t order[WIFI_KNOWN_MAX]) {
  int best[WIFI_KNOWN_MAX];
  int visible = 0;
  for (int i = 0; i < l.n; i++) {
    best[i] = -1000;
    for (int k = 0; k < nSeen; k++)
      if (!strcmp(seen[k].ssid, l.item[i].ssid) && seen[k].rssi > best[i]) best[i] = seen[k].rssi;
    if (best[i] > -1000) visible++;
    int p = i;
    for (; p > 0 && best[order[p - 1]] < best[i]; p--) order[p] = order[p - 1];
    order[p] = i;
  }
  return visible;
}
