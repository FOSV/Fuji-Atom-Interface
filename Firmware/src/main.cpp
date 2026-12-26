/*
 * Fuji-Atom HomeKit
 * Native HomeKit firmware (HomeSpan 2.x) for the Fuji-Atom Interface
 * https://github.com/FOSV/Fuji-Atom-Interface
 *
 * 3-wire bus protocol: FujiHeatPump library by Raal Goff (unreality), MIT.
 * Inspired by unreality/FujiHK, rewritten for HomeSpan 2.x.
 */

#include <Arduino.h>
#include <HomeSpan.h>
#include <sodium.h>
#include "HAP.h"           // HomeSpan internals: paired controllers
#include <qrcode.h>        // ESP-IDF QR code generator
#include <FujiHeatPump.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include <WiFi.h>
#include <lwip/sockets.h>
#include <esp_system.h>
#include <esp_timer.h>
#include "config.h"
#include "web_pages_gz.h"  // web_pages.h compressed by tools/gen_pages.py
#include "web_icons.h"
#include "schedule.h"
#include "patient_web_server.h"
#include "wifi_manager.h"

#define FW_VERSION "2.4.0"

// ------------------------------------------------------------------
// Language of HomeKit names and web pages, stored in NVS.
// The event log and the status page are in Italian or English only.
// ------------------------------------------------------------------

enum Lang : uint8_t { L_IT, L_EN, L_ES, L_DE, L_FR, L_COUNT };
static const char *const LANG_CODES[L_COUNT] = {"it", "en", "es", "de", "fr"};

static uint8_t lang    = L_EN;
static bool    langSet = false;   // false until the user chooses a language

static int langOf(const String &code) {
  for (int i = 0; i < L_COUNT; i++)
    if (code.equalsIgnoreCase(LANG_CODES[i])) return i;
  return -1;
}

static void loadLang() {
  Preferences pr;
  pr.begin("fujiatom", true);
  int l = langOf(pr.getString("lang", ""));
  pr.end();
  langSet = l >= 0;
  if (l < 0) l = langOf(DEFAULT_LANG);
  lang = l < 0 ? L_EN : l;
}

static void saveLang(int l) {
  if (l < 0 || l >= L_COUNT) return;
  Preferences pr;
  pr.begin("fujiatom", false);
  pr.putString("lang", LANG_CODES[l]);
  pr.end();
  lang = l;
  langSet = true;
}

#define TR(it, en) (lang == L_IT ? (it) : (en))

// Names shown by the web pages and by the Home app
typedef const char *const Names[L_COUNT];
static Names ACC_NAME = {"Condizionatore", "Air Conditioner", "Aire acondicionado", "Klimaanlage", "Climatiseur"};
static Names APP_NAME = {"Clima", "A/C", "Clima", "Klima", "Clim"};
static Names FAN_NAME = {"Ventola", "Fan", "Ventilador", "L\u00fcfter", "Ventilateur"};
static Names DRY_NAME = {"Deumidificazione", "Dry", "Deshumidificaci\u00f3n", "Entfeuchten", "D\u00e9shumidification"};

static const char *accName() { return ACC_NAME[lang]; }


// ------------------------------------------------------------------
// State shared between the bus task (core 0) and HomeSpan (core 1)
// ------------------------------------------------------------------

struct AcState {
  bool    bound    = false;
  bool    on       = false;
  uint8_t mode     = static_cast<uint8_t>(FujiMode::AUTO);
  uint8_t temp     = 22;
  uint8_t fan      = static_cast<uint8_t>(FujiFanMode::FAN_AUTO);
  bool    economy  = false;
  bool    swing    = false;
  uint8_t roomTemp = 22;
  uint8_t error    = 0;
};

static AcState           shared;        // last state read from the bus
static AcState           pending;       // commands waiting to be sent
static uint8_t           pendingMask = 0;
static SemaphoreHandle_t mtx;
static volatile uint32_t lastHkWrite = 0;

template <typename F>
static void queueCmd(uint8_t mask, F apply) {
  if (xSemaphoreTake(mtx, pdMS_TO_TICKS(200)) == pdTRUE) {
    apply(pending);
    pendingMask |= mask;
    lastHkWrite = millis();
    xSemaphoreGive(mtx);
  }
}

static bool readShared(AcState &out) {
  if (xSemaphoreTake(mtx, pdMS_TO_TICKS(50)) != pdTRUE) return false;
  out = shared;
  xSemaphoreGive(mtx);
  return true;
}

static bool inHoldoff() { return millis() - lastHkWrite < HK_HOLDOFF_MS; }

// ------------------------------------------------------------------
// Optional features (not every indoor unit supports them)
//
// Each feature can be enabled by hand. When auto-detection is on, the
// firmware watches the bus passively: if the wired remote or the unit
// uses a feature that is not enabled, it is marked as "detected" and the
// web page offers to enable it. Nothing is ever sent to test the unit.
// Enabling or disabling a feature restarts the Atom, because HomeKit
// services are created at boot.
// ------------------------------------------------------------------

enum FeatureId { F_SWING = 0, F_LOUVER, F_COUNT };

struct Feature {
  const char *key;        // NVS / API key
  Names name;
  bool enabled;           // enabled by the user
  bool detected;          // seen on the bus
  bool dismissed;         // suggestion dismissed by the user
};

static Feature features[F_COUNT] = {
  {"swing",  {"Oscillazione alette", "Louver swing", "Oscilaci\u00f3n de lamas", "Lamellen schwenken", "Oscillation des volets"},
   false, false, false},
  {"louver", {"Sposta alette", "Louver step", "Mover lamas", "Lamellen bewegen", "D\u00e9placer les volets"},
   false, false, false},
};

static bool autoDetect = true;
static bool diagLog    = false;
static volatile bool detectFlag[F_COUNT] = {false};   // set by the bus task

static bool featOn(int i) { return features[i].enabled; }

static void loadFeatures() {
  Preferences pr;
  pr.begin("fujiatom", true);
  autoDetect = pr.getBool("autodet", true);
  diagLog    = pr.getBool("diag", false);
  for (auto &f : features) {
    f.enabled   = pr.getBool((String("fe_") + f.key).c_str(), false);
    f.detected  = pr.getBool((String("fd_") + f.key).c_str(), false);
    f.dismissed = pr.getBool((String("fx_") + f.key).c_str(), false);
  }
  pr.end();
}

static void saveFeatures() {
  Preferences pr;
  pr.begin("fujiatom", false);
  pr.putBool("autodet", autoDetect);
  pr.putBool("diag", diagLog);
  for (auto &f : features) {
    pr.putBool((String("fe_") + f.key).c_str(), f.enabled);
    pr.putBool((String("fd_") + f.key).c_str(), f.detected);
    pr.putBool((String("fx_") + f.key).c_str(), f.dismissed);
  }
  pr.end();
}

static int featIndex(const String &k) {
  for (int i = 0; i < F_COUNT; i++) if (k == features[i].key) return i;
  return -1;
}

// ---- Diagnostic log of unknown bits ----
// Bits of the 8-byte frame whose meaning is not known yet.
static const uint8_t UNKNOWN_MASK[8] = {0x00, 0x00, 0xC7, 0x00, 0x00, 0x09, 0x80, 0xFF};

struct DiagEvent { uint8_t raw[8]; };
static DiagEvent    diagQueue[8];
static volatile int diagHead = 0, diagTail = 0;
static portMUX_TYPE diagMux = portMUX_INITIALIZER_UNLOCKED;

// Called by the bus task for every frame (see lib/FujiHeatPump)
static void onBusFrame(const byte raw[8], const FujiFrame &ff) {
  if (ff.messageType != static_cast<byte>(FujiMessageType::STATUS)) return;

  if (autoDetect) {
    if (ff.swingMode && !features[F_SWING].enabled)  detectFlag[F_SWING]  = true;
    if (ff.swingStep && !features[F_LOUVER].enabled) detectFlag[F_LOUVER] = true;
  }

  if (diagLog) {
    // remember the unknown bits per source/destination pair, queue changes
    static uint8_t  keys[8][2];
    static uint32_t last[8][2];
    static int      used = 0;
    uint32_t a = 0, b = 0;
    for (int i = 0; i < 4; i++) a = (a << 8) | (raw[i] & UNKNOWN_MASK[i]);
    for (int i = 4; i < 8; i++) b = (b << 8) | (raw[i] & UNKNOWN_MASK[i]);
    int k = -1;
    for (int i = 0; i < used; i++) if (keys[i][0] == raw[0] && keys[i][1] == ff.messageDest) { k = i; break; }
    bool changed = false;
    if (k < 0 && used < 8) {
      k = used++;
      keys[k][0] = raw[0]; keys[k][1] = ff.messageDest;
      changed = true;
    } else if (k >= 0 && (last[k][0] != a || last[k][1] != b)) {
      changed = true;
    }
    if (k >= 0 && changed) {
      last[k][0] = a; last[k][1] = b;
      portENTER_CRITICAL(&diagMux);
      int next = (diagHead + 1) % 8;
      if (next != diagTail) {
        memcpy(diagQueue[diagHead].raw, raw, 8);
        diagHead = next;
      }
      portEXIT_CRITICAL(&diagMux);
    }
  }
}

// ------------------------------------------------------------------
// Fuji bus task
// ------------------------------------------------------------------

static void fujiTask(void *) {
  FujiHeatPump hp;
  hp.debugPrint = FUJI_DEBUG;
  hp.onFrame = onBusFrame;
  hp.connect(&Serial2, FUJI_SECONDARY, RX_PIN, TX_PIN);
  LOG0("Fuji bus started (%s) RX=%d TX=%d\n", FUJI_SECONDARY ? "SLAVE" : "MASTER", RX_PIN, TX_PIN);

  uint32_t lastBoundCheck = 0;

  for (;;) {
    AcState req;
    uint8_t mask = 0;

    if (xSemaphoreTake(mtx, pdMS_TO_TICKS(20)) == pdTRUE) {
      if (pendingMask) {
        req = pending;
        mask = pendingMask;
        pendingMask = 0;
      }
      xSemaphoreGive(mtx);
    }

    if (mask & kOnOffUpdateMask)       hp.setOnOff(req.on);
    if (mask & kModeUpdateMask)        hp.setMode(req.mode);
    if (mask & kTempUpdateMask)        hp.setTemp(req.temp);
    if (mask & kFanModeUpdateMask)     hp.setFanMode(req.fan);
    if (mask & kEconomyModeUpdateMask) hp.setEconomyMode(req.economy ? 1 : 0);
    if (mask & kSwingModeUpdateMask)   hp.setSwingMode(req.swing ? 1 : 0);
    if (mask & kSwingStepUpdateMask)   hp.setSwingStep(1);

    if (hp.waitForFrame()) {
      delay(60);
      hp.sendPendingFrame();

      FujiFrame *s = hp.getCurrentState();
      AcState st;
      st.bound    = hp.isBound();
      st.on       = s->onOff;
      st.mode     = s->acMode;
      st.temp     = s->temperature;
      st.fan      = s->fanMode;
      st.economy  = s->economyMode;
      st.swing    = s->swingMode;
      st.roomTemp = s->controllerTemp;
      st.error    = s->acError;

      if (xSemaphoreTake(mtx, pdMS_TO_TICKS(50)) == pdTRUE) {
        shared = st;
        xSemaphoreGive(mtx);
      }
    } else if (millis() - lastBoundCheck > 1000) {
      lastBoundCheck = millis();
      if (!hp.isBound() && xSemaphoreTake(mtx, pdMS_TO_TICKS(50)) == pdTRUE) {
        shared.bound = false;
        xSemaphoreGive(mtx);
      }
    }

    vTaskDelay(1);
  }
}

// ------------------------------------------------------------------
// Mappings
// ------------------------------------------------------------------

// RotationSpeed in 5 steps: 20=Quiet 40=Low 60=Medium 80=High 100=Auto
static int fanToSpeed(uint8_t f) {
  switch (static_cast<FujiFanMode>(f)) {
    case FujiFanMode::FAN_QUIET:  return 20;
    case FujiFanMode::FAN_LOW:    return 40;
    case FujiFanMode::FAN_MEDIUM: return 60;
    case FujiFanMode::FAN_HIGH:   return 80;
    default:                      return 100;  // AUTO
  }
}

static uint8_t speedToFan(int s) {
  if (s <= 20) return static_cast<uint8_t>(FujiFanMode::FAN_QUIET);
  if (s <= 40) return static_cast<uint8_t>(FujiFanMode::FAN_LOW);
  if (s <= 60) return static_cast<uint8_t>(FujiFanMode::FAN_MEDIUM);
  if (s <= 80) return static_cast<uint8_t>(FujiFanMode::FAN_HIGH);
  return static_cast<uint8_t>(FujiFanMode::FAN_AUTO);
}

static uint8_t clampTemp(int t) { return constrain(t, TEMP_MIN, TEMP_MAX); }

// ------------------------------------------------------------------
// Thermostat "Air Conditioner"
// Menu: Off / Heat / Cool / Auto, single target temperature.
// In Fan only and Dry the thermostat shows Off: choosing
// Heat/Cool/Auto switches the unit to that mode.
// ------------------------------------------------------------------

// TargetHeatingCoolingState: 0=OFF 1=HEAT 2=COOL 3=AUTO
static int acToHkMode(uint8_t m) {
  switch (static_cast<FujiMode>(m)) {
    case FujiMode::HEAT: return 1;
    case FujiMode::COOL: return 2;
    case FujiMode::AUTO: return 3;
    default:             return -1;   // FAN / DRY
  }
}

static uint8_t hkToAcMode(int m) {
  switch (m) {
    case 1:  return static_cast<uint8_t>(FujiMode::HEAT);
    case 2:  return static_cast<uint8_t>(FujiMode::COOL);
    default: return static_cast<uint8_t>(FujiMode::AUTO);
  }
}

struct FujiThermostat : Service::Thermostat {
  SpanCharacteristic *curState, *tgtState, *curTemp, *tgtTemp;
  uint32_t lastSync = 0;

  FujiThermostat() : Service::Thermostat() {
    new Characteristic::ConfiguredName(accName());
    curState = new Characteristic::CurrentHeatingCoolingState(0);
    tgtState = new Characteristic::TargetHeatingCoolingState(0);
    curTemp  = new Characteristic::CurrentTemperature(22);
    tgtTemp  = new Characteristic::TargetTemperature(24);
    new Characteristic::TemperatureDisplayUnits(0);   // Celsius
    tgtTemp->setRange(TEMP_MIN, TEMP_MAX, 1);
  }

  boolean update() override {
    if (tgtState->updated()) {
      int m = tgtState->getNewVal();
      if (m == 0) {
        queueCmd(kOnOffUpdateMask, [&](AcState &s) { s.on = false; });
      } else {
        queueCmd(kOnOffUpdateMask | kModeUpdateMask, [&](AcState &s) {
          s.on = true;
          s.mode = hkToAcMode(m);
        });
      }
    }
    if (tgtTemp->updated()) {
      int t = constrain((int)lroundf(tgtTemp->getNewVal<float>()), TEMP_MIN, TEMP_MAX);
      queueCmd(kTempUpdateMask, [&](AcState &s) { s.temp = t; });
    }
    return true;
  }

  void loop() override {
    if (millis() - lastSync < 500 || inHoldoff()) return;
    lastSync = millis();
    AcState st;
    if (!readShared(st) || !st.bound) return;

    int hk = st.on ? acToHkMode(st.mode) : 0;
    if (hk < 0) hk = 0;                       // FAN/DRY -> Off
    if (tgtState->getVal() != hk) tgtState->setVal(hk);

    if (curTemp->getVal<float>() != (float)st.roomTemp) curTemp->setVal((float)st.roomTemp);
    float t = (float)clampTemp(st.temp);
    if (tgtTemp->getVal<float>() != t) tgtTemp->setVal(t);

    // CurrentHeatingCoolingState: 0=OFF 1=HEAT 2=COOL
    int cs = 0;
    if (hk == 1) cs = 1;
    else if (hk == 2) cs = 2;
    else if (hk == 3) cs = (st.roomTemp < st.temp) ? 1 : 2;
    if (curState->getVal() != cs) curState->setVal(cs);
  }
};

// ------------------------------------------------------------------
// Fan (Fanv2)
// - Slider in 5 steps: 20 Quiet, 40 Low, 60 Medium, 80 High, 100 Auto.
// - Shown as on whenever the unit is on (any mode), so the speed can
//   always be changed.
// - Turned on while the unit is off: starts Fan only mode.
// - Turned off (button or slider to 0): turns the unit off only in
//   Fan only mode, otherwise it is ignored.
// ------------------------------------------------------------------

struct FujiFan : Service::Fan {
  SpanCharacteristic *active, *speed;
  SpanCharacteristic *swing = nullptr;    // only with the "swing" feature
  uint32_t lastSync = 0;

  FujiFan() : Service::Fan() {
    new Characteristic::ConfiguredName(FAN_NAME[lang]);
    active = new Characteristic::Active(0);
    speed  = new Characteristic::RotationSpeed(100);
    speed->setRange(0, 100, 20);
    if (featOn(F_SWING)) swing = new Characteristic::SwingMode(0);
  }

  boolean update() override {
    AcState st;
    bool have = readShared(st);
    const uint8_t FAN_MODE = static_cast<uint8_t>(FujiMode::FAN);
    bool sent = false;

    if (active->updated() && have) {
      if (active->getNewVal() && !st.on) {
        queueCmd(kOnOffUpdateMask | kModeUpdateMask, [&](AcState &s) {
          s.on = true;
          s.mode = FAN_MODE;
        });
        WEBLOG("HomeKit: %s ON", TR("Solo ventola", "Fan only"));
        sent = true;
      } else if (!active->getNewVal() && st.on && st.mode == FAN_MODE) {
        queueCmd(kOnOffUpdateMask, [&](AcState &s) { s.on = false; });
        WEBLOG("HomeKit: %s OFF", TR("Solo ventola", "Fan only"));
        sent = true;
      }
    }

    int spd = speed->getNewVal();
    if (speed->updated() && spd > 0) {
      queueCmd(kFanModeUpdateMask, [&](AcState &s) { s.fan = speedToFan(spd); });
      sent = true;
    }

    if (swing && swing->updated()) {
      bool v = swing->getNewVal();
      queueCmd(kSwingModeUpdateMask, [&](AcState &s) { s.swing = v; });
      sent = true;
    }

    if (!sent) lastSync = 0;   // command ignored: resync right away
    return true;
  }

  void loop() override {
    if (millis() - lastSync < 500 || inHoldoff()) return;
    lastSync = millis();
    AcState st;
    if (!readShared(st) || !st.bound) return;

    if (active->getVal() != (int)st.on) active->setVal(st.on ? 1 : 0);
    int fs = fanToSpeed(st.fan);
    if (speed->getVal() != fs) speed->setVal(fs);
    if (swing && swing->getVal() != (int)st.swing) swing->setVal(st.swing ? 1 : 0);
  }
};

// ------------------------------------------------------------------
// Louver step: momentary switch, sends one step and turns itself off
// (the bus has no absolute louver position). Only with the "louver" feature.
// ------------------------------------------------------------------

struct LouverStepSwitch : Service::Switch {
  SpanCharacteristic *on;
  uint32_t onSince = 0;

  LouverStepSwitch() : Service::Switch() {
    new Characteristic::ConfiguredName(features[F_LOUVER].name[lang]);
    on = new Characteristic::On(0);
  }

  boolean update() override {
    if (on->getNewVal()) {
      queueCmd(kSwingStepUpdateMask, [](AcState &) {});
      onSince = millis();
    }
    return true;
  }

  void loop() override {
    if (onSince && millis() - onSince > 1000) {
      onSince = 0;
      on->setVal(0);
    }
  }
};

// ------------------------------------------------------------------
// Dry switch: ON turns the unit on in DRY mode, OFF turns it off
// ------------------------------------------------------------------

struct DrySwitch : Service::Switch {
  SpanCharacteristic *on;
  uint32_t lastSync = 0;
  const uint8_t DRY = static_cast<uint8_t>(FujiMode::DRY);

  DrySwitch() : Service::Switch() {
    new Characteristic::ConfiguredName(DRY_NAME[lang]);
    on = new Characteristic::On(0);
  }

  boolean update() override {
    AcState st;
    if (on->getNewVal()) {
      queueCmd(kOnOffUpdateMask | kModeUpdateMask, [&](AcState &s) {
        s.on = true;
        s.mode = DRY;
      });
    } else if (readShared(st) && st.on && st.mode == DRY) {
      queueCmd(kOnOffUpdateMask, [&](AcState &s) { s.on = false; });
    }
    return true;
  }

  void loop() override {
    if (millis() - lastSync < 500 || inHoldoff()) return;
    lastSync = millis();
    AcState st;
    if (!readShared(st) || !st.bound) return;
    int v = (st.on && st.mode == DRY) ? 1 : 0;
    if (on->getVal() != v) on->setVal(v);
  }
};

struct EconomySwitch : Service::Switch {
  SpanCharacteristic *on;
  uint32_t lastSync = 0;

  EconomySwitch() : Service::Switch() {
    new Characteristic::ConfiguredName("Economy");
    on = new Characteristic::On(0);
  }

  boolean update() override {
    bool v = on->getNewVal();
    queueCmd(kEconomyModeUpdateMask, [&](AcState &s) { s.economy = v; });
    return true;
  }

  void loop() override {
    if (millis() - lastSync < 500 || inHoldoff()) return;
    lastSync = millis();
    AcState st;
    if (!readShared(st) || !st.bound) return;
    if (on->getVal() != (int)st.economy) on->setVal(st.economy ? 1 : 0);
  }
};

// ------------------------------------------------------------------
// Mode and fan names / API keys
// ------------------------------------------------------------------

static const char *modeName(uint8_t m) {
  switch (static_cast<FujiMode>(m)) {
    case FujiMode::FAN:  return TR("Solo ventola", "Fan only");
    case FujiMode::DRY:  return TR("Deumidificazione", "Dry");
    case FujiMode::COOL: return TR("Freddo", "Cool");
    case FujiMode::HEAT: return TR("Caldo", "Heat");
    case FujiMode::AUTO: return "Auto";
    default:             return "?";
  }
}

static const char *fanName(uint8_t f) {
  switch (static_cast<FujiFanMode>(f)) {
    case FujiFanMode::FAN_AUTO:   return "Auto";
    case FujiFanMode::FAN_HIGH:   return TR("Alta", "High");
    case FujiFanMode::FAN_MEDIUM: return TR("Media", "Medium");
    case FujiFanMode::FAN_LOW:    return TR("Bassa", "Low");
    case FujiFanMode::FAN_QUIET:  return TR("Silenziosa", "Quiet");
    default:                      return "?";
  }
}

struct KeyMap { const char *key; uint8_t val; };

static const KeyMap MODE_KEYS[] = {
  {"auto", static_cast<uint8_t>(FujiMode::AUTO)}, {"cool", static_cast<uint8_t>(FujiMode::COOL)},
  {"heat", static_cast<uint8_t>(FujiMode::HEAT)}, {"dry",  static_cast<uint8_t>(FujiMode::DRY)},
  {"fan",  static_cast<uint8_t>(FujiMode::FAN)}};

static const KeyMap FAN_KEYS[] = {
  {"auto",  static_cast<uint8_t>(FujiFanMode::FAN_AUTO)},  {"quiet", static_cast<uint8_t>(FujiFanMode::FAN_QUIET)},
  {"low",   static_cast<uint8_t>(FujiFanMode::FAN_LOW)},   {"med",   static_cast<uint8_t>(FujiFanMode::FAN_MEDIUM)},
  {"high",  static_cast<uint8_t>(FujiFanMode::FAN_HIGH)}};

template <size_t N>
static const char *keyOf(const KeyMap (&m)[N], uint8_t v) {
  for (auto &e : m) if (e.val == v) return e.key;
  return "auto";
}

template <size_t N>
static int valOf(const KeyMap (&m)[N], const String &k) {
  for (auto &e : m) if (k == e.key) return e.val;
  return -1;
}

// ------------------------------------------------------------------
// Timers and weekly schedule
//
// They run on the Atom and send the same commands as the web page.
// - On/off timers: one shot, up to 24 hours. They count on the uptime, so
//   they do not need the clock; once the clock is known the end time is
//   also saved, so a timer survives a restart.
// - Weekly schedule: needs the clock (NTP). Until the time is known nothing
//   runs. Events missed by more than SCHED_GRACE (power cut, bus not
//   connected) are skipped, never run late.
// - Nobody is watching when an automatic command is sent: the state read from
//   the bus is checked and the command repeated twice if it had no effect.
// ------------------------------------------------------------------

struct OneShot {
  const char *key;          // NVS key (end time, epoch)
  bool    turnOn;
  int64_t at;               // uptime in seconds, 0 = not set
  bool    saved;            // end time stored in NVS
  int64_t restore;          // end time read at boot, waiting for the clock
};
static OneShot tmOff = {"tm_off", false, 0, false, 0};
static OneShot tmOn  = {"tm_on",  true,  0, false, 0};

static Schedule sched;
static bool     schedOn   = false;    // weekly schedule enabled
static time_t   schedLast = 0;        // events up to this instant are done
static char     tzStr[50] = TIMEZONE; // POSIX time zone, also used by HomeSpan's web log

static int64_t upSec()     { return esp_timer_get_time() / 1000000; }
static bool    clockValid() { return time(nullptr) > 1767225600; }   // after 2026-01-01

static bool tzAllowed(const String &z) {
  if (z.length() < 3 || z.length() >= sizeof(tzStr)) return false;
  if (!isalpha((unsigned char)z[0]) && z[0] != '<') return false;
  for (char c : z) if (!isalnum((unsigned char)c) && !strchr("<>+-,./:", c)) return false;
  return true;
}

static void loadSchedule() {
  Preferences pr;
  pr.begin("fujiatom", true);
  String z = pr.getString("tz", TIMEZONE);
  if (tzAllowed(z)) strlcpy(tzStr, z.c_str(), sizeof(tzStr));
  schedParse(pr.getString("sch", "").c_str(), sched, TEMP_MIN, TEMP_MAX);
  schedOn       = pr.getBool("sch_on", false);
  schedLast     = pr.getLong64("sch_last", 0);
  pr.getBytes("sch_skip", sched.skip, sizeof(sched.skip));
  tmOff.restore = pr.getLong64(tmOff.key, 0);
  tmOn.restore  = pr.getLong64(tmOn.key, 0);
  pr.end();
}

static String schedText() {
  String s;
  for (int i = 0; i < sched.n; i++) {
    const SchedItem &e = sched.item[i];
    char b[40];
    snprintf(b, sizeof(b), "%s%d,%d,%d,%d,%d,%d,%d", i ? ";" : "", e.en, e.days, e.min, e.act, e.mode, e.temp, e.fan);
    s += b;
  }
  return s;
}

static void saveSchedule() {
  Preferences pr;
  pr.begin("fujiatom", false);
  pr.putString("sch", schedText());
  pr.putBool("sch_on", schedOn);
  pr.putLong64("sch_last", schedLast);
  pr.putBytes("sch_skip", sched.skip, sizeof(sched.skip));
  pr.end();
}

static void saveOneShot(OneShot &t, int64_t epoch) {
  Preferences pr;
  pr.begin("fujiatom", false);
  if (epoch) pr.putLong64(t.key, epoch); else pr.remove(t.key);
  pr.end();
}

// minutes = 0 cancels the timer
static void setOneShot(OneShot &t, int minutes) {
  t.at      = minutes ? upSec() + minutes * 60 : 0;
  t.restore = 0;
  t.saved   = minutes && clockValid();
  saveOneShot(t, t.saved ? time(nullptr) + minutes * 60 : 0);
}

static int oneShotLeft(const OneShot &t) {
  return t.at ? (int)max((int64_t)1, t.at - upSec()) : 0;
}

// ---- Automatic commands, checked and repeated ----

static AcState  autoWant;
static uint8_t  autoMask  = 0;        // fields still to be confirmed
static uint32_t autoStart = 0, autoStamp = 0;
static int      autoTries = 0;

static void autoSend() {
  queueCmd(autoMask, [](AcState &s) {
    if (autoMask & kOnOffUpdateMask)   s.on   = autoWant.on;
    if (autoMask & kModeUpdateMask)    s.mode = autoWant.mode;
    if (autoMask & kTempUpdateMask)    s.temp = autoWant.temp;
    if (autoMask & kFanModeUpdateMask) s.fan  = autoWant.fan;
  });
  autoStamp = lastHkWrite;
}

template <typename F>
static void autoCmd(uint8_t mask, F apply) {
  if (lastHkWrite != autoStamp) autoMask = 0;    // someone else gave a command: forget the previous one
  apply(autoWant);
  autoMask |= mask;
  autoStart = millis();
  autoTries = 0;
  autoSend();
}

static void autoVerify() {
  if (!autoMask) return;
  if (lastHkWrite != autoStamp) { autoMask = 0; return; }   // HomeKit or the web page took over
  uint32_t el = millis() - autoStart;
  if (el < HK_HOLDOFF_MS + 1000) return;
  AcState st;
  if (readShared(st) && st.bound) {
    bool ok = !(autoMask & kOnOffUpdateMask) || st.on == autoWant.on;
    if (autoWant.on || !(autoMask & kOnOffUpdateMask)) {
      if ((autoMask & kModeUpdateMask) && st.mode != autoWant.mode) ok = false;
      if ((autoMask & kTempUpdateMask) && st.temp != autoWant.temp) ok = false;
    }                                             // fan: not checked, some modes force it
    if (ok) { autoMask = 0; return; }
  }
  if (autoTries < 2 && el > (uint32_t)(autoTries + 1) * 12000) {
    autoTries++;
    autoSend();
  } else if (el > 36000) {
    autoMask = 0;
    WEBLOG("%s", TR("Comando automatico NON confermato dall'unit\u00e0", "Automatic command NOT confirmed by the unit"));
  }
}

static bool tempMode(uint8_t m) {
  return m == static_cast<uint8_t>(FujiMode::AUTO) || m == static_cast<uint8_t>(FujiMode::COOL) || m == static_cast<uint8_t>(FujiMode::HEAT);
}

static void runSchedItem(const SchedItem &e) {
  const char *P = TR("Programma", "Schedule");
  if (e.act == SA_OFF) {
    autoCmd(kOnOffUpdateMask, [](AcState &s) { s.on = false; });
    WEBLOG("%s %02d:%02d: OFF", P, e.min / 60, e.min % 60);
  } else if (e.act == SA_ON) {
    uint8_t m = MODE_KEYS[e.mode].val;
    uint8_t mask = kOnOffUpdateMask | kModeUpdateMask;
    if (tempMode(m)) mask |= kTempUpdateMask;
    if (e.fan) mask |= kFanModeUpdateMask;
    autoCmd(mask, [&](AcState &s) {
      s.on = true;
      s.mode = m;
      s.temp = e.temp;
      if (e.fan) s.fan = FAN_KEYS[e.fan - 1].val;
    });
    if (tempMode(m)) {
      WEBLOG("%s %02d:%02d: ON, %s, %d \u00b0C", P, e.min / 60, e.min % 60, modeName(m), e.temp);
    } else {
      WEBLOG("%s %02d:%02d: ON, %s", P, e.min / 60, e.min % 60, modeName(m));
    }
  } else {
    // temperature only: never turns the unit on. If a "turn on" of the same
    // schedule is still to be confirmed, look at that instead of the old state.
    AcState st;
    readShared(st);
    bool waiting = autoMask && lastHkWrite == autoStamp;
    bool    on   = (waiting && (autoMask & kOnOffUpdateMask)) ? autoWant.on : st.on;
    uint8_t mode = (waiting && (autoMask & kModeUpdateMask)) ? autoWant.mode : st.mode;
    if (!on || !tempMode(mode)) {
      WEBLOG("%s %02d:%02d: %s", P, e.min / 60, e.min % 60,
             on ? TR("temperatura non cambiata (modalit\u00e0 senza setpoint)", "temperature not changed (mode without setpoint)")
                : TR("temperatura non cambiata (unit\u00e0 spenta)", "temperature not changed (unit off)"));
      return;
    }
    autoCmd(kTempUpdateMask, [&](AcState &s) { s.temp = e.temp; });
    WEBLOG("%s %02d:%02d: %d \u00b0C", P, e.min / 60, e.min % 60, e.temp);
  }
}

static void oneShotTick(OneShot &t, bool bound) {
  const char *name = t.turnOn ? TR("Timer accensione", "On timer") : TR("Timer spegnimento", "Off timer");
  if (clockValid()) {
    time_t now = time(nullptr);
    if (t.restore) {                              // restart while the timer was running
      int64_t left = t.restore - now;
      t.restore = 0;
      if (left < -SCHED_GRACE || left > 86400) {
        saveOneShot(t, 0);
        WEBLOG("%s: %s", name, TR("scaduto mentre l'Atom era spento, annullato", "expired while the Atom was off, cancelled"));
      } else {
        t.at = upSec() + left;
        if (!t.at) t.at = 1;
        t.saved = true;
      }
    } else if (t.at && !t.saved) {                // set before the time was known
      saveOneShot(t, now + (t.at - upSec()));
      t.saved = true;
    }
  }
  if (!t.at || upSec() < t.at) return;
  if (!bound) {
    if (upSec() - t.at < SCHED_GRACE) return;     // wait for the bus
    WEBLOG("%s: %s", name, TR("annullato, bus non collegato", "cancelled, bus not connected"));
  } else {
    bool on = t.turnOn;
    autoCmd(kOnOffUpdateMask, [&](AcState &s) { s.on = on; });
    WEBLOG("%s: %s", name, on ? "ON" : "OFF");
  }
  t.at = 0;
  saveOneShot(t, 0);
}

static void scheduleTick() {
  static uint32_t last = 0;
  static bool     hadClock = false;
  if (millis() - last < 1000) return;
  last = millis();

  AcState st;
  if (!readShared(st)) return;
  autoVerify();

  if (clockValid() && !hadClock) {
    hadClock = true;
    homeSpan.assumeTimeAcquired();     // the first attempt of HomeSpan may have timed out
    time_t from = time(nullptr) - SCHED_GRACE;
    if (schedLast < from) schedLast = from;       // events missed during a short restart still run
  }

  // the weekly schedule goes first, so that a timer ending now has the last word
  if (hadClock) {
    time_t now = time(nullptr);
    if (schedLast > now + 3600) schedLast = now;  // the clock was moved back
    if (!schedOn) {
      schedLast = now;
    } else if (!st.bound) {
      if (now - schedLast > SCHED_GRACE) schedLast = now - SCHED_GRACE;
    } else if (now > schedLast) {
      SchedDue due[SCHED_MAX];
      if (now - schedLast > SCHED_GRACE) schedLast = now - SCHED_GRACE;
      int n = schedDue(sched, schedLast, now, due, SCHED_MAX);
      schedLast = now;
      for (int i = 0; i < n; i++) runSchedItem(sched.item[due[i].idx]);
      if (n) {
        Preferences pr;
        pr.begin("fujiatom", false);
        pr.putLong64("sch_last", schedLast);
        pr.end();
      }
    }
  }
  oneShotTick(tmOn, st.bound);
  oneShotTick(tmOff, st.bound);
}

// "clock", "timer" and "week" objects of /api/state and /api/schedule
static String schedJson() {
  char b[200];
  time_t now = time(nullptr);
  bool ok = clockValid();
  struct tm t;
  localtime_r(&now, &t);
  snprintf(b, sizeof(b), "\"clock\":{\"ok\":%s,\"wd\":%d,\"min\":%d},\"timer\":{\"on\":%d,\"off\":%d},\"week\":{\"on\":%s,\"n\":%d,\"next\":",
           ok ? "true" : "false", schedWday(t), t.tm_hour * 60 + t.tm_min, oneShotLeft(tmOn), oneShotLeft(tmOff),
           schedOn ? "true" : "false", sched.n);
  String j = b;
  SchedDue nx = {0, -1};
  if (ok && schedOn) nx = schedNext(sched, now);
  if (nx.idx < 0) return j + "null}";
  const SchedItem &e = sched.item[nx.idx];
  localtime_r(&nx.t, &t);
  snprintf(b, sizeof(b), "{\"in\":%ld,\"wd\":%d,\"min\":%d,\"act\":%d,\"mode\":%d,\"temp\":%d}}",
           (long)(nx.t - now), schedWday(t), e.min, e.act, e.mode, e.temp);
  return j + b;
}

// ------------------------------------------------------------------
// Health: connection housekeeping and self-recovery
//
// The ESP32 has 16 sockets. HomeSpan keeps HomeKit connections open and has
// no way to notice a peer that vanished without closing (phone or hub that
// left the network): those sockets would stay open forever and, after hours,
// no new connection could be accepted on any port. To prevent it:
//  - TCP keepalive is enabled on every open socket, so dead peers are
//    detected and closed within about 2 minutes;
//  - if the sockets stay (almost) all in use for 1 minute, it restarts;
//  - it restarts if free memory gets critically low;
//  - the HomeSpan watchdog restarts the Atom if the main loop hangs.
// The reason of the last restart is shown on the status page.
// ------------------------------------------------------------------

static String   lastRestart;          // reason of the previous restart
static uint32_t bootCount = 0;
static int      socketsOpen = 0, socketsMax = 0;
static int      hapConnections = 0;     // established TCP connections on port 80 (HomeKit)
static int      socketsFullCount = 0;

static void restartWithReason(const char *why) {
  Preferences pr;
  pr.begin("fujiatom", false);
  pr.putString("rreason", why);
  pr.end();
  WEBLOG("%s: %s", TR("Riavvio automatico", "Automatic restart"), why);
  LOG0("*** Automatic restart: %s\n", why);
  delay(300);
  ESP.restart();
}

static const char *resetReasonText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:  return TR("accensione", "power on");
    case ESP_RST_SW:       return TR("riavvio software", "software restart");
    case ESP_RST_PANIC:    return TR("errore del firmware", "firmware crash");
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return TR("watchdog (firmware bloccato)", "watchdog (firmware hung)");
    case ESP_RST_BROWNOUT: return TR("calo di tensione", "brownout");
    default:               return TR("altro", "other");
  }
}

static void loadRestartInfo() {
  Preferences pr;
  pr.begin("fujiatom", false);
  String saved = pr.getString("rreason", "");
  pr.remove("rreason");
  bootCount = pr.getUInt("boots", 0) + 1;
  pr.putUInt("boots", bootCount);
  pr.end();
  esp_reset_reason_t r = esp_reset_reason();
  lastRestart = (r == ESP_RST_SW && saved.length()) ? saved : String(resetReasonText(r));
}

// Enable TCP keepalive on all open sockets and count them
static void socketHousekeeping() {
  int open = 0, hap = 0;
  for (int fd = LWIP_SOCKET_OFFSET; fd < LWIP_SOCKET_OFFSET + CONFIG_LWIP_MAX_SOCKETS; fd++) {
    int type = 0;
    socklen_t len = sizeof(type);
    if (lwip_getsockopt(fd, SOL_SOCKET, SO_TYPE, &type, &len) != 0) continue;
    open++;
    if (type != SOCK_STREAM) continue;
    sockaddr_in local, peer;
    socklen_t ll = sizeof(local), pl = sizeof(peer);
    if (lwip_getsockname(fd, (sockaddr *)&local, &ll) == 0 && ntohs(local.sin_port) == 80 &&
        lwip_getpeername(fd, (sockaddr *)&peer, &pl) == 0) hap++;
    int on = 1, idle = 60, intvl = 10, cnt = 3;
    lwip_setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &on, sizeof(on));
    lwip_setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof(idle));
    lwip_setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &intvl, sizeof(intvl));
    lwip_setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &cnt, sizeof(cnt));
  }
  socketsOpen = open;
  hapConnections = hap;
  if (open > socketsMax) socketsMax = open;
}

static void healthCheck() {
  static uint32_t lastSock = 0, lastMem = 0;
  uint32_t now = millis();

  if (now - lastSock > 10000) {
    lastSock = now;
    socketHousekeeping();
    // no free socket for new connections for 6 checks in a row (1 minute)
    if (socketsOpen >= CONFIG_LWIP_MAX_SOCKETS - 1) {
      if (++socketsFullCount == 1)
        WEBLOG("%s (%d/%d)", TR("Socket quasi esauriti", "Sockets almost exhausted"), socketsOpen, CONFIG_LWIP_MAX_SOCKETS);
      if (socketsFullCount >= 6) restartWithReason(TR("socket esauriti", "sockets exhausted"));
    } else {
      socketsFullCount = 0;
    }
  }

  if (now - lastMem > 5000) {
    lastMem = now;
    if (ESP.getFreeHeap() < 15000) restartWithReason(TR("memoria esaurita", "out of memory"));
  }

}

static String uptimeText() {
  uint32_t s = millis() / 1000;
  char b[32];
  snprintf(b, sizeof(b), "%lud %02lu:%02lu:%02lu", (unsigned long)(s / 86400), (unsigned long)(s / 3600 % 24),
           (unsigned long)(s / 60 % 60), (unsigned long)(s % 60));
  return b;
}

// ------------------------------------------------------------------
// HomeKit pairing: status, code, QR code, unpair (web Settings page)
//
// HomeSpan stores only a verifier of the setup code, not the code itself,
// so the web page can show only a code that was set from the web page
// (kept in NVS). A code set from the serial monitor is "unknown".
// ------------------------------------------------------------------

#define HK_SETUP_ID   "FUJI"     // must match homeSpan.setQRID()

static String pairCode;          // 8 digits, or "" if unknown

static void loadPairCode() {
  Preferences pr;
  pr.begin("fujiatom", true);
  pairCode = pr.getString("pcode", "");
  pr.end();
}

static bool codeAllowed(const String &c) {
  if (c.length() != 8) return false;
  for (char ch : c) if (ch < '0' || ch > '9') return false;
  const char *bad[] = {"00000000", "11111111", "22222222", "33333333", "44444444", "55555555",
                       "66666666", "77777777", "88888888", "99999999", "12345678", "87654321"};
  for (auto b : bad) if (c == b) return false;
  return true;
}

static bool setPairCode(const String &c) {
  if (!codeAllowed(c)) return false;
  String cmd = "S " + c;
  homeSpan.processSerialCommand(cmd.c_str());
  Preferences pr;
  pr.begin("fujiatom", false);
  pr.putString("pcode", c);
  pr.end();
  pairCode = c;
  WEBLOG("%s", TR("Codice di abbinamento cambiato", "Pairing code changed"));
  return true;
}

static int pairedControllers() { return HAPClient::controllerList.size(); }
static bool isPaired()         { return HAPClient::nAdminControllers() > 0; }

static String setupPayload() {
  if (pairCode.isEmpty()) return "";
  HapQR qr;
  return String(qr.get(pairCode.toInt(), HK_SETUP_ID, static_cast<uint8_t>(Category::AirConditioners)));
}

static String qrSvg;
static void qrToSvg(esp_qrcode_handle_t q) {
  int n = esp_qrcode_get_size(q);
  qrSvg = "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"-4 -4 " + String(n + 8) + " " + String(n + 8) +
          "\" shape-rendering=\"crispEdges\"><rect x=\"-4\" y=\"-4\" width=\"" + String(n + 8) + "\" height=\"" +
          String(n + 8) + "\" fill=\"#fff\"/><path fill=\"#000\" d=\"";
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++)
      if (esp_qrcode_get_module(q, x, y)) { qrSvg += "M"; qrSvg += x; qrSvg += " "; qrSvg += y; qrSvg += "h1v1h-1z"; }
  qrSvg += "\"/></svg>";
}

static String makeQrSvg(const String &text) {
  qrSvg = "";
  esp_qrcode_config_t cfg = {qrToSvg, 4, ESP_QRCODE_ECC_MED};
  esp_qrcode_generate(&cfg, text.c_str());
  return qrSvg;
}

// ------------------------------------------------------------------
// Extra rows in the HomeSpan status page (http://IP/status)
// ------------------------------------------------------------------

static void webStatus(String &r) {
  AcState st;
  if (!readShared(st)) return;
  auto row = [&](const char *k, const String &v) {
    r += "<tr><td>"; r += k; r += "</td><td>"; r += v; r += "</td></tr>\n";
  };
  r += "<tr><td colspan=2><b>Fuji-Atom " FW_VERSION "</b></td></tr>\n";
  row(TR("Acceso da:", "Uptime:"), uptimeText());
  row(TR("Ultimo riavvio:", "Last restart:"), lastRestart + " (#" + String(bootCount) + ")");
  row(TR("Memoria libera:", "Free memory:"), String(ESP.getFreeHeap() / 1024) + " KB (min " + String(ESP.getMinFreeHeap() / 1024) + " KB)");
  row("HomeKit:", isPaired() ? String(TR("abbinato", "paired")) + " (" + pairedControllers() + " " + TR("dispositivi", "controllers") + ", " + hapConnections + " " + TR("connessioni", "connections") + ")"
                             : String(TR("NON abbinato", "NOT paired")));
  row(TR("Socket aperti:", "Open sockets:"), String(socketsOpen) + " / " + String(CONFIG_LWIP_MAX_SOCKETS) + " (max " + String(socketsMax) + ")");
  time_t now = time(nullptr);
  char tb[24] = "--";
  if (clockValid()) { struct tm t; localtime_r(&now, &t); strftime(tb, sizeof(tb), "%Y-%m-%d %H:%M", &t); }
  row(TR("Ora locale:", "Local time:"), tb);
  row(TR("Timer:", "Timers:"), String("ON ") + (tmOn.at ? String(oneShotLeft(tmOn) / 60) + " min" : String("--")) +
      ", OFF " + (tmOff.at ? String(oneShotLeft(tmOff) / 60) + " min" : String("--")));
  row(TR("Programma settimanale:", "Weekly schedule:"), String(schedOn ? "ON" : "OFF") + " (" + sched.n + ")");
  r += "<tr><td colspan=2><b>"; r += TR("Condizionatore", "Air conditioner"); r += "</b></td></tr>\n";
  row(TR("Bus Fuji:", "Fuji bus:"),
      st.bound ? String(TR("collegato", "connected")) + " (" + (FUJI_SECONDARY ? "slave" : "master") + ")"
               : String("<b>") + TR("NON collegato", "NOT connected") + "</b>");
  if (!st.bound) return;
  row(TR("Stato:", "State:"), st.on ? TR("Acceso", "On") : TR("Spento", "Off"));
  row(TR("Modalit&agrave;:", "Mode:"), modeName(st.mode));
  row("Setpoint:", String(st.temp) + " &deg;C");
  row(TR("Temperatura ambiente:", "Room temperature:"), String(st.roomTemp) + " &deg;C");
  row(TR("Ventola:", "Fan:"), fanName(st.fan));
  row("Economy:", st.economy ? TR("S&igrave;", "Yes") : "No");
  if (featOn(F_SWING)) row("Swing:", st.swing ? "ON" : "OFF");
  row(TR("Errore unit&agrave;:", "Unit error:"),
      st.error ? String("<b>") + st.error + "</b>" : String(TR("Nessuno", "None")));
}

// Write state changes read from the bus to the web log
static void logChanges() {
  static AcState prev;
  static bool first = true;
  static uint32_t last = 0;
  if (millis() - last < 1000) return;
  last = millis();
  AcState st;
  if (!readShared(st)) return;
  if (first || st.bound != prev.bound)
    WEBLOG("%s", st.bound ? TR("Bus Fuji collegato", "Fuji bus connected") : TR("Bus Fuji NON collegato", "Fuji bus NOT connected"));
  if (st.bound && !first) {
    if (st.on != prev.on)           WEBLOG("%s", st.on ? TR("Unit\u00e0 accesa", "Unit on") : TR("Unit\u00e0 spenta", "Unit off"));
    if (st.mode != prev.mode)       WEBLOG("%s: %s", TR("Modalit\u00e0", "Mode"), modeName(st.mode));
    if (st.temp != prev.temp)       WEBLOG("Setpoint: %d \u00b0C", st.temp);
    if (st.fan != prev.fan)         WEBLOG("%s: %s", TR("Ventola", "Fan"), fanName(st.fan));
    if (st.economy != prev.economy) WEBLOG("Economy: %s", st.economy ? "ON" : "OFF");
    if (st.swing != prev.swing && featOn(F_SWING)) WEBLOG("Swing: %s", st.swing ? "ON" : "OFF");
    if (st.error != prev.error && st.error) WEBLOG("%s: %d", TR("ERRORE unit\u00e0", "UNIT ERROR"), st.error);
  }
  prev = st;
  first = false;
}

// ------------------------------------------------------------------
// Web server on WEB_PORT: controls, API, login, firmware update, language
// ------------------------------------------------------------------

static PatientWebServer web(WEB_PORT);
static bool      webStarted = false;
static String    webPass;

static String webToken;   // session token (cookie), regenerated when the password changes

static String loadWebPass() {
  Preferences pr;
  pr.begin("fujiatom", true);
  String p = pr.getString("updpass", WEB_DEFAULT_PASS);
  pr.end();
  return p;
}

// ------------------------------------------------------------------
// WiFi: saved networks and setup hotspot (logic in wifi_manager.h)
//
// The list is kept in the "fujiatom" NVS namespace. HomeSpan has room for one
// network only: its copy is kept equal to the network in use, so that the serial
// commands W, X and F and older firmware versions still work.
// ------------------------------------------------------------------

static WifiManager wifi;
static char        apName[40];
static WifiNet     hsWifi;           // the network known to HomeSpan

static void saveWifiList() {
  Preferences pr;
  pr.begin("fujiatom", false);
  pr.putBytes("wifi", &wifi.known, sizeof(wifi.known));
  pr.end();
}

static void syncHomeSpanWifi(const WifiNet &w) {
  if (!strcmp(hsWifi.ssid, w.ssid) && !strcmp(hsWifi.pwd, w.pwd)) return;
  hsWifi = w;
  homeSpan.setWifiCredentials(w.ssid, w.pwd);
}

static void loadWifiList() {
  Preferences pr;
  pr.begin("fujiatom", true);
  if (pr.getBytesLength("wifi") != sizeof(wifi.known) ||
      pr.getBytes("wifi", &wifi.known, sizeof(wifi.known)) != sizeof(wifi.known) || wifi.known.n > WIFI_KNOWN_MAX)
    wifi.known = {};
  pr.end();

  hsWifi = {};
  pr.begin("WIFI", true);            // HomeSpan namespace, same layout as WifiNet
  if (pr.getBytesLength("WIFIDATA") == sizeof(hsWifi)) pr.getBytes("WIFIDATA", &hsWifi, sizeof(hsWifi));
  pr.end();
  hsWifi.ssid[32] = hsWifi.pwd[64] = 0;

  if (!hsWifi.ssid[0]) {             // new device, or erased with X or F
    if (wifi.known.n) { wifi.known = {}; saveWifiList(); }
    return;
  }
  int i = wifiFind(wifi.known, hsWifi.ssid);
  if (i >= 0 && !strcmp(wifi.known.item[i].pwd, hsWifi.pwd)) return;
  // set with W, or saved by an older version
  if (i < 0 && wifi.known.n == WIFI_KNOWN_MAX) {
    WifiNet oldest = wifi.known.item[0];
    wifiRemove(wifi.known, oldest.ssid);
  }
  wifiPut(wifi.known, hsWifi.ssid, hsWifi.pwd);
  saveWifiList();
}

// The hotspot has the same password as the web pages. WPA2 needs at least 8
// characters: with a shorter one, set before v2.4.0, it uses the default
// password and the WiFi page asks for the web password as well.
static bool passAllowed(const String &p) {
  if (p.length() < 8 || p.length() > 63) return false;
  for (char c : p) if (c < 32 || c > 126) return false;
  return true;
}
static bool webPassFitsHotspot() { return passAllowed(webPass); }

static void onHotspot(bool open) {
  WEBLOG("%s: %s", open ? TR("Hotspot aperto", "Hotspot open") : TR("Hotspot chiuso", "Hotspot closed"), apName);
}

// Button action 3 and serial command A: restart with the hotspot open
static void requestHotspot() {
  Preferences pr;
  pr.begin("fujiatom", false);
  pr.putBool("hotspot", true);
  pr.end();
  LOG0("\n*** Restarting with the hotspot %s open...\n\n", apName);
  delay(300);
  ESP.restart();
}

static void startWifi() {
  Preferences pr;
  pr.begin("fujiatom", false);
  bool openNow = pr.getBool("hotspot", false);
  if (openNow) pr.remove("hotspot");
  pr.end();
  wifi.onHotspot = onHotspot;
  wifi.begin(apName, webPassFitsHotspot() ? webPass.c_str() : WEB_DEFAULT_PASS, WEB_PORT, "/wifi", openNow);
}

// Serial command:  @P newpassword
static void cmdSetPass(const char *buf) {
  String p = String(buf + 1);
  p.trim();
  if (!passAllowed(p)) {         // it is also the password of the hotspot (WPA2)
    Serial.printf("\n*** The password must have 8 to 63 characters, without accented letters\n\n");
    return;
  }
  Preferences pr;
  pr.begin("fujiatom", false);
  pr.putString("updpass", p);
  pr.remove("token");          // log out every device
  pr.end();
  Serial.printf("\n*** Web password saved. Restarting...\n\n");
  delay(500);
  ESP.restart();
}

// Serial command:  @L it|en|es|de|fr
static void cmdSetLang(const char *buf) {
  String l = String(buf + 1);
  l.trim();
  if (langOf(l) < 0) {
    Serial.printf("\n*** Language: %s. Use  @L it|en|es|de|fr\n\n", LANG_CODES[lang]);
    return;
  }
  saveLang(langOf(l));
  Serial.printf("\n*** Language: %s. Restarting to apply it to HomeKit names...\n\n", LANG_CODES[lang]);
  delay(500);
  ESP.restart();
}

// Serial command:  @F                 show optional features
//                  @F swing 1|0       enable/disable a feature (restarts)
//                  @F auto 1|0        auto-detection
//                  @F diag 1|0        diagnostic log of unknown bits
static void cmdFeatures(const char *buf) {
  String a = String(buf + 1);
  a.trim();
  int sp = a.indexOf(' ');
  String k = sp > 0 ? a.substring(0, sp) : a;
  String v = sp > 0 ? a.substring(sp + 1) : "";
  v.trim();
  bool on = (v == "1" || v == "on");
  if (k == "auto" && v.length()) { autoDetect = on; saveFeatures(); }
  else if (k == "diag" && v.length()) { diagLog = on; saveFeatures(); }
  else if (featIndex(k) >= 0 && v.length()) {
    Feature &f = features[featIndex(k)];
    bool changed = (f.enabled != on);
    f.enabled = on;
    if (on) f.dismissed = false;
    saveFeatures();
    if (changed) {
      Serial.printf("\n*** %s %s. Restarting...\n\n", f.name[L_EN], on ? "enabled" : "disabled");
      delay(500);
      ESP.restart();
    }
  }
  Serial.printf("\n*** Auto-detection: %s   Diagnostic log: %s\n", autoDetect ? "ON" : "OFF", diagLog ? "ON" : "OFF");
  for (auto &f : features)
    Serial.printf("    %-7s %-14s enabled=%s detected=%s\n", f.key, f.name[L_EN], f.enabled ? "yes" : "no", f.detected ? "yes" : "no");
  Serial.printf("\n");
}

static void sendPage(const GzPage &p, bool keep = false);

// Language of the web pages: the chosen one or, until there is one, the first
// language of the browser that the pages have.
static int pageLang() {
  if (langSet) return lang;
  String a = web.header("Accept-Language");
  for (int i = 0; i >= 0 && i < (int)a.length();) {
    while (a[i] == ' ') i++;
    int l = isalpha(a[i + 2]) ? -1 : langOf(a.substring(i, i + 2));
    if (l >= 0) return l;
    i = a.indexOf(',', i);
    if (i >= 0) i++;
  }
  return lang;
}

static String loadToken() {
  Preferences pr;
  pr.begin("fujiatom", false);
  String t = pr.getString("token", "");
  if (t.length() != 32) {
    char b[33];
    for (int i = 0; i < 4; i++) snprintf(b + i * 8, 9, "%08lx", (unsigned long)esp_random());
    t = b;
    pr.putString("token", t);
  }
  pr.end();
  return t;
}

static bool isAuthed() {
  String c = web.header("Cookie");
  return c.indexOf("fa_s=" + webToken) >= 0;
}

// Pages: redirect to the login page when not authenticated
static bool auth() {
  if (isAuthed()) return true;
  web.sendHeader("Location", "/login?r=" + web.uri());
  web.send(302);
  return false;
}

// Language and build of the pages, read by the script that tools/gen_pages.py adds to them
static void langCookie() {
  String v = String("fa_c=") + LANG_CODES[pageLang()] + "." PAGES_BUILD;
  if (web.header("Cookie").indexOf(v) < 0)
    web.sendHeader("Set-Cookie", v + "; Max-Age=31536000; Path=/; SameSite=Lax");
}

// API: answer 401 when not authenticated (the page redirects to login)
static bool authApi() {
  if (isAuthed()) { langCookie(); return true; }
  web.send(401, "text/plain", "E_AUTH");
  return false;
}

// WiFi page: who is on the hotspot has already typed the password
static bool wifiAllowed() {
  if (isAuthed()) return true;
  return webPass == wifi.openPassword() && wifi.fromHotspot(web.client().localIP(), web.client().remoteIP());
}

static bool wifiAuthApi() {
  if (wifiAllowed()) { langCookie(); return true; }
  web.send(401, "text/plain", "E_AUTH");
  return false;
}

static void handleLoginPage() {
  if (isAuthed()) { web.sendHeader("Location", "/"); web.send(302); return; }
  sendPage(LOGIN_PAGE);
}

static void handleLoginPost() {
  String r = web.arg("r");
  if (!r.startsWith("/") || r.startsWith("//")) r = "/";
  if (web.arg("p") == webPass) {
    web.sendHeader("Set-Cookie", "fa_s=" + webToken + "; Max-Age=31536000; Path=/; HttpOnly; SameSite=Lax");
    web.sendHeader("Location", r);
    web.send(302);
    WEBLOG("%s", TR("Accesso web", "Web login"));
  } else {
    delay(1000);   // slow down guessing
    web.sendHeader("Location", "/login?e=1&r=" + r);
    web.send(302);
    WEBLOG("%s", TR("Password web errata", "Wrong web password"));
  }
}

static void handleLogout() {
  web.sendHeader("Set-Cookie", "fa_s=; Max-Age=0; Path=/; HttpOnly; SameSite=Lax");
  web.sendHeader("Location", "/login");
  web.send(302);
}

// ---- Public resources: icons and manifest ----

static void sendIcon(const uint8_t *d, size_t n) {
  web.sendHeader("Cache-Control", "public, max-age=604800");
  web.send_P(200, "image/png", (const char *)d, n);
}

static void handleManifest() {
  String m = String("{\"name\":\"") + ACC_NAME[pageLang()] + "\",\"short_name\":\"" + APP_NAME[pageLang()] + "\","
             "\"start_url\":\"/\",\"display\":\"standalone\","
             "\"background_color\":\"#e6edf1\",\"theme_color\":\"#e6edf1\","
             "\"icons\":[{\"src\":\"/apple-touch-icon.png?v=2\",\"sizes\":\"180x180\",\"type\":\"image/png\"},"
             "{\"src\":\"/icon-512.png?v=2\",\"sizes\":\"512x512\",\"type\":\"image/png\"}]}";
  web.send(200, "application/manifest+json", m);
}

// "keep": the browser opens the page again without asking. When firmware or language
// change, the cookie tells the page to reload itself (see tools/gen_pages.py).
static void sendPage(const GzPage &p, bool keep) {
  langCookie();
  web.sendHeader("Cache-Control", keep ? "private, max-age=31536000" : "no-cache");
  web.sendHeader("ETag", "\"" PAGES_BUILD "\"");
  if (web.header("If-None-Match").indexOf(PAGES_BUILD) >= 0) { web.send(304); return; }
  web.sendHeader("Content-Encoding", "gzip");
  web.send_P(200, "text/html; charset=utf-8", (const char *)p.data, p.len);
}

static void handleControlPage() { if (auth()) sendPage(CONTROL_PAGE, true); }
static void handleUpdatePage()  { if (auth()) sendPage(UPDATE_PAGE); }

static void handleLang() {
  if (!auth()) return;
  saveLang(langOf(web.arg("l")));
  langCookie();
  String r = web.arg("r");
  web.sendHeader("Location", (r.startsWith("/") && !r.startsWith("//")) ? r : "/");
  web.send(302);
}

static void handleState() {
  if (!authApi()) return;
  AcState st;
  if (!readShared(st)) { web.send(503); return; }
  char j[256];
  snprintf(j, sizeof(j),
    "{\"bound\":%s,\"on\":%s,\"mode\":\"%s\",\"temp\":%d,\"room\":%d,\"fan\":\"%s\",\"eco\":%s,\"swing\":%s,\"error\":%d,",
    st.bound ? "true" : "false", st.on ? "true" : "false", keyOf(MODE_KEYS, st.mode), st.temp,
    st.roomTemp, keyOf(FAN_KEYS, st.fan), st.economy ? "true" : "false", st.swing ? "true" : "false", st.error);
  String out = j;
  out += schedJson() + ",\"tz\":\"" + tzStr + "\",";
  out += "\"autodet\":"; out += autoDetect ? "true" : "false";
  out += ",\"diag\":";   out += diagLog ? "true" : "false";
  out += ",\"defpass\":"; out += webPass == WEB_DEFAULT_PASS ? "true" : "false";
  out += ",\"feat\":{";
  for (int i = 0; i < F_COUNT; i++) {
    const Feature &f = features[i];
    if (i) out += ",";
    out += "\""; out += f.key; out += "\":{\"name\":\""; out += f.name[pageLang()];
    out += "\",\"on\":";  out += f.enabled ? "true" : "false";
    out += ",\"det\":";    out += f.detected ? "true" : "false";
    out += ",\"dis\":";    out += f.dismissed ? "true" : "false";
    out += "}";
  }
  out += "}}";
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", out);
}

static void handleSet() {
  if (!authApi()) return;
  if (web.hasArg("power")) {
    bool on = web.arg("power") == "1";
    queueCmd(kOnOffUpdateMask, [&](AcState &s) { s.on = on; });
    WEBLOG("Web: %s", on ? "ON" : "OFF");
  }
  if (web.hasArg("mode")) {
    int m = valOf(MODE_KEYS, web.arg("mode"));
    if (m >= 0) {
      queueCmd(kOnOffUpdateMask | kModeUpdateMask, [&](AcState &s) { s.on = true; s.mode = m; });
      WEBLOG("Web: %s", modeName(m));
    }
  }
  if (web.hasArg("temp")) {
    int t = clampTemp(web.arg("temp").toInt());
    queueCmd(kTempUpdateMask, [&](AcState &s) { s.temp = t; });
  }
  if (web.hasArg("fan")) {
    int f = valOf(FAN_KEYS, web.arg("fan"));
    if (f >= 0) queueCmd(kFanModeUpdateMask, [&](AcState &s) { s.fan = f; });
  }
  if (web.hasArg("eco")) {
    bool e = web.arg("eco") == "1";
    queueCmd(kEconomyModeUpdateMask, [&](AcState &s) { s.economy = e; });
  }
  if (web.hasArg("swing") && featOn(F_SWING)) {
    bool v = web.arg("swing") == "1";
    queueCmd(kSwingModeUpdateMask, [&](AcState &s) { s.swing = v; });
  }
  if (web.hasArg("step") && featOn(F_LOUVER)) {
    queueCmd(kSwingStepUpdateMask, [](AcState &) {});
  }
  web.send(200, "application/json", "{\"ok\":true}");
}

// GET /api/schedule
static void handleScheduleGet() {
  if (!authApi()) return;
  String j = "{\"items\":\"" + schedText() + "\",\"max\":" + SCHED_MAX + ",\"skip\":" +
             (clockValid() ? schedSkipMask(sched, time(nullptr)) : 0) + "," + schedJson() + "}";
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", j);
}

// POST /api/schedule  on=0|1  items=<text, see schedule.h>  skip=<bit mask of weekdays>
static void handleSchedulePost() {
  if (!authApi()) return;
  if (web.hasArg("items") && !schedParse(web.arg("items").c_str(), sched, TEMP_MIN, TEMP_MAX)) {
    web.send(400, "text/plain", "E_ITEMS");
    return;
  }
  if (web.hasArg("skip")) {
    if (!clockValid()) { web.send(409, "text/plain", "E_CLOCK"); return; }
    schedSetSkip(sched, web.arg("skip").toInt() & 127, time(nullptr));
  }
  if (web.hasArg("on")) schedOn = web.arg("on") == "1";
  if (clockValid()) schedLast = time(nullptr);     // an edit never runs events in the past
  saveSchedule();
  WEBLOG("%s: %s (%d)", TR("Programma settimanale", "Weekly schedule"), schedOn ? "ON" : "OFF", sched.n);
  handleScheduleGet();
}

// POST /api/timer  on=<minutes>  off=<minutes>   (0 = cancel, max 1440)
static void handleTimer() {
  if (!authApi()) return;
  OneShot *ts[] = {&tmOn, &tmOff};
  for (OneShot *t : ts) {
    const char *arg = t->turnOn ? "on" : "off";
    if (!web.hasArg(arg)) continue;
    int m = constrain((int)web.arg(arg).toInt(), 0, 1440);
    setOneShot(*t, m);
    WEBLOG("%s: %d min", t->turnOn ? TR("Timer accensione", "On timer") : TR("Timer spegnimento", "Off timer"), m);
  }
  web.send(200, "application/json", "{\"ok\":true}");
}

static void restartSoon() {
  WEBLOG("%s", TR("Riavvio per applicare le impostazioni", "Restarting to apply settings"));
  delay(500);
  ESP.restart();
}

// POST /api/feature  f=<key> & on=0|1   or   f=<key> & dismiss=1
static void handleFeature() {
  if (!authApi()) return;
  int i = featIndex(web.arg("f"));
  if (i < 0) { web.send(400, "text/plain", "E_FEATURE"); return; }
  Feature &f = features[i];
  if (web.hasArg("dismiss")) {
    f.dismissed = true;
    saveFeatures();
    web.send(200, "application/json", "{\"ok\":true,\"restart\":false}");
    return;
  }
  bool on = web.arg("on") == "1";
  bool changed = (on != f.enabled);
  f.enabled = on;
  if (on) f.dismissed = false;
  saveFeatures();
  WEBLOG("%s: %s %s", TR("Funzione", "Feature"), TR(f.name[L_IT], f.name[L_EN]), on ? "ON" : "OFF");
  web.send(200, "application/json", changed ? "{\"ok\":true,\"restart\":true}" : "{\"ok\":true,\"restart\":false}");
  if (changed) restartSoon();
}

// GET /api/pairing
static void handlePairingGet() {
  if (!authApi()) return;
  String j = "{\"paired\":";
  j += isPaired() ? "true" : "false";
  j += ",\"controllers\":"; j += pairedControllers();
  j += ",\"connections\":"; j += hapConnections;
  j += ",\"code\":";
  j += pairCode.isEmpty() ? String("null") : "\"" + pairCode + "\"";
  j += ",\"payload\":";
  String pl = setupPayload();
  j += pl.isEmpty() ? String("null") : "\"" + pl + "\"";
  j += "}";
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", j);
}

// POST /api/pairing  code=<8 digits>   or   unpair=1
static void handlePairingPost() {
  if (!authApi()) return;
  if (web.hasArg("code")) {
    String c = web.arg("code");
    c.replace("-", ""); c.replace(" ", "");
    if (!setPairCode(c)) { web.send(400, "text/plain", "E_CODE"); return; }
  }
  if (web.hasArg("unpair")) {
    WEBLOG("%s", TR("Abbinamento HomeKit rimosso dalla pagina web", "HomeKit pairing removed from the web page"));
    homeSpan.processSerialCommand("U");
  }
  web.send(200, "application/json", "{\"ok\":true}");
}

// GET /api/qr.svg  QR code of the current setup payload
static void handleQr() {
  if (!authApi()) return;
  String pl = setupPayload();
  if (pl.isEmpty()) { web.send(404, "text/plain", "E_CODE"); return; }
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "image/svg+xml", makeQrSvg(pl));
}

// POST /api/settings  autodet=0|1  diag=0|1  reset=1  tz=<POSIX time zone>
static void handleSettings() {
  if (!authApi()) return;
  if (web.hasArg("tz")) {
    String z = web.arg("tz");
    if (!tzAllowed(z)) { web.send(400, "text/plain", "E_TZ"); return; }
    strlcpy(tzStr, z.c_str(), sizeof(tzStr));
    setenv("TZ", tzStr, 1);
    tzset();
    Preferences pr;
    pr.begin("fujiatom", false);
    pr.putString("tz", z);
    pr.end();
    WEBLOG("%s: %s", TR("Fuso orario", "Time zone"), tzStr);
  }
  if (web.hasArg("autodet")) autoDetect = web.arg("autodet") == "1";
  if (web.hasArg("diag"))    diagLog    = web.arg("diag") == "1";
  if (web.hasArg("reset")) {
    for (auto &f : features) { f.detected = false; f.dismissed = false; }
    for (int i = 0; i < F_COUNT; i++) detectFlag[i] = false;
  }
  saveFeatures();
  web.send(200, "application/json", "{\"ok\":true}");
}

// ---- WiFi ----

static String jsonStr(const char *s) {
  String o = "\"";
  for (; *s; s++) {
    if (*s == '"' || *s == '\\') { o += '\\'; o += *s; }
    else if ((uint8_t)*s < 32) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", *s); o += b; }
    else o += *s;
  }
  return o + "\"";
}

// The language is also in the address, because the window that phones open on a
// hotspot may not keep cookies. For the same reason the browser does not keep this page.
static void handleWifiPage() {
  if (!wifiAllowed() && !auth()) return;
  const char *l = LANG_CODES[pageLang()];
  if (web.arg("l") != l) {
    web.sendHeader("Location", String("/wifi?l=") + l);
    web.sendHeader("Cache-Control", "no-store");
    web.send(302);
    return;
  }
  sendPage(WIFI_PAGE);
}

// GET /api/wifi   (use=1: the page has just been opened)
static void handleWifiGet() {
  if (!wifiAuthApi()) return;
  if (web.hasArg("use")) wifi.used();
  static const char *ERR[] = {"", "password", "absent", "other"};
  bool up = wifi.connected();
  String j = "{\"state\":\"";
  j += up ? "connected" : wifi.connecting() ? "connecting" : "off";
  j += "\",\"ssid\":" + jsonStr(up ? WiFi.SSID().c_str() : wifi.trying());
  j += ",\"ip\":\"" + (up ? WiFi.localIP().toString() : String("")) + "\"";
  j += ",\"port\":" + String(WEB_PORT);
  j += ",\"error\":\"" + String(ERR[wifi.error()]) + "\"";
  j += ",\"hotspot\":" + String(wifi.hotspot() ? "true" : "false");
  j += ",\"ap\":" + jsonStr(apName);
  j += ",\"apDefault\":" + String(webPassFitsHotspot() ? "false" : "true");
  j += ",\"scanning\":" + String(wifi.scanning() ? "true" : "false");
  j += ",\"saved\":[";
  for (int i = 0; i < wifi.known.n; i++) { if (i) j += ","; j += jsonStr(wifi.known.item[i].ssid); }
  j += "],\"seen\":[";
  for (int i = 0; i < wifi.nSeen; i++) {
    const WifiSeen &s = wifi.seen[i];
    if (i) j += ",";
    j += "{\"ssid\":" + jsonStr(s.ssid) + ",\"rssi\":" + String(s.rssi) + ",\"lock\":" + (s.locked ? "true" : "false") + "}";
  }
  j += "]}";
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", j);
}

// POST /api/wifi   scan=1   or   remove=<name>   or   ssid=<name>&pwd=<password>
static void handleWifiPost() {
  if (!wifiAuthApi()) return;
  wifi.used();
  if (web.hasArg("scan")) wifi.askScan();
  if (web.hasArg("remove")) {
    String s = web.arg("remove");
    if (wifi.connected() && WiFi.SSID() == s) { web.send(409, "text/plain", "E_INUSE"); return; }
    if (wifi.remove(s.c_str())) {
      saveWifiList();
      if (s == hsWifi.ssid) syncHomeSpanWifi(wifi.known.n ? wifi.known.item[0] : WifiNet{});
      WEBLOG("%s", TR("Rete WiFi rimossa", "WiFi network removed"));
    }
  }
  if (web.hasArg("ssid")) {
    String s = web.arg("ssid"), p = web.arg("pwd");
    if (!wifiValid(s.c_str(), p.c_str())) { web.send(400, "text/plain", "E_WIFI"); return; }
    int i = wifiPut(wifi.known, s.c_str(), p.c_str());
    if (i < 0) { web.send(409, "text/plain", "E_FULL"); return; }
    saveWifiList();
    if (!hsWifi.ssid[0] || s == hsWifi.ssid) syncHomeSpanWifi(wifi.known.item[i]);
    WEBLOG("%s", TR("Rete WiFi salvata", "WiFi network saved"));
    wifi.join(i);
  }
  web.send(200, "application/json", "{\"ok\":true}");
}

// POST /api/password   cur=<current>&new=<new>   Signs out every other device.
static void handlePassword() {
  if (!authApi()) return;
  if (web.arg("cur") != webPass) {
    delay(1000);   // slow down guessing
    WEBLOG("%s", TR("Password web errata", "Wrong web password"));
    web.send(403, "text/plain", "E_CURRENT");
    return;
  }
  String p = web.arg("new");
  if (!passAllowed(p)) { web.send(400, "text/plain", "E_PASS"); return; }
  Preferences pr;
  pr.begin("fujiatom", false);
  bool saved = pr.putString("updpass", p) == p.length();
  if (saved) pr.remove("token");
  pr.end();
  if (!saved) { web.send(500, "text/plain", "E_SAVE"); return; }
  webPass = p;
  webToken = loadToken();
  wifi.setPassword(p.c_str());
  WEBLOG("%s", TR("Password web cambiata", "Web password changed"));
  web.sendHeader("Set-Cookie", "fa_s=" + webToken + "; Max-Age=31536000; Path=/; HttpOnly; SameSite=Lax");
  web.send(200, "application/json", "{\"ok\":true}");
}

// ---- Firmware update ----

static String updError;
static bool   updAuthOk = false;

static void handleUpdateUpload() {
  homeSpan.resetWatchdog();          // an upload can take longer than the watchdog timeout
  HTTPUpload &up = web.upload();
  switch (up.status) {
    case UPLOAD_FILE_START:
      updError = "";
      updAuthOk = isAuthed();
      if (!updAuthOk) { updError = "E_AUTH"; return; }
      if (up.filename.indexOf("factory") >= 0) { updError = "E_FACTORY"; return; }
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) { updError = "E_SPACE"; return; }
      WEBLOG("%s: %s", TR("Aggiornamento avviato", "Update started"), up.filename.c_str());
      break;
    case UPLOAD_FILE_WRITE:
      if (updError.length()) return;
      if (up.totalSize == 0 && up.currentSize > 0 && up.buf[0] != 0xE9) {
        updError = "E_IMAGE";
        Update.abort();
        return;
      }
      if (Update.write(up.buf, up.currentSize) != up.currentSize) {
        updError = String("E_WRITE|") + Update.errorString();
        Update.abort();
      }
      break;
    case UPLOAD_FILE_END:
      if (updError.length()) return;
      if (!Update.end(true)) updError = String("E_END|") + Update.errorString();
      break;
    case UPLOAD_FILE_ABORTED:
      Update.abort();
      updError = "E_ABORT";
      break;
  }
}

static void handleUpdateDone() {
  if (!updAuthOk) { web.send(401, "text/plain", "E_AUTH"); return; }
  if (updError.length()) {
    WEBLOG("%s: %s", TR("Aggiornamento fallito", "Update failed"), updError.c_str());
    web.send(400, "text/plain; charset=utf-8", updError);
    return;
  }
  WEBLOG("%s", TR("Aggiornamento completato, riavvio", "Update complete, restarting"));
  web.send(200, "text/plain; charset=utf-8", "OK");
  delay(500);
  ESP.restart();
}

// Start the web server: when WiFi is connected or the hotspot opens
static void startWeb() {
  if (webStarted) return;
  webToken = loadToken();
  const char *hdrs[] = {"Cookie", "Accept-Language", "If-None-Match"};
  web.collectHeaders(hdrs, 3);
  web.on("/login",     HTTP_GET,  handleLoginPage);
  web.on("/login",     HTTP_POST, handleLoginPost);
  web.on("/logout",    HTTP_GET,  handleLogout);
  web.on("/apple-touch-icon.png", HTTP_GET, []() { sendIcon(ICON_180, ICON_180_LEN); });
  web.on("/icon-512.png",         HTTP_GET, []() { sendIcon(ICON_512, ICON_512_LEN); });
  web.on("/favicon.png",          HTTP_GET, []() { sendIcon(ICON_32,  ICON_32_LEN); });
  web.on("/favicon.ico",          HTTP_GET, []() { sendIcon(ICON_32,  ICON_32_LEN); });
  web.on("/manifest.json",        HTTP_GET, handleManifest);
  web.on("/",          HTTP_GET,  handleControlPage);
  web.on("/api/state", HTTP_GET,  handleState);
  web.on("/api/set",   HTTP_POST, handleSet);
  web.on("/schedule",     HTTP_GET,  []() { if (auth()) sendPage(SCHEDULE_PAGE, true); });
  web.on("/api/schedule", HTTP_GET,  handleScheduleGet);
  web.on("/api/schedule", HTTP_POST, handleSchedulePost);
  web.on("/api/timer",    HTTP_POST, handleTimer);
  web.on("/lang",      HTTP_GET,  handleLang);
  web.on("/update",    HTTP_GET,  handleUpdatePage);
  web.on("/update",    HTTP_POST, handleUpdateDone, handleUpdateUpload);
  web.on("/settings",  HTTP_GET,  []() { if (auth()) sendPage(SETTINGS_PAGE, true); });
  web.on("/wifi",      HTTP_GET,  handleWifiPage);
  web.on("/api/wifi",  HTTP_GET,  handleWifiGet);
  web.on("/api/wifi",  HTTP_POST, handleWifiPost);
  web.on("/api/password", HTTP_POST, handlePassword);
  web.on("/api/feature",  HTTP_POST, handleFeature);
  web.on("/api/settings", HTTP_POST, handleSettings);
  web.on("/api/pairing",  HTTP_GET,  handlePairingGet);
  web.on("/api/pairing",  HTTP_POST, handlePairingPost);
  web.on("/api/qr.svg",   HTTP_GET,  handleQr);
  web.begin();
  webStarted = true;
  WEBLOG("%s %d", TR("Pagine web attive sulla porta", "Web pages active on port"), WEB_PORT);
}

// Called by HomeSpan at every connection
static void onConnect(int count) {
  startWeb();
  int i = wifiFind(wifi.known, WiFi.SSID().c_str());
  if (i >= 0) syncHomeSpanWifi(wifi.known.item[i]);
}

static char serialNo[16];

void setup() {
  Serial.begin(115200);

  mtx = xSemaphoreCreateMutex();
  loadLang();
  loadFeatures();
  loadRestartInfo();
  loadPairCode();
  loadSchedule();
  setenv("TZ", tzStr, 1);
  tzset();

  snprintf(serialNo, sizeof(serialNo), "%08X", (uint32_t)ESP.getEfuseMac());
  snprintf(apName, sizeof(apName), "FujiAtom-%s", serialNo + 4);

  xTaskCreatePinnedToCore(fujiTask, "fuji", 8192, nullptr, 10, nullptr, 0);

#ifdef WIFI_SSID
  homeSpan.setWifiCredentials(WIFI_SSID, WIFI_PASSWORD);
#endif
#ifdef PAIRING_CODE
  homeSpan.setPairingCode(PAIRING_CODE);
#endif

  webPass = loadWebPass();
  loadWifiList();
  homeSpan.setWifiBegin([](const char *, const char *) {})      // WifiManager joins the networks
          .setVerboseWifiReconnect(false)
          .setApFunction(requestHotspot);

  homeSpan.setControlPin(BTN_PIN)
          .setStatusPixel(LED_PIN, 180, 100, 30)
          .setStatusAutoOff(60)
          .setQRID(HK_SETUP_ID)
          .setSketchVersion(FW_VERSION)
          .setLogLevel(1);
  homeSpan.enableWatchdog(30);   // restart if the main loop hangs for 30 s
  homeSpan.enableWebLog(50, "pool.ntp.org", tzStr, "status")
          .setWebLogCallback(webStatus);
  homeSpan.setConnectionCallback(onConnect);
  new SpanUserCommand('P', "<password> - set the web pages password", cmdSetPass);
  new SpanUserCommand('L', "<it|en|es|de|fr> - set the language of HomeKit names and web pages", cmdSetLang);
  new SpanUserCommand('F', "[swing|louver|auto|diag 1|0] - optional features, auto-detection, diagnostic log", cmdFeatures);

  homeSpan.begin(Category::AirConditioners, accName(), "FujiAtom", "Fuji-Atom HK");
  WiFi.setSleep(false);          // answer at once: with power saving every request waits for the radio to wake up

  new SpanAccessory();
    new Service::AccessoryInformation();
      new Characteristic::Identify();
      new Characteristic::Manufacturer(MANUFACTURER);
      new Characteristic::SerialNumber(serialNo);
      new Characteristic::Model("Fuji-Atom Interface");
      new Characteristic::FirmwareRevision(FW_VERSION);

    new FujiThermostat();
    new FujiFan();
    new DrySwitch();
    if (featOn(F_LOUVER)) new LouverStepSwitch();
    new EconomySwitch();

  startWifi();
}

// Persist detections and write diagnostic events (main loop, not bus task)
static void processDetection() {
  static uint32_t last = 0;
  if (millis() - last < 1000) return;
  last = millis();

  bool dirty = false;
  for (int i = 0; i < F_COUNT; i++) {
    if (detectFlag[i]) {
      detectFlag[i] = false;
      Feature &f = features[i];
      if (!f.detected && !f.enabled) {
        f.detected = true;
        dirty = true;
        WEBLOG("%s: %s", TR("Rilevata funzione", "Feature detected"), TR(f.name[L_IT], f.name[L_EN]));
        LOG0("*** Feature detected on the bus: %s (enable it from the web page or with @F %s 1)\n", f.name[L_EN], f.key);
      }
    }
  }
  if (dirty) saveFeatures();

  while (diagTail != diagHead) {
    DiagEvent e;
    portENTER_CRITICAL(&diagMux);
    e = diagQueue[diagTail];
    diagTail = (diagTail + 1) % 8;
    portEXIT_CRITICAL(&diagMux);
    WEBLOG("Diag %02X>%02X: %02X %02X %02X %02X %02X %02X %02X %02X", e.raw[0], e.raw[1] & 0x7F,
           e.raw[0], e.raw[1], e.raw[2], e.raw[3], e.raw[4], e.raw[5], e.raw[6], e.raw[7]);
    LOG0("Diag frame: %02X %02X %02X %02X %02X %02X %02X %02X\n",
         e.raw[0], e.raw[1], e.raw[2], e.raw[3], e.raw[4], e.raw[5], e.raw[6], e.raw[7]);
  }
}

void loop() {
  homeSpan.poll();
  logChanges();
  processDetection();
  scheduleTick();
  healthCheck();
  wifi.tick();
  if (wifi.hotspot()) startWeb();
  if (webStarted) web.handleClient();
}
