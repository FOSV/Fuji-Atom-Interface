#pragma once
// ------------------------------------------------------------------
// HomeKit link (HomeSpan 2.x): services, pairing and the link...() functions
// used by main.cpp. Included by main.cpp after the state and command queue.
// ------------------------------------------------------------------

#define LINK_NAME      "HomeKit"
#define LINK_TCP_PORT  80
#define LINK_MIN_HEAP  15000

static int  linkConnections = 0;       // established TCP connections on LINK_TCP_PORT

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

static String linkPayload() { return setupPayload(); }

static String linkStatus() {
  if (!isPaired()) return TR("NON abbinato", "NOT paired");
  return String(TR("abbinato", "paired")) + " (" + pairedControllers() + " " + TR("dispositivi", "controllers") + ", " +
         linkConnections + " " + TR("connessioni", "connections") + ")";
}

static String linkPairingJson() {
  String j = "{\"kind\":\"homekit\",\"paired\":";
  j += isPaired() ? "true" : "false";
  j += ",\"controllers\":"; j += pairedControllers();
  j += ",\"connections\":"; j += linkConnections;
  j += ",\"code\":";
  j += pairCode.isEmpty() ? String("null") : "\"" + pairCode + "\"";
  j += ",\"payload\":";
  String pl = linkPayload();
  j += pl.isEmpty() ? String("null") : "\"" + pl + "\"";
  j += "}";
  return j;
}

// code=<8 digits>   or   unpair=1
static const char *linkPairingPost() {
  if (web.hasArg("code")) {
    String c = web.arg("code");
    c.replace("-", ""); c.replace(" ", "");
    if (!setPairCode(c)) return "E_CODE";
  }
  if (web.hasArg("unpair")) {
    WEBLOG("%s", TR("Abbinamento HomeKit rimosso dalla pagina web", "HomeKit pairing removed from the web page"));
    homeSpan.processSerialCommand("U");
  }
  return nullptr;
}

static void linkAfterPost()    {}
static void linkLoad()         { loadPairCode(); }
static void linkFeedWatchdog() { homeSpan.resetWatchdog(); }
static void linkTimeKnown()    { homeSpan.assumeTimeAcquired(); }   // the first attempt of HomeSpan may have timed out
static void linkLoop()         { homeSpan.poll(); }
static void linkStoreWifi(const WifiNet &w) { homeSpan.setWifiCredentials(w.ssid, w.pwd); }

// Before the saved networks are read
static void linkPreset() {
#ifdef WIFI_SSID
  homeSpan.setWifiCredentials(WIFI_SSID, WIFI_PASSWORD);
#endif
#ifdef PAIRING_CODE
  homeSpan.setPairingCode(PAIRING_CODE);
#endif
}

static void linkBegin() {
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
  homeSpan.setConnectionCallback(onNetUp);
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
}
