#pragma once

// =====================================================================
//  Fuji-Atom HomeKit - build-time configuration
//  Everything else (WiFi, pairing code, web password, language) can be
//  set at runtime, so the prebuilt binaries work for most installations.
// =====================================================================

// Role on the 3-wire bus.
// true  = Atom is SLAVE  (wired remote stays MASTER, DIP-Switch 1-No.2 = OFF)  -> recommended
// false = Atom is MASTER (wired remote is SLAVE with DIP-Switch 1-No.2 = ON, or no remote at all)
#define FUJI_SECONDARY      true

// Pins (Fuji-Atom Interface schematic: MCP2025 TXD -> G22, RXD -> G19)
#ifdef ATOM_S3
  #define RX_PIN            6       // AtomS3 Lite: G19 -> G6
  #define TX_PIN            5       // AtomS3 Lite: G22 -> G5
  #define LED_PIN           35
  #define BTN_PIN           41
#else
  #define RX_PIN            19
  #define TX_PIN            22
  #define LED_PIN           27
  #define BTN_PIN           39
#endif

#define MANUFACTURER        "Fuji Electric"

// Indoor unit setpoint range (°C)
#define TEMP_MIN            16
#define TEMP_MAX            30

// After a command from HomeKit or the web page, the state read from the bus
// is ignored for this long: the indoor unit applies changes a few seconds
// later, so without it the controls would "bounce back" to the old value.
#define HK_HOLDOFF_MS       6000

// Print bus frames on the serial monitor (115200 baud)
#define FUJI_DEBUG          false

// Default language of HomeKit names and web pages for a new device:
// "it", "en", "es", "de" or "fr". Until one is chosen, the web pages follow the browser.
// It can be changed at any time from the web Settings page or with the serial command  @L it|en|es|de|fr
#define DEFAULT_LANG        "en"

// Default time zone (POSIX format) for the weekly schedule and the event log: Central Europe.
// It can be changed at any time from the web Settings page.
#define TIMEZONE            "CET-1CEST,M3.5.0,M10.5.0/3"

// Web pages: http://<atom-ip>:8080/
// Default password "fujiatom": change it from the web Settings page
// or with the serial command  @P newpassword. It is also the password of the setup hotspot (8 to 63 characters).
#define WEB_PORT            8080
#define WEB_DEFAULT_PASS    "fujiatom"

// Optional: hard-code WiFi credentials and pairing code.
// If left commented out, set WiFi from the hotspot that the Atom opens by itself,
// or from the serial monitor ('W' for WiFi, 'S' for the pairing code).
// #define WIFI_SSID        "MyNetwork"
// #define WIFI_PASSWORD    "password"
// #define PAIRING_CODE     "11122333"
