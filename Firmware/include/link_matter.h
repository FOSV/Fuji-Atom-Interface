#pragma once
// ------------------------------------------------------------------
// Matter link: endpoints, pairing and the link...() functions used by main.cpp.
// Included by main.cpp after the state and command queue.
//
// Endpoints
//   1  Thermostat: off, heat, cool, auto, dry, fan only; 16-30 degrees
//   2  Fan: Quiet, Low, Medium, High (25, 50, 75, 100%) and Auto
//   3  Dry switch            optional, off by default (Settings page)
//   4  Economy switch        optional, off by default (Settings page)
//   5  Louver step switch    only with the "louver" feature
// With the type "air conditioner" (Settings page) endpoint 1 is a room air conditioner
// that includes the fan, and there is no endpoint 2.
// The numbers never change, so enabling a switch does not move the others.
//
// - By default thermostat and fan are two devices, not one "room air conditioner": with
//   that type Apple Home sends Cool when Auto is chosen
//   (https://developer.apple.com/forums/thread/851099). It is an option for Alexa,
//   which shows every endpoint as a separate device.
// - Dry and Economy are parts of the same accessory. Apple Home ignores the names of
//   the parts ("Outlet 1") and, once paired, does not see new ones. As devices of a
//   bridge they had their names, but showed up as separate accessories (beta4-beta6).
// - The unit has one setpoint, Matter has two (heating and cooling). They are kept
//   equal, with a dead band of 0.
// - WiFi belongs to WifiManager: Matter starts only when WiFi is connected and the
//   hotspot is closed, and is told not to drive the radio.
// - Two tasks are involved. Commands of the controllers arrive in the Matter task
//   (onAttribute); the state of the unit is written from the main loop (matterSync).
// ------------------------------------------------------------------

#include <esp_matter.h>
#include <esp_matter_core.h>
#include <esp_app_desc.h>
#include <esp_task_wdt.h>
#include <mdns.h>
#include <app/server/Server.h>
#include <crypto/CHIPCryptoPAL.h>
#include <platform/CommissionableDataProvider.h>
#include <platform/DeviceInstanceInfoProvider.h>
#include <platform/ConnectivityManager.h>
#include <setup_payload/ManualSetupPayloadGenerator.h>
#include <setup_payload/QRCodeSetupPayloadGenerator.h>

#define LINK_NAME      "Matter"
#define LINK_TCP_PORT  0               // Matter uses UDP
#define LINK_MIN_HEAP  6000

// Test identity of the Matter project: the apps say that the accessory is not certified
#define MATTER_VENDOR   0xFFF1
#define MATTER_PRODUCT  0x8000
#define MATTER_WINDOW_S 900            // pairing stays open for 15 minutes

namespace mc = chip::app::Clusters;
namespace ma = esp_matter::attribute;

esp_err_t matterStoreInit();           // matter_store.cpp

static int  linkConnections = 0;
static bool matterOn   = false;        // Matter has been started
static bool matterSafe = false;        // not started, after repeated crashes
static bool matterFail = false;        // could not start
static TaskHandle_t mainTask = nullptr;

enum MatterEp : uint16_t { EP_THERMO = 1, EP_FAN, EP_DRY, EP_ECO, EP_LOUVER };
static bool extDry = false, extEco = false;
static bool typeAc = false;            // room air conditioner instead of thermostat and fan
static uint16_t fanEp() { return typeAc ? EP_THERMO : EP_FAN; }

struct ChipLock {
  bool ok;
  ChipLock() : ok(esp_matter::lock::chip_stack_lock(pdMS_TO_TICKS(3000)) == esp_matter::lock::SUCCESS) {}
  ~ChipLock() { if (ok) esp_matter::lock::chip_stack_unlock(); }
};

// ------------------------------------------------------------------
// Pairing code: random and different for every board, kept in the settings
// ------------------------------------------------------------------

static uint32_t setupPin  = 0;
static uint16_t setupDisc = 0;

static void newPairCode() {
  do setupPin = esp_random() % 99999998 + 1; while (!chip::PayloadContents::IsValidSetupPIN(setupPin));
  setupDisc = esp_random() & 0x0FFF;
  Preferences pr;
  pr.begin("fujiatom", false);
  pr.putUInt("m_pin", setupPin);
  pr.putUShort("m_disc", setupDisc);
  pr.end();
}

class PairData : public chip::DeviceLayer::CommissionableDataProvider {
  static constexpr uint32_t ITER = 1000;
  uint8_t  _salt[16];
  uint8_t  _ver[chip::Crypto::kSpake2p_VerifierSerialized_Length];
  uint32_t _pin = 0;                   // code the verifier was computed for

public:
  CHIP_ERROR GetSetupDiscriminator(uint16_t &d) override { d = setupDisc; return CHIP_NO_ERROR; }
  CHIP_ERROR SetSetupDiscriminator(uint16_t) override { return CHIP_ERROR_NOT_IMPLEMENTED; }
  CHIP_ERROR GetSetupPasscode(uint32_t &p) override { p = setupPin; return CHIP_NO_ERROR; }
  CHIP_ERROR SetSetupPasscode(uint32_t) override { return CHIP_ERROR_NOT_IMPLEMENTED; }
  CHIP_ERROR GetSpake2pIterationCount(uint32_t &n) override { n = ITER; return CHIP_NO_ERROR; }

  CHIP_ERROR GetSpake2pSalt(chip::MutableByteSpan &out) override {
    ReturnErrorOnFailure(prepare());
    return chip::CopySpanToMutableSpan(chip::ByteSpan(_salt), out);
  }
  CHIP_ERROR GetSpake2pVerifier(chip::MutableByteSpan &out, size_t &len) override {
    ReturnErrorOnFailure(prepare());
    len = sizeof(_ver);
    return chip::CopySpanToMutableSpan(chip::ByteSpan(_ver), out);
  }

private:
  CHIP_ERROR prepare() {
    if (_pin == setupPin) return CHIP_NO_ERROR;
    esp_fill_random(_salt, sizeof(_salt));
    chip::Crypto::Spake2pVerifier v;
    ReturnErrorOnFailure(v.Generate(ITER, chip::ByteSpan(_salt), setupPin));
    chip::MutableByteSpan s(_ver);
    ReturnErrorOnFailure(v.Serialize(s));
    _pin = setupPin;
    return CHIP_NO_ERROR;
  }
};

// Names shown by the apps
class BoardInfo : public chip::DeviceLayer::DeviceInstanceInfoProvider {
  static CHIP_ERROR put(char *buf, size_t size, const char *s) {
    if (strlen(s) >= size) return CHIP_ERROR_BUFFER_TOO_SMALL;
    strcpy(buf, s);
    return CHIP_NO_ERROR;
  }
  static constexpr CHIP_ERROR none() { return CHIP_DEVICE_ERROR_CONFIG_NOT_FOUND; }

public:
  CHIP_ERROR GetVendorName(char *b, size_t n) override { return put(b, n, MANUFACTURER); }
  CHIP_ERROR GetVendorId(uint16_t &v) override { v = MATTER_VENDOR; return CHIP_NO_ERROR; }
  CHIP_ERROR GetProductName(char *b, size_t n) override { return put(b, n, "Fuji-Atom Interface"); }
  CHIP_ERROR GetProductId(uint16_t &v) override { v = MATTER_PRODUCT; return CHIP_NO_ERROR; }
  CHIP_ERROR GetPartNumber(char *b, size_t n) override { return put(b, n, ""); }
  CHIP_ERROR GetProductURL(char *b, size_t n) override { return put(b, n, "https://github.com/FOSV/Fuji-Atom-Interface"); }
  CHIP_ERROR GetProductLabel(char *b, size_t n) override { return put(b, n, "Fuji-Atom"); }
  CHIP_ERROR GetSerialNumber(char *b, size_t n) override { return put(b, n, serialNo); }
  CHIP_ERROR GetManufacturingDate(uint16_t &, uint8_t &, uint8_t &) override { return none(); }
  CHIP_ERROR GetHardwareVersion(uint16_t &v) override { v = 1; return CHIP_NO_ERROR; }
  CHIP_ERROR GetHardwareVersionString(char *b, size_t n) override { return put(b, n, "1"); }
  CHIP_ERROR GetRotatingDeviceIdUniqueId(chip::MutableByteSpan &) override { return none(); }
};

static PairData  pairData;
static BoardInfo boardInfo;

// The precompiled libraries install their own providers, with the same code on
// every board: the linker sends those calls here (--wrap in platformio.ini).
extern "C" void __real__ZN4chip11DeviceLayer29SetCommissionableDataProviderEPNS0_26CommissionableDataProviderE(chip::DeviceLayer::CommissionableDataProvider *);
extern "C" void __wrap__ZN4chip11DeviceLayer29SetCommissionableDataProviderEPNS0_26CommissionableDataProviderE(chip::DeviceLayer::CommissionableDataProvider *) {
  __real__ZN4chip11DeviceLayer29SetCommissionableDataProviderEPNS0_26CommissionableDataProviderE(&pairData);
}
extern "C" void __real__ZN4chip11DeviceLayer29SetDeviceInstanceInfoProviderEPNS0_26DeviceInstanceInfoProviderE(chip::DeviceLayer::DeviceInstanceInfoProvider *);
extern "C" void __wrap__ZN4chip11DeviceLayer29SetDeviceInstanceInfoProviderEPNS0_26DeviceInstanceInfoProviderE(chip::DeviceLayer::DeviceInstanceInfoProvider *) {
  __real__ZN4chip11DeviceLayer29SetDeviceInstanceInfoProviderEPNS0_26DeviceInstanceInfoProviderE(&boardInfo);
}

#if CONFIG_ENABLE_CHIPOBLE
// The Matter libraries of the AtomS3 also start Bluetooth, used only to give the
// WiFi network to a new device: here the network is already known. It would take
// memory, and with Bluetooth on the WiFi driver stops the Atom if its power saving
// is off. So the calls to the Bluetooth manager of Matter do nothing.
#define BLE_MGR(name) __wrap__ZN4chip11DeviceLayer8Internal14BLEManagerImpl##name
extern "C" CHIP_ERROR BLE_MGR(5_InitEv)(void *) { return CHIP_NO_ERROR; }
extern "C" void       BLE_MGR(9_ShutdownEv)(void *) {}
extern "C" CHIP_ERROR BLE_MGR(22_SetAdvertisingEnabledEb)(void *, bool) { return CHIP_NO_ERROR; }
extern "C" CHIP_ERROR BLE_MGR(19_SetAdvertisingModeENS0_19ConnectivityManager18BLEAdvertisingModeE)(void *, int) { return CHIP_NO_ERROR; }
extern "C" CHIP_ERROR BLE_MGR(14_SetDeviceNameEPKc)(void *, const char *) { return CHIP_NO_ERROR; }
extern "C" void       BLE_MGR(16_OnPlatformEventEPKNS0_15ChipDeviceEventE)(void *, const void *) {}
#undef BLE_MGR
#endif

// Software version of the Basic Information cluster: the one of this firmware
extern "C" const esp_app_desc_t *__real_esp_app_get_description(void);
extern "C" const esp_app_desc_t *__wrap_esp_app_get_description(void) {
  static esp_app_desc_t d;
  if (!d.version[0]) {
    esp_app_desc_t c = *__real_esp_app_get_description();
    strlcpy(c.version, FW_VERSION, sizeof(c.version));
    d = c;
  }
  return &d;
}

static chip::PayloadContents pairPayload() {
  chip::PayloadContents p;
  p.vendorID  = MATTER_VENDOR;
  p.productID = MATTER_PRODUCT;
  p.setUpPINCode = setupPin;
  p.discriminator.SetLongValue(setupDisc);
  p.rendezvousInformation.SetValue(chip::RendezvousInformationFlag::kOnNetwork);
  return p;
}

// Text of the QR code
static String linkPayload() {
  char b[chip::QRCodeBasicSetupPayloadGenerator::kMaxQRCodeBase38RepresentationLength + 1] = {};
  chip::MutableCharSpan s(b);
  if (chip::QRCodeBasicSetupPayloadGenerator(pairPayload()).payloadBase38Representation(s) != CHIP_NO_ERROR) return "";
  return String(b);
}

// 11 digits, to type by hand
static String pairDigits() {
  char b[chip::kManualSetupLongCodeCharLength + 1] = {};
  chip::MutableCharSpan s(b);
  if (chip::ManualSetupPayloadGenerator(pairPayload()).payloadDecimalStringRepresentation(s) != CHIP_NO_ERROR) return "";
  return String(b);
}

// ------------------------------------------------------------------
// Modes and fan speeds
// ------------------------------------------------------------------

static int sysToAcMode(uint8_t m) {
  switch (static_cast<mc::Thermostat::SystemModeEnum>(m)) {
    case mc::Thermostat::SystemModeEnum::kAuto:    return static_cast<int>(FujiMode::AUTO);
    case mc::Thermostat::SystemModeEnum::kCool:    return static_cast<int>(FujiMode::COOL);
    case mc::Thermostat::SystemModeEnum::kHeat:    return static_cast<int>(FujiMode::HEAT);
    case mc::Thermostat::SystemModeEnum::kFanOnly: return static_cast<int>(FujiMode::FAN);
    case mc::Thermostat::SystemModeEnum::kDry:     return static_cast<int>(FujiMode::DRY);
    default:                                       return -1;
  }
}

static uint8_t acToSysMode(const AcState &s) {
  using M = mc::Thermostat::SystemModeEnum;
  if (!s.on) return static_cast<uint8_t>(M::kOff);
  switch (static_cast<FujiMode>(s.mode)) {
    case FujiMode::COOL: return static_cast<uint8_t>(M::kCool);
    case FujiMode::HEAT: return static_cast<uint8_t>(M::kHeat);
    case FujiMode::FAN:  return static_cast<uint8_t>(M::kFanOnly);
    case FujiMode::DRY:  return static_cast<uint8_t>(M::kDry);
    default:             return static_cast<uint8_t>(M::kAuto);
  }
}

// Speed 1-4 of the fan endpoint, 0 = automatic
static uint8_t fanToSpeed(uint8_t f) {
  switch (static_cast<FujiFanMode>(f)) {
    case FujiFanMode::FAN_QUIET:  return 1;
    case FujiFanMode::FAN_LOW:    return 2;
    case FujiFanMode::FAN_MEDIUM: return 3;
    case FujiFanMode::FAN_HIGH:   return 4;
    default:                      return 0;
  }
}

static uint8_t speedToFan(int s) {
  static const FujiFanMode F[] = {FujiFanMode::FAN_AUTO, FujiFanMode::FAN_QUIET, FujiFanMode::FAN_LOW, FujiFanMode::FAN_MEDIUM, FujiFanMode::FAN_HIGH};
  return static_cast<uint8_t>(F[constrain(s, 0, 4)]);
}

static uint8_t speedToFanMode(uint8_t s) {
  using M = mc::FanControl::FanModeEnum;
  static const M F[] = {M::kAuto, M::kLow, M::kLow, M::kMedium, M::kHigh};
  return static_cast<uint8_t>(F[s]);
}

// ------------------------------------------------------------------
// Commands of the controllers (Matter task)
// ------------------------------------------------------------------

static volatile bool    syncNow = false;     // show the real state again at once
static volatile uint8_t sysMode = 0;         // last SystemMode, written or synced
static volatile uint32_t louverSince = 0;

// speed: 0 = automatic, 1-4
static void fanCommand(int speed) {
  AcState st;
  if (!readWanted(st)) return;
  uint8_t f = speedToFan(speed);
  if (st.on) {
    queueCmd(kFanModeUpdateMask, [&](AcState &s) { s.fan = f; });
  } else {                                   // unit off: the fan starts in Fan only mode
    queueCmd(kOnOffUpdateMask | kModeUpdateMask | kFanModeUpdateMask, [&](AcState &s) {
      s.on = true;
      s.mode = static_cast<uint8_t>(FujiMode::FAN);
      s.fan = f;
    });
    WEBLOG("Matter: %s ON", TR("Solo ventola", "Fan only"));
  }
}

// The fan alone can be turned off only in Fan only mode: otherwise the unit is
// heating or cooling and the command is ignored.
static void fanOff() {
  AcState st;
  if (readWanted(st) && st.on && st.mode == static_cast<uint8_t>(FujiMode::FAN)) {
    queueCmd(kOnOffUpdateMask, [](AcState &s) { s.on = false; });
    WEBLOG("Matter: %s OFF", TR("Solo ventola", "Fan only"));
  } else {
    syncNow = true;
  }
}

static bool isSetpoint(uint32_t attr) {
  using namespace mc::Thermostat::Attributes;
  return attr == OccupiedHeatingSetpoint::Id || attr == OccupiedCoolingSetpoint::Id;
}
static bool setpointInRange(int16_t v) { return v >= TEMP_MIN * 100 && v <= TEMP_MAX * 100; }

// The unit has a single setpoint, so the heating and the cooling one are always equal.
// The thermostat server refuses a heating setpoint above the cooling one, that is, half
// of the changes: here the other setpoint is moved first, as Matter 1.4.1 asks.
static bool shifting = false;                // the other setpoint is being moved (Matter task)
using AttrStatus = chip::Protocols::InteractionModel::Status;
extern "C" AttrStatus __real__Z56MatterThermostatClusterServerPreAttributeChangedCallbackRKN4chip3app21ConcreteAttributePathEhtPh(
    const chip::app::ConcreteAttributePath &, EmberAfAttributeType, uint16_t, uint8_t *);
extern "C" AttrStatus __wrap__Z56MatterThermostatClusterServerPreAttributeChangedCallbackRKN4chip3app21ConcreteAttributePathEhtPh(
    const chip::app::ConcreteAttributePath &path, EmberAfAttributeType type, uint16_t size, uint8_t *value) {
  using namespace mc::Thermostat::Attributes;
  // Dry is in the specification, but this version of the server refuses it
  if (path.mAttributeId == SystemMode::Id && *value == static_cast<uint8_t>(mc::Thermostat::SystemModeEnum::kDry)) return AttrStatus::Success;
  if (!isSetpoint(path.mAttributeId))
    return __real__Z56MatterThermostatClusterServerPreAttributeChangedCallbackRKN4chip3app21ConcreteAttributePathEhtPh(path, type, size, value);
  int16_t t;
  memcpy(&t, value, sizeof(t));
  if (!setpointInRange(t)) return AttrStatus::ConstraintError;
  if (shifting) return AttrStatus::Success;
  bool heat = path.mAttributeId == OccupiedHeatingSetpoint::Id;
  uint32_t other = heat ? OccupiedCoolingSetpoint::Id : OccupiedHeatingSetpoint::Id;
  esp_matter_attr_val_t o = esp_matter_invalid(nullptr);
  esp_matter::attribute_t *a = ma::get(EP_THERMO, mc::Thermostat::Id, other);
  if (a && ma::get_val(a, &o) == ESP_OK && (heat ? o.val.i16 < t : o.val.i16 > t)) {
    esp_matter_attr_val_t v = esp_matter_int16(t);
    shifting = true;
    ma::update(EP_THERMO, mc::Thermostat::Id, other, &v);
    shifting = false;
  }
  return AttrStatus::Success;
}

static esp_err_t thermoCommand(uint32_t attr, const esp_matter_attr_val_t &v) {
  using namespace mc::Thermostat::Attributes;
  if (attr == SystemMode::Id) {
    uint8_t m = v.val.u8;
    if (m == static_cast<uint8_t>(mc::Thermostat::SystemModeEnum::kOff)) {
      queueCmd(kOnOffUpdateMask, [](AcState &s) { s.on = false; });
      WEBLOG("Matter: OFF");
    } else {
      int ac = sysToAcMode(m);
      if (ac < 0) return ESP_ERR_NOT_SUPPORTED;
      queueCmd(kOnOffUpdateMask | kModeUpdateMask, [&](AcState &s) { s.on = true; s.mode = ac; });
      WEBLOG("Matter: mode %u", m);
    }
    sysMode = m;
  } else if (isSetpoint(attr)) {
    if (shifting || !setpointInRange(v.val.i16)) return ESP_OK;
    // in Heat and Cool only the setpoint of that mode counts
    bool heat = attr == OccupiedHeatingSetpoint::Id;
    uint8_t other = static_cast<uint8_t>(heat ? mc::Thermostat::SystemModeEnum::kCool : mc::Thermostat::SystemModeEnum::kHeat);
    if (sysMode == other) return ESP_OK;
    int t = clampTemp((v.val.i16 + 50) / 100);
    queueCmd(kTempUpdateMask, [&](AcState &s) { s.temp = t; });
  }
  return ESP_OK;
}

static esp_err_t fanEpCommand(uint32_t attr, const esp_matter_attr_val_t &v) {
  using namespace mc::FanControl::Attributes;
  using M = mc::FanControl::FanModeEnum;
  uint8_t n = v.val.u8;
  if (attr == FanMode::Id) {
    switch (static_cast<M>(n)) {
      case M::kOff:    fanOff(); break;
      case M::kLow:    fanCommand(2); break;
      case M::kMedium: fanCommand(3); break;
      case M::kOn:
      case M::kHigh:   fanCommand(4); break;
      default:         fanCommand(0); break;      // Auto, Smart
    }
  } else if (attr == PercentSetting::Id && n <= 100) {   // 255 = null, with Auto
    if (n) fanCommand((n + 24) / 25); else fanOff();
  } else if (attr == SpeedSetting::Id && n <= 4) {
    if (n) fanCommand(n); else fanOff();
  } else if (attr == RockSetting::Id) {
    bool sw = n != 0;
    queueCmd(kSwingModeUpdateMask, [&](AcState &s) { s.swing = sw; });
  }
  return ESP_OK;
}

static void switchCommand(uint16_t ep, bool on) {
  const uint8_t DRY = static_cast<uint8_t>(FujiMode::DRY);
  AcState st;
  if (ep == EP_ECO) {
    queueCmd(kEconomyModeUpdateMask, [&](AcState &s) { s.economy = on; });
  } else if (ep == EP_LOUVER) {
    if (!on) return;
    queueCmd(kSwingStepUpdateMask, [](AcState &) {});
    louverSince = millis() | 1;
  } else if (on) {
    queueCmd(kOnOffUpdateMask | kModeUpdateMask, [&](AcState &s) { s.on = true; s.mode = DRY; });
  } else if (readWanted(st) && st.on && st.mode == DRY) {
    queueCmd(kOnOffUpdateMask, [](AcState &s) { s.on = false; });
  }
}

static esp_err_t onAttribute(ma::callback_type_t type, uint16_t ep, uint32_t cluster, uint32_t attr, esp_matter_attr_val_t *v, void *) {
  if (type != ma::PRE_UPDATE || !matterOn) return ESP_OK;
  if (xTaskGetCurrentTaskHandle() == mainTask) return ESP_OK;      // written by matterSync
  if (ep == EP_THERMO && cluster == mc::Thermostat::Id) return thermoCommand(attr, *v);
  if (ep == EP_THERMO && cluster == mc::OnOff::Id && attr == mc::OnOff::Attributes::OnOff::Id) {     // air conditioner
    bool on = v->val.b;
    queueCmd(kOnOffUpdateMask, [&](AcState &s) { s.on = on; });
    WEBLOG("Matter: %s", on ? "ON" : "OFF");
    return ESP_OK;
  }
  if (ep == fanEp() && cluster == mc::FanControl::Id) return fanEpCommand(attr, *v);
  if (ep >= EP_DRY && ep <= EP_LOUVER && cluster == mc::OnOff::Id && attr == mc::OnOff::Attributes::OnOff::Id) switchCommand(ep, v->val.b);
  return ESP_OK;
}

static esp_err_t onIdentify(esp_matter::identification::callback_type_t, uint16_t, uint8_t, uint8_t, void *) { return ESP_OK; }

// ------------------------------------------------------------------
// State of the unit to the controllers (main loop)
// ------------------------------------------------------------------

static void put(uint16_t ep, uint32_t cluster, uint32_t attr, esp_matter_attr_val_t v) {
  esp_matter_attr_val_t now = esp_matter_invalid(nullptr);
  esp_matter::attribute_t *a = ma::get(ep, cluster, attr);
  if (!a || ma::get_val(a, &now) != ESP_OK) return;
  bool wide = v.type == ESP_MATTER_VAL_TYPE_INT16 || v.type == ESP_MATTER_VAL_TYPE_NULLABLE_INT16 || v.type == ESP_MATTER_VAL_TYPE_BITMAP16;
  if (wide ? now.val.u16 == v.val.u16 : now.val.u8 == v.val.u8) return;
  ma::update(ep, cluster, attr, &v);
}

static void matterSync() {
  static uint32_t last = 0;
  if (louverSince && millis() - louverSince > 1000) {
    louverSince = 0;
    put(EP_LOUVER, mc::OnOff::Id, mc::OnOff::Attributes::OnOff::Id, esp_matter_bool(false));
  }
  if (!syncNow && (millis() - last < 500 || inHoldoff())) return;
  last = millis();
  syncNow = false;
  AcState st;
  if (!readWanted(st) || !st.bound) return;

  {
    using namespace mc::Thermostat::Attributes;
    const uint32_t C = mc::Thermostat::Id;
    int16_t t = clampTemp(st.temp) * 100;
    uint8_t m = acToSysMode(st);
    sysMode = m;
    put(EP_THERMO, C, SystemMode::Id, esp_matter_enum8(m));
    put(EP_THERMO, C, LocalTemperature::Id, esp_matter_nullable_int16(st.roomTemp * 100 + (st.half ? 50 : 0)));
    put(EP_THERMO, C, OccupiedHeatingSetpoint::Id, esp_matter_int16(t));
    put(EP_THERMO, C, OccupiedCoolingSetpoint::Id, esp_matter_int16(t));
    uint16_t run = 0;                              // bits: 0 heating, 1 cooling, 2 fan
    if (st.on) {
      run = 4;
      FujiMode fm = static_cast<FujiMode>(st.mode);
      if (fm == FujiMode::HEAT || (fm == FujiMode::AUTO && st.roomTemp < st.temp)) run |= 1;
      else if (fm != FujiMode::FAN) run |= 2;
    }
    put(EP_THERMO, C, ThermostatRunningState::Id, esp_matter_bitmap16(run));
    if (typeAc) put(EP_THERMO, mc::OnOff::Id, mc::OnOff::Attributes::OnOff::Id, esp_matter_bool(st.on));
  }
  {
    using namespace mc::FanControl::Attributes;
    const uint32_t C = mc::FanControl::Id;
    uint8_t s = fanToSpeed(st.fan);
    bool autoFan = st.on && !s;
    if (!st.on) s = 0;
    put(fanEp(), C, FanMode::Id, esp_matter_enum8(st.on ? speedToFanMode(s) : 0));
    put(fanEp(), C, PercentSetting::Id, autoFan ? esp_matter_nullable_uint8(nullable<uint8_t>()) : esp_matter_nullable_uint8(s * 25));
    put(fanEp(), C, SpeedSetting::Id, autoFan ? esp_matter_nullable_uint8(nullable<uint8_t>()) : esp_matter_nullable_uint8(s));
    uint8_t cur = autoFan ? 2 : s;                 // the bus does not tell the real speed in Auto
    put(fanEp(), C, PercentCurrent::Id, esp_matter_uint8(cur * 25));
    put(fanEp(), C, SpeedCurrent::Id, esp_matter_uint8(cur));
    if (featOn(F_SWING)) put(fanEp(), C, RockSetting::Id, esp_matter_bitmap8(st.swing ? 2 : 0));
  }
  if (extDry) put(EP_DRY, mc::OnOff::Id, mc::OnOff::Attributes::OnOff::Id, esp_matter_bool(st.on && st.mode == static_cast<uint8_t>(FujiMode::DRY)));
  if (extEco) put(EP_ECO, mc::OnOff::Id, mc::OnOff::Attributes::OnOff::Id, esp_matter_bool(st.economy));
}

// ------------------------------------------------------------------
// Start
// ------------------------------------------------------------------

static bool createEndpoints() {
  using namespace esp_matter;
  node::config_t nc;
  node_t *node = node::create(&nc, onAttribute, onIdentify);
  if (!node) return false;

  {
    namespace tf = cluster::thermostat;
    cluster::thermostat::config_t t;
    t.system_mode = 0;
    t.control_sequence_of_operation = 4;                     // cooling and heating
    t.heating.occupied_heating_setpoint = 2200;
    t.cooling.occupied_cooling_setpoint = 2200;
    endpoint_t *ep;
    if (typeAc) {
      endpoint::room_air_conditioner::config_t c;
      c.thermostat = t;
      ep = endpoint::room_air_conditioner::create(node, &c, ENDPOINT_FLAG_NONE, nullptr);
    } else {
      endpoint::thermostat::config_t c;
      c.thermostat = t;
      ep = endpoint::thermostat::create(node, &c, ENDPOINT_FLAG_NONE, nullptr);
    }
    if (!ep || endpoint::get_id(ep) != EP_THERMO) return false;
    cluster_t *cl = cluster::get(ep, mc::Thermostat::Id);
    tf::feature::heating::add(cl, &t.heating);
    tf::feature::cooling::add(cl, &t.cooling);
    t.auto_mode.min_setpoint_dead_band = 0;
    tf::feature::auto_mode::add(cl, &t.auto_mode);
    const int16_t lo = TEMP_MIN * 100, hi = TEMP_MAX * 100;
    tf::attribute::create_abs_min_heat_setpoint_limit(cl, lo);
    tf::attribute::create_abs_max_heat_setpoint_limit(cl, hi);
    tf::attribute::create_abs_min_cool_setpoint_limit(cl, lo);
    tf::attribute::create_abs_max_cool_setpoint_limit(cl, hi);
    tf::attribute::create_min_heat_setpoint_limit(cl, lo);
    tf::attribute::create_max_heat_setpoint_limit(cl, hi);
    tf::attribute::create_min_cool_setpoint_limit(cl, lo);
    tf::attribute::create_max_cool_setpoint_limit(cl, hi);
    tf::attribute::create_thermostat_running_state(cl, 0);
  }
  {
    namespace ff = cluster::fan_control::feature;
    endpoint::fan::config_t c;
    c.fan_control.fan_mode_sequence = 2;                     // off, low, medium, high, auto
    endpoint_t *ep = endpoint::fan::create(node, &c, ENDPOINT_FLAG_DESTROYABLE, nullptr);
    if (!ep || endpoint::get_id(ep) != EP_FAN) return false;
    if (typeAc) {                                            // the fan goes with the thermostat
      endpoint::destroy(node, ep);                           // its number stays reserved
      ep = endpoint::get(node, EP_THERMO);
      if (!cluster::fan_control::create(ep, &c.fan_control, CLUSTER_FLAG_SERVER)) return false;
    }
    cluster_t *cl = cluster::get(ep, mc::FanControl::Id);
    ff::multi_speed::config_t ms;
    ms.speed_max = 4;
    ff::multi_speed::add(cl, &ms);
    ff::fan_auto::add(cl);
    if (featOn(F_SWING)) {
      ff::rocking::config_t rk;
      rk.rock_support = 2;                                   // up and down
      ff::rocking::add(cl, &rk);
    }
  }
  const bool want[] = {extDry, extEco, featOn(F_LOUVER)};
  for (int i = 0; i < 3; i++) {
    endpoint::on_off_plugin_unit::config_t c;
    endpoint_t *ep = endpoint::on_off_plugin_unit::create(node, &c, ENDPOINT_FLAG_DESTROYABLE, nullptr);
    if (!ep || endpoint::get_id(ep) != EP_DRY + i) return false;
    if (!want[i]) endpoint::destroy(node, ep);               // its number stays reserved
  }
  return true;
}

static void onMatterEvent(const ChipDeviceEvent *e, intptr_t) {
  using namespace chip::DeviceLayer;
  switch (e->Type) {
    case DeviceEventType::kCommissioningComplete:    WEBLOG("Matter: %s", TR("abbinamento completato", "pairing completed")); break;
    case DeviceEventType::kFailSafeTimerExpired:     WEBLOG("Matter: %s", TR("abbinamento non riuscito, tempo scaduto", "pairing failed, timed out")); break;
    case DeviceEventType::kFabricRemoved:            WEBLOG("Matter: %s", TR("un sistema \u00e8 stato rimosso", "a system was removed")); break;
    default: break;
  }
}

static void startMatter() {
  uint32_t before = ESP.getFreeHeap();
  esp_err_t e = matterStoreInit();
  if (e == ESP_OK) e = createEndpoints() ? esp_matter::start(onMatterEvent) : ESP_FAIL;
  if (e != ESP_OK) {
    matterFail = true;
    WEBLOG("Matter: %s (%s)", TR("avvio non riuscito", "could not start"), esp_err_to_name(e));
    return;
  }
  {
    ChipLock lock;                          // the radio belongs to WifiManager
    chip::DeviceLayer::ConnectivityMgr().SetWiFiStationMode(chip::DeviceLayer::ConnectivityManager::kWiFiStationMode_ApplicationControlled);
  }
  WiFi.setSleep(false);                     // again, in case Matter turned the power saving on
  matterOn = true;
  WEBLOG("Matter: %s (%lu KB > %lu KB)", TR("avviato, memoria libera", "started, free memory"),
         (unsigned long)before / 1024, (unsigned long)ESP.getFreeHeap() / 1024);
}

// ------------------------------------------------------------------
// Pairing: status and window, read by the web page
// ------------------------------------------------------------------

static int      fabrics = 0;
static bool     windowOpen = false;
static uint32_t windowSince = 0;

static bool openWindow() {
  ChipLock lock;
  if (!lock.ok) return false;
  auto &w = chip::Server::GetInstance().GetCommissioningWindowManager();
  if (w.IsCommissioningWindowOpen()) w.CloseCommissioningWindow();
  bool ok = w.OpenBasicCommissioningWindow(chip::System::Clock::Seconds32(MATTER_WINDOW_S), chip::CommissioningWindowAdvertisement::kDnssdOnly) == CHIP_NO_ERROR;
  windowOpen = ok;
  windowSince = millis();
  return ok;
}

static void closeWindow() {
  ChipLock lock;
  if (lock.ok) chip::Server::GetInstance().GetCommissioningWindowManager().CloseCommissioningWindow();
  windowOpen = false;
}

// While nobody is paired the window is always open
static void pairingTick() {
  static uint32_t last = 0;
  if (millis() - last < 2000) return;
  last = millis();
  bool open;
  {
    ChipLock lock;
    if (!lock.ok) return;
    auto &s = chip::Server::GetInstance();
    fabrics = s.GetFabricTable().FabricCount();
    open = s.GetCommissioningWindowManager().IsCommissioningWindowOpen();
    if (!fabrics && s.GetFailSafeContext().IsFailSafeArmed()) open = true;     // pairing in progress
  }
  if (open && !windowOpen) windowSince = millis();
  windowOpen = open;
  if (!open && !fabrics) openWindow();
}

static const char *vendorName(uint16_t v) {
  switch (v) {
    case 0x1349: return "Apple Home";
    case 0x1384: return "Apple Keychain";
    case 0x6006: return "Google Home";
    case 0x1217: return "Amazon Alexa";
    case 0x10E1: return "SmartThings";
    case 0x134B: return "Home Assistant";
    default:     return nullptr;
  }
}

static String linkStatus() {
  if (matterSafe) return TR("NON avviato dopo errori ripetuti", "NOT started after repeated errors");
  if (matterFail) return TR("avvio non riuscito", "could not start");
  if (!matterOn)  return TR("in attesa del WiFi", "waiting for WiFi");
  if (!fabrics)   return TR("NON abbinato", "NOT paired");
  return String(TR("abbinato", "paired")) + " (" + fabrics + ")";
}

static String linkPairingJson() {
  String j = "{\"kind\":\"matter\",\"state\":\"";
  j += matterSafe ? "safe" : matterFail ? "fail" : matterOn ? "on" : "wait";
  j += "\",\"systems\":[";
  int n = 0;
  if (matterOn) {
    ChipLock lock;
    if (lock.ok) {
      for (const auto &f : chip::Server::GetInstance().GetFabricTable()) {
        if (n++) j += ",";
        const char *name = vendorName(f.GetVendorId());
        char b[24];
        snprintf(b, sizeof(b), "0x%04X", f.GetVendorId());
        j += "\""; j += name ? name : b; j += "\"";
      }
      fabrics = n;
    }
  }
  j += "],\"paired\":"; j += n ? "true" : "false";
  j += ",\"window\":";
  j += windowOpen ? max(1, MATTER_WINDOW_S - (int)((millis() - windowSince) / 1000)) : 0;
  j += ",\"code\":\"" + pairDigits() + "\",\"payload\":\"" + linkPayload() + "\"";
  j += ",\"dry\":"; j += extDry ? "true" : "false";
  j += ",\"type\":\""; j += typeAc ? "ac" : "thermostat"; j += "\"";
  j += ",\"eco\":"; j += extEco ? "true" : "false";
  j += "}";
  return j;
}

static bool restartAfterPost = false, eraseAfterPost = false;

// open=0|1  close or open pairing, also to add one more system
// newcode=1 change the pairing code
// unpair=1  remove every system (restarts)
// dry=0|1   eco=0|1   optional switches (restarts)
// type=thermostat|ac   how the unit is shown to the apps (restarts)
// retry=1   start Matter again after repeated errors (restarts)
static const char *linkPairingPost() {
  if (web.hasArg("newcode")) {
    newPairCode();
    WEBLOG("%s", TR("Codice di abbinamento cambiato", "Pairing code changed"));
    if (matterOn && windowOpen && !openWindow()) return "E_WINDOW";
  }
  if (web.hasArg("open")) {
    if (!matterOn) return "E_WINDOW";
    if (web.arg("open") == "1") { if (!openWindow()) return "E_WINDOW"; }
    else closeWindow();
  }
  for (const char *k : {"dry", "eco"}) {
    if (!web.hasArg(k)) continue;
    Preferences pr;
    pr.begin("fujiatom", false);
    pr.putBool(k[0] == 'd' ? "m_dry" : "m_eco", web.arg(k) == "1");
    pr.end();
    restartAfterPost = true;
  }
  if (web.hasArg("type")) {
    bool ac = web.arg("type") == "ac";
    if (!ac && web.arg("type") != "thermostat") return "E_TYPE";
    Preferences pr;
    pr.begin("fujiatom", false);
    pr.putBool("m_ac", ac);
    pr.end();
    restartAfterPost = true;
  }
  if (web.hasArg("retry")) restartAfterPost = true;
  if (web.hasArg("unpair")) {
    if (!matterOn) return "E_WINDOW";
    WEBLOG("%s", TR("Abbinamenti Matter rimossi dalla pagina web", "Matter pairings removed from the web page"));
    eraseAfterPost = true;
  }
  return nullptr;
}

// Erases the Matter data only: WiFi and settings stay
static void unpairAll() {
  delay(300);
  esp_matter::factory_reset();              // restarts the Atom
}

static void linkAfterPost() {
  if (eraseAfterPost) { eraseAfterPost = false; unpairAll(); }
  else if (restartAfterPost) { delay(500); ESP.restart(); }
}

// ------------------------------------------------------------------
// Repeated crashes: after three in a row, each within three minutes from the
// start, Matter is not started. The web pages keep working, so another
// firmware can be installed without reaching the Atom.
// ------------------------------------------------------------------

static RTC_NOINIT_ATTR uint32_t crashMagic, crashCount;
#define CRASH_MAGIC 0xF0A7A70Eu

static void crashCheck() {
  esp_reset_reason_t r = esp_reset_reason();
  if (crashMagic != CRASH_MAGIC) { crashMagic = CRASH_MAGIC; crashCount = 0; }
  if (r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT) crashCount++;
  else crashCount = 0;
  matterSafe = crashCount >= 3;
}

// ------------------------------------------------------------------
// LED and button
//   blue, blinking     hotspot open
//   red, blinking      no WiFi
//   green, 2 blinks    connected, no system paired
//   green, steady      all right; it turns off after 1 minute
//   yellow, blinking   Matter not started, see the status page
// Hold the button 5 s (blue): restart with the hotspot. 15 s (red): remove the
// Matter pairings. It acts when the button is released.
// ------------------------------------------------------------------

static void led(uint8_t r, uint8_t g, uint8_t b) {
  static uint32_t now = 1;
  uint32_t v = (uint32_t)r << 16 | g << 8 | b;
  if (v == now) return;
  now = v;
  rgbLedWrite(LED_PIN, r, g, b);
}

static void ledAndButton() {
  static uint32_t last = 0, downAt = 0, okSince = 0;
  static uint8_t  up = 0;
  if (millis() - last < 20) return;
  last = millis();

  if (digitalRead(BTN_PIN) == LOW) {
    up = 0;
    if (!downAt) downAt = millis() | 1;
  } else if (downAt && ++up >= 3) {               // released, not a spike
    uint32_t held = millis() - downAt;
    downAt = 0;
    if (held > 15000 && matterOn) unpairAll();
    else if (held > 5000) requestHotspot();
  }
  if (downAt && millis() - downAt > 5000) {
    if (millis() - downAt > 15000) led(40, 0, 0); else led(0, 0, 40);
    return;
  }

  uint32_t p = millis() % 3000;
  bool allRight = matterOn && fabrics && netReady();
  if (!allRight) okSince = 0; else if (!okSince) okSince = millis() | 1;
  if (WiFi.getMode() & WIFI_MODE_AP)            led(0, 0, p % 500 < 250 ? 40 : 0);
  else if (!wifiUp())                           led(p % 1000 < 500 ? 40 : 0, 0, 0);
  else if (matterSafe || matterFail)            { uint8_t v = p % 1000 < 500 ? 30 : 0; led(v, v, 0); }
  else if (!allRight)                           led(0, p < 150 || (p > 300 && p < 450) ? 40 : 0, 0);
  else                                          led(0, millis() - okSince < 60000 ? 30 : 0, 0);
}

// ------------------------------------------------------------------
// Serial commands
// ------------------------------------------------------------------

static void serialCommands() {
  static char buf[90];
  static size_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') { if (n < sizeof(buf) - 1) buf[n++] = c; continue; }
    if (!n) continue;
    buf[n] = 0;
    n = 0;
    if (buf[0] == '@') {
      switch (buf[1]) {
        case 'P': cmdSetPass(buf + 1); break;
        case 'L': cmdSetLang(buf + 1); break;
        case 'F': cmdFeatures(buf + 1); break;
      }
    } else if (!strcmp(buf, "A")) {
      requestHotspot();
    } else if (!strcmp(buf, "R")) {
      ESP.restart();
    } else if (!strcmp(buf, "U") && matterOn) {
      unpairAll();
    } else if (!strcmp(buf, "s")) {
      Serial.printf("Matter: %s\nPairing code: %s\nQR code: %s\nIP: %s\nFree memory: %lu (min %lu)\n", linkStatus().c_str(), pairDigits().c_str(),
                    linkPayload().c_str(), WiFi.localIP().toString().c_str(), (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMinFreeHeap());
    } else {
      Serial.println("s status   A restart with the hotspot   U remove the Matter pairings   R restart\n"
                     "@P <password>   @L it|en|es|de|fr   @F [swing|louver|auto|diag 1|0]");
    }
  }
}

// ------------------------------------------------------------------
// Functions called by main.cpp
// ------------------------------------------------------------------

static String boardId();

// Lets Home Assistant find the board. Matter shares the same mDNS responder.
static void announce() {
  static uint32_t last = 0;
  if (millis() - last < 5000 || !netReady() || !(matterOn || matterSafe || matterFail)) return;
  last = millis();
  if (mdns_service_exists("_fujiatom", "_tcp", nullptr)) return;
  if (!matterOn) {
    mdns_init();
    mdns_hostname_set(serialNo);
  }
  String id = boardId();
  mdns_txt_item_t txt[] = {{"id", id.c_str()}, {"fw", FW_VERSION}};
  mdns_service_add((String("Fuji-Atom ") + (serialNo + 4)).c_str(), "_fujiatom", "_tcp", WEB_PORT, txt, 2);
}

static void linkLoad() {
  crashCheck();
  Preferences pr;
  pr.begin("fujiatom", true);
  setupPin  = pr.getUInt("m_pin", 0);
  setupDisc = pr.getUShort("m_disc", 0);
  extDry    = pr.getBool("m_dry", false);
  extEco    = pr.getBool("m_eco", false);
  typeAc    = pr.getBool("m_ac", false);
  pr.end();
}

static void linkFeedWatchdog() { esp_task_wdt_reset(); }
static void linkTimeKnown()    {}

// Copy of the network in use where the HomeKit firmware (up to v2.3) looks for it, for who goes back to it
static void linkStoreWifi(const WifiNet &w) {
  Preferences pr;
  pr.begin("WIFI", false);
  pr.putBytes("WIFIDATA", &w, sizeof(w));
  pr.end();
}

// Before the saved networks are read
static void linkPreset() {
#ifdef WIFI_SSID
  WifiNet w = {};
  strlcpy(w.ssid, WIFI_SSID, sizeof(w.ssid));
  strlcpy(w.pwd, WIFI_PASSWORD, sizeof(w.pwd));
  linkStoreWifi(w);
#endif
}

static void linkBegin() {
  mainTask = xTaskGetCurrentTaskHandle();
  pinMode(BTN_PIN, INPUT);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.mode(WIFI_STA);
  WiFi.enableIPv6();
  WiFi.setSleep(false);                     // answer at once, without waiting for the radio to wake up
  if (!setupPin) newPairCode();             // after the radio is on: better random numbers
  configTzTime(tzStr, "pool.ntp.org");

  // restart if the main loop hangs for 30 s
  esp_task_wdt_config_t c = {30000, 0, true};
  for (int i = 0; i < CONFIG_FREERTOS_NUMBER_OF_CORES; i++)
    c.idle_core_mask |= (esp_task_wdt_status(xTaskGetIdleTaskHandleForCore(i)) == ESP_OK) << i;
  esp_task_wdt_reconfigure(&c);
  esp_task_wdt_add(nullptr);
  if (matterSafe) WEBLOG("Matter: %s", linkStatus().c_str());
}

static void linkLoop() {
  static bool wasUp = false;
  esp_task_wdt_reset();
  delay(1);
  if (crashCount && !matterSafe && millis() > 180000) crashCount = 0;

  bool up = wifiUp();
  if (up && !wasUp) {
    WEBLOG("WiFi: %s, %s, %d dBm", TR("collegato", "connected"), WiFi.localIP().toString().c_str(), WiFi.RSSI());
    onNetUp(0);
  } else if (!up && wasUp) {
    WEBLOG("WiFi: %s", TR("scollegato", "disconnected"));
  }
  wasUp = up;

  if (!matterOn && !matterSafe && !matterFail && netReady()) startMatter();
  if (matterOn) {
    matterSync();
    pairingTick();
  }
  announce();
  ledAndButton();
  serialCommands();
}
