#pragma once
#include "Arduino.h"
struct DNSServer {
  bool start(int, const char *, IPAddress) { return true; }
  void stop() {}
};
