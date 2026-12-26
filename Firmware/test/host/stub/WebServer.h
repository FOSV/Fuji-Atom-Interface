#pragma once
#include "WiFi.h"
struct WebServer {
  bool open = false;
  WebServer(int) {}
  ~WebServer() { stop(); }
  template <class F> void onNotFound(F) {}
  void begin() { open = true; WiFi.portals++; }
  void stop() { if (open) WiFi.portals--; open = false; }
  void handleClient() {}
  void sendHeader(const char *, const String &) {}
  void send(int) {}
};
