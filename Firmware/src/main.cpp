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
#include <FujiHeatPump.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include "config.h"
#include "web_pages.h"
#include "web_icons.h"

#define FW_VERSION "2.0.0"

// ------------------------------------------------------------------
// Language (it/en) of HomeKit names and web pages, stored in NVS
// ------------------------------------------------------------------

static bool langEn = false;

static void loadLang() {
  Preferences pr;
  pr.begin("fujiatom", true);
  langEn = pr.getString("lang", DEFAULT_LANG) == "en";
  pr.end();
}

static void saveLang(bool en) {
  Preferences pr;
  pr.begin("fujiatom", false);
  pr.putString("lang", en ? "en" : "it");
  pr.end();
  langEn = en;
}

#define TR(it, en) (langEn ? (en) : (it))

static const char *accName() { return TR("Condizionatore", "Air Conditioner"); }
static const char *appName() { return TR("Clima", "A/C"); }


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
// Fuji bus task
// ------------------------------------------------------------------

static void fujiTask(void *) {
  FujiHeatPump hp;
  hp.debugPrint = FUJI_DEBUG;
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
  uint32_t lastSync = 0;

  FujiFan() : Service::Fan() {
    new Characteristic::ConfiguredName(TR("Ventola", "Fan"));
    active = new Characteristic::Active(0);
    speed  = new Characteristic::RotationSpeed(100);
    speed->setRange(0, 100, 20);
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
    new Characteristic::ConfiguredName(TR("Deumidificazione", "Dry"));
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
// Extra rows in the HomeSpan status page (http://IP/status)
// ------------------------------------------------------------------

static void webStatus(String &r) {
  AcState st;
  if (!readShared(st)) return;
  auto row = [&](const char *k, const String &v) {
    r += "<tr><td>"; r += k; r += "</td><td>"; r += v; r += "</td></tr>\n";
  };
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
    if (st.error != prev.error && st.error) WEBLOG("%s: %d", TR("ERRORE unit\u00e0", "UNIT ERROR"), st.error);
  }
  prev = st;
  first = false;
}

// ------------------------------------------------------------------
// Web server on WEB_PORT: controls, API, login, firmware update, language
// ------------------------------------------------------------------

static WebServer web(WEB_PORT);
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

// Serial command:  @P newpassword
static void cmdSetPass(const char *buf) {
  String p = String(buf + 1);
  p.trim();
  if (p.length() < 6) {
    Serial.printf("\n*** Password too short (min 6 characters)\n\n");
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

// Serial command:  @L it  /  @L en
static void cmdSetLang(const char *buf) {
  String l = String(buf + 1);
  l.trim();
  saveLang(l == "en");
  Serial.printf("\n*** Language: %s. Restarting to apply it to HomeKit names...\n\n", langEn ? "English" : "Italiano");
  delay(500);
  ESP.restart();
}

static void sendPage(const char *tpl);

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

// API: answer 401 when not authenticated (the page redirects to login)
static bool authApi() {
  if (isAuthed()) return true;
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
  String m = String("{\"name\":\"") + accName() + "\",\"short_name\":\"" + appName() + "\","
             "\"start_url\":\"/\",\"display\":\"standalone\","
             "\"background_color\":\"#f2f2f7\",\"theme_color\":\"#0a84ff\","
             "\"icons\":[{\"src\":\"/apple-touch-icon.png\",\"sizes\":\"180x180\",\"type\":\"image/png\"},"
             "{\"src\":\"/icon-512.png\",\"sizes\":\"512x512\",\"type\":\"image/png\"}]}";
  web.send(200, "application/manifest+json", m);
}

static void sendPage(const char *tpl) {
  String p = tpl;
  p.replace("%LANG%", langEn ? "en" : "it");
  p.replace("%NAME%", accName());
  p.replace("%APP%", appName());
  p.replace("%VER%", FW_VERSION);
  p.replace("%TMIN%", String(TEMP_MIN));
  p.replace("%TMAX%", String(TEMP_MAX));
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "text/html; charset=utf-8", p);
}

static void handleControlPage() { if (auth()) sendPage(CONTROL_PAGE); }
static void handleUpdatePage()  { if (auth()) sendPage(UPDATE_PAGE); }

static void handleLang() {
  saveLang(web.arg("l") == "en");
  String r = web.arg("r");
  web.sendHeader("Location", (r.startsWith("/") && !r.startsWith("//")) ? r : "/");
  web.send(302);
}

static void handleState() {
  if (!authApi()) return;
  AcState st;
  if (!readShared(st)) { web.send(503); return; }
  char j[200];
  snprintf(j, sizeof(j),
    "{\"bound\":%s,\"on\":%s,\"mode\":\"%s\",\"temp\":%d,\"room\":%d,\"fan\":\"%s\",\"eco\":%s,\"error\":%d}",
    st.bound ? "true" : "false", st.on ? "true" : "false", keyOf(MODE_KEYS, st.mode), st.temp,
    st.roomTemp, keyOf(FAN_KEYS, st.fan), st.economy ? "true" : "false", st.error);
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", j);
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
  web.send(200, "application/json", "{\"ok\":true}");
}

// ---- Firmware update ----

static String updError;
static bool   updAuthOk = false;

static void handleUpdateUpload() {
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

// Start the web server once WiFi is connected
static void onConnect(int count) {
  if (webStarted) return;
  webPass = loadWebPass();
  webToken = loadToken();
  const char *hdrs[] = {"Cookie"};
  web.collectHeaders(hdrs, 1);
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
  web.on("/lang",      HTTP_GET,  handleLang);
  web.on("/update",    HTTP_GET,  handleUpdatePage);
  web.on("/update",    HTTP_POST, handleUpdateDone, handleUpdateUpload);
  web.begin();
  webStarted = true;
  WEBLOG("%s %d", TR("Pagine web attive sulla porta", "Web pages active on port"), WEB_PORT);
}

static char serialNo[16];
static char apName[40];

void setup() {
  Serial.begin(115200);

  mtx = xSemaphoreCreateMutex();
  loadLang();

  snprintf(serialNo, sizeof(serialNo), "%08X", (uint32_t)ESP.getEfuseMac());
  snprintf(apName, sizeof(apName), "FujiAtom-%s", serialNo + 4);

  xTaskCreatePinnedToCore(fujiTask, "fuji", 8192, nullptr, 10, nullptr, 0);

#ifdef WIFI_SSID
  homeSpan.setWifiCredentials(WIFI_SSID, WIFI_PASSWORD);
#endif
#ifdef PAIRING_CODE
  homeSpan.setPairingCode(PAIRING_CODE);
#endif

  homeSpan.setControlPin(BTN_PIN)
          .setStatusPixel(LED_PIN, 180, 100, 30)
          .setStatusAutoOff(60)
          .setApSSID(apName)
          .setQRID("FUJI")
          .setSketchVersion(FW_VERSION)
          .setLogLevel(1);
  homeSpan.enableOTA();
  homeSpan.enableWebLog(50, "pool.ntp.org", TIMEZONE, "status")
          .setWebLogCallback(webStatus);
  homeSpan.setConnectionCallback(onConnect);
  new SpanUserCommand('P', "<password> - set the web pages password", cmdSetPass);
  new SpanUserCommand('L', "<it|en> - set the language of HomeKit names and web pages", cmdSetLang);

  homeSpan.begin(Category::AirConditioners, accName(), "FujiAtom", "Fuji-Atom HK");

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
    new EconomySwitch();
}

void loop() {
  homeSpan.poll();
  logChanges();
  if (webStarted) web.handleClient();
}
