#pragma once
#include <WebServer.h>

// WebServer serves one connection at a time and waits up to 5 seconds for its request.
// Browsers also open connections in advance, without sending anything: here they wait
// aside, so they do not hold up the others.
class PatientWebServer : public WebServer {
 public:
  using WebServer::WebServer;

  void handleClient() override {
    if (_currentStatus == HC_NONE && !nextClient()) {
      delay(1);
      return;
    }
    WebServer::handleClient();
  }

 private:
  static const int      SLOTS   = 4;
  static const uint32_t MAX_IDLE = 5000;   // ms
  struct { NetworkClient client; uint32_t since; bool used = false; } waiting[SLOTS];

  void drop(int i) {
    waiting[i].client = NetworkClient();
    waiting[i].used = false;
  }

  // The first connection with a request becomes the current one
  bool nextClient() {
    while (_server.hasClient()) {
      NetworkClient c = _server.accept();
      if (!c) break;
      c.setNoDelay(true);                  // headers and content are sent apart: do not wait between them
      int k = 0;                           // a free place, or the one that has been idle the longest
      for (int i = 0; i < SLOTS; i++) {
        if (!waiting[i].used) { k = i; break; }
        if (!waiting[i].client.available() && (waiting[k].client.available() || (int32_t)(waiting[i].since - waiting[k].since) < 0)) k = i;
      }
      waiting[k].client = c;
      waiting[k].since = millis();
      waiting[k].used = true;
    }
    int next = -1;
    for (int i = 0; i < SLOTS; i++) {
      if (!waiting[i].used) continue;
      if (waiting[i].client.available()) {
        if (next < 0 || (int32_t)(waiting[i].since - waiting[next].since) < 0) next = i;
      } else if (!waiting[i].client.connected() || millis() - waiting[i].since > MAX_IDLE) {
        drop(i);
      }
    }
    if (next < 0) return false;
    _currentClient = waiting[next].client;
    drop(next);
    _currentStatus = HC_WAIT_READ;
    _statusChange = millis();
    return true;
  }
};
