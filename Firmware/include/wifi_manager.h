#pragma once
// ------------------------------------------------------------------
// WiFi manager: several saved networks and automatic setup hotspot.
//
// - It scans and joins the strongest saved network, then tries the saved
//   networks that are not visible (they may be hidden).
// - After power on, if there is no saved network, if none is visible or if the
//   visible ones refuse the connection twice, it opens the hotspot.
// - With the hotspot open it keeps looking for the saved networks (after a power
//   cut the Atom starts before the router) and closes it once connected.
//   While a phone is on the hotspot it only looks around every 30 seconds, without
//   disturbing it, and joins a saved network as soon as it is visible. The search
//   pauses while somebody is using the WiFi page only if the hotspot was asked for
//   with the button, or if a visible network has just refused the connection.
// - Once connected, the hotspot does not open again until the next restart:
//   a router that is off for a while does not open it.
//
// Nothing here blocks: the bus and the HomeKit loop keep running.
// HomeSpan opens its own server on port 80 as soon as WiFi is connected, so the
// captive portal on the same port is always closed before joining a network.
// ------------------------------------------------------------------

#include <Arduino.h>
#include <WiFi.h>
#include <patient_web_server.h>
#include <DNSServer.h>
#include "wifi_known.h"

class WifiManager {
public:
  enum Error : uint8_t { ERR_NONE, ERR_PASSWORD, ERR_ABSENT, ERR_OTHER };

  WifiList known = {};
  WifiSeen seen[WIFI_SEEN_MAX];
  int      nSeen = 0;

  void (*onHotspot)(bool open) = nullptr;     // called after the hotspot opens or closes
  void (*onJoined)(const WifiNet &w) = nullptr;   // the network of join() works: to be saved

  // pagePath: page opened by the captive portal, on port pagePort
  void begin(const char *apName, const char *apPass, uint16_t pagePort, const char *pagePath, bool openNow) {
    _apName = apName;
    setPassword(apPass);
    _target = "http://" + _ip.toString() + ":" + String(pagePort) + pagePath;
    WiFi.onEvent([this](arduino_event_id_t, arduino_event_info_t info) {
      uint8_t r = info.wifi_sta_disconnected.reason;
      if (r == WIFI_REASON_ASSOC_LEAVE) return;            // our own disconnect
      _failAt = millis();
      _failReason = r ? r : 1;
    }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
    if (openNow) { openHotspot(); used(); _hold = true; }
    wait(0);
  }

  // An open hotspot keeps its password until it closes, not to disconnect the phone in use
  void setPassword(const char *p) { _apPass = p; }
  // Password of the hotspot now open
  const String &openPassword() const { return _openPass; }

  // Call it from the main loop, after homeSpan.poll()
  void tick() {
    if (_portal) _portal->handleClient();
    bool scanEnded = pollScan();

    if (connected()) {
      if (!_wasUp) {
        _wasUp = _everUp = true; _upAt = millis(); _err = ERR_NONE; _rounds = 0;
        if (_new == TRYING && WiFi.SSID() == _cand.ssid && onJoined) onJoined(_cand);
        _new = NONE;
        _rejected[0] = 0;
      }
      _st = WAIT;
      // the phone in use on the hotspot has one minute to read the new address
      if (_ap && (!WiFi.softAPgetStationNum() || millis() - _upAt > 60000)) closeHotspot();
      if (_scanAsked && !_scanning) startScan();
      return;
    }
    if (_wasUp) { _wasUp = false; wait(0); }

    switch (_st) {
      case WAIT:
        if (_scanAsked && !_scanning) startScan();
        if (_scanning) break;
        if (_new == ASKED) {
          if (millis() - _stAt < _waitMs) break;
          _new = TRYING;
          tryNet(_cand);
          break;
        }
        if (millis() - _stAt < _waitMs) break;
        if (!known.n) { openHotspot(); wait(5000); break; }
        if (!inUse()) _hold = false;
        if (_hold) break;
        _rejected[0] = 0;
        WiFi.disconnect();
        _st = SCAN;
        startScan();
        break;

      case SCAN: {
        if (!scanEnded) break;
        int visible = wifiOrder(known, seen, nSeen, _order);
        _nOrder = known.n;
        _roundVisible = visible > 0;
        _err = visible ? ERR_NONE : ERR_ABSENT;
        if (!visible && _ap && (inUse() || WiFi.softAPgetStationNum()) && ++_quiet < 4) { wait(30000); break; }
        _quiet = 0;
        if (!visible) openHotspot();
        if (_nOrder) tryNet(known.item[_order[_idx = 0]]); else wait(0);
        break;
      }

      case TRY: {
        uint32_t now = millis();
        bool failed = _failReason && now - _failAt > 4000;
        if (!failed && now - _stAt < 20000) break;
        if (_new == TRYING) {                  // refused: forget it
          _err = errorOf(_failReason);
          strcpy(_rejected, _cand.ssid);
          _new = NONE;
          _hold = true;                        // whoever is on the page has to correct the password
          WiFi.disconnect();
          wait(30000);
          break;
        }
        // the reason of a visible network is more useful than "not found" of the others
        Error e = errorOf(_failReason);
        if (e != ERR_ABSENT || _nOrder == 1 || _err == ERR_NONE) _err = e;
        WiFi.disconnect();
        if (_idx + 1 < _nOrder) { tryNet(known.item[_order[++_idx]]); break; }
        if (_rounds < 255) _rounds++;
        if (_roundVisible && _rounds >= 2) openHotspot();
        if (_roundVisible) _hold = true;       // whoever is on the page has to correct the password
        wait(_ap ? (_roundVisible && WiFi.softAPgetStationNum() ? 120000 : 30000) : min(30000UL, 5000UL << min((int)_rounds, 3)));
        break;
      }
    }
    // reopened one second after an attempt, when a late connection can no longer arrive
    if (_ap && !_portal && !_everUp && _st == WAIT && _new == NONE && millis() - _stAt > 1000) openPortal();
  }

  // Tell that somebody is using the WiFi page, for the next 5 minutes
  void used() { _usedAt = millis(); _usedOnce = true; }

  // Try this network now. It is not in the list: onJoined() is called if it works.
  void join(const WifiNet &w) {
    if (connected()) return;
    _cand = w;
    _new = ASKED;
    _rejected[0] = 0;
    _err = ERR_NONE;
    if (_st == TRY) WiFi.disconnect();
    wait(700);                       // let the answer reach the phone first
  }

  bool remove(const char *ssid) {
    if (!wifiRemove(known, ssid)) return false;
    // indexes have changed: start again
    if (_new != NONE) return true;
    if (!connected()) { if (_st == TRY) WiFi.disconnect(); wait(1000); }
    return true;
  }

  void askScan()        { _scanAsked = true; }
  bool scanning() const { return _scanning || _scanAsked; }
  // The status alone is not enough: Arduino leaves it on "connected" when the router
  // ends the connection with reason 2 (authentication expired)
  bool connected() const { return WiFi.status() == WL_CONNECTED && WiFi.STA.hasIP(); }
  bool connecting() const { return !connected() && (_st == TRY || _new != NONE); }
  // Name of the last network of join() that did not work, or ""
  const char *rejected() const { return _rejected; }
  bool hotspot() const  { return _ap; }
  Error error() const   { return _err; }
  const char *trying() const {
    if (_new != NONE) return _cand.ssid;
    int i = _st == TRY ? _order[_idx] : -1;
    return i >= 0 && i < known.n ? known.item[i].ssid : "";
  }
  // Is this client connected through the hotspot?
  bool fromHotspot(const IPAddress &local, const IPAddress &remote) const {
    return _ap && local == _ip && remote[0] == _ip[0] && remote[1] == _ip[1] && remote[2] == _ip[2];
  }

private:
  enum State : uint8_t { WAIT, SCAN, TRY };

  const IPAddress _ip = IPAddress(10, 47, 80, 1);   // unlikely to clash with a home network
  const char *_apName = "";
  String      _apPass, _openPass, _target;
  DNSServer   _dns;
  PatientWebServer *_portal = nullptr;

  State    _st = WAIT;
  uint32_t _stAt = 0, _waitMs = 0;
  uint8_t  _order[WIFI_KNOWN_MAX] = {};
  int      _nOrder = 0, _idx = 0;
  enum New : uint8_t { NONE, ASKED, TRYING } _new = NONE;
  WifiNet  _cand = {};                  // network of join(), not saved yet
  char     _rejected[33] = "";
  uint8_t  _rounds = 0;
  bool     _roundVisible = false;
  bool     _hold = false;               // no search while the WiFi page is in use
  uint8_t  _quiet = 0;                  // searches without trying the networks that are not visible
  Error    _err = ERR_NONE;
  bool     _ap = false, _wasUp = false, _everUp = false;
  uint32_t _upAt = 0;
  uint32_t _usedAt = 0;
  bool     _usedOnce = false;
  bool     _scanAsked = false, _scanning = false;
  uint32_t _scanAt = 0;
  volatile uint8_t  _failReason = 0;    // written by the WiFi event task
  volatile uint32_t _failAt = 0;

  bool inUse() const { return _ap && _usedOnce && millis() - _usedAt < 300000; }

  void wait(uint32_t ms) { _st = WAIT; _stAt = millis(); _waitMs = ms; }

  static Error errorOf(uint8_t reason) {
    switch (reason) {
      case WIFI_REASON_NO_AP_FOUND:            return ERR_ABSENT;
      case WIFI_REASON_AUTH_FAIL:
      case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
      case WIFI_REASON_HANDSHAKE_TIMEOUT:      return ERR_PASSWORD;
      default:                                 return ERR_OTHER;
    }
  }

  void tryNet(const WifiNet &w) {
    closePortal();
    _failReason = 0;
    _st = TRY;
    _stAt = millis();
    WiFi.begin(w.ssid, w.pwd);
  }

  void startScan() {
    _scanAsked = false;
    _scanning = true;
    _scanAt = millis();
    WiFi.scanDelete();
    WiFi.scanNetworks(true, true);
  }

  // True when a scan has just ended, also without results
  bool pollScan() {
    if (!_scanning) return false;
    int n = WiFi.scanComplete();
    if (n < 0 && millis() - _scanAt < (n == WIFI_SCAN_RUNNING ? 15000 : 1000)) return false;
    _scanning = false;
    nSeen = 0;
    for (int i = 0; i < n; i++) {
      String s = WiFi.SSID(i);
      if (!s.length() || s.length() > 32) continue;
      int8_t r = constrain((int)WiFi.RSSI(i), -127, 0);
      int k = 0;
      while (k < nSeen && s != seen[k].ssid) k++;
      if (k < nSeen) { if (r > seen[k].rssi) seen[k].rssi = r; continue; }
      if (nSeen == WIFI_SEEN_MAX) {
        // full: a saved network must not be left out
        if (wifiFind(known, s.c_str()) < 0) continue;
        k = WIFI_SEEN_MAX - 1;
        while (k > 0 && wifiFind(known, seen[k].ssid) >= 0) k--;
      } else {
        nSeen++;
      }
      strcpy(seen[k].ssid, s.c_str());
      seen[k].rssi = r;
      seen[k].locked = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    }
    WiFi.scanDelete();
    return true;
  }

  void openHotspot() {
    if (_ap || _everUp) return;
    WiFi.softAPConfig(_ip, _ip, IPAddress(255, 255, 255, 0));
    if (!WiFi.softAP(_apName, _apPass.c_str())) return;
    _openPass = _apPass;
    _ap = true;
    _dns.start(53, "*", _ip);
    if (!nSeen) askScan();
    if (onHotspot) onHotspot(true);
  }

  void closeHotspot() {
    closePortal();
    _dns.stop();
    WiFi.softAPdisconnect(true);
    _ap = false;
    if (onHotspot) onHotspot(false);
  }

  // Port 80 of the hotspot: every address leads to the WiFi page
  void openPortal() {
    _portal = new PatientWebServer(80);
    _portal->onNotFound([this]() {
      _portal->sendHeader("Location", _target);
      _portal->sendHeader("Cache-Control", "no-store");
      _portal->send(302);
    });
    _portal->begin();
  }

  void closePortal() {
    if (!_portal) return;
    _portal->stop();
    delete _portal;
    _portal = nullptr;
  }
};
