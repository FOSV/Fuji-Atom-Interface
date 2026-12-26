# Matter build (beta)

The Matter build replaces HomeKit with [Matter](https://csa-iot.org/all-solutions/matter/), so that the
Atom can be added to Apple Home, Google Home, Alexa, SmartThings and Home Assistant, also to more than one
at the same time. Everything else is the same as in the [HomeKit firmware](../README.md): bus, web app,
timers, weekly schedule, hotspot, updates from the browser and HTTP API.

> ⚠️ **Never run on a real Atom yet.** It was tested in an emulator with a simulated indoor unit and the
> Matter controller library used by Home Assistant (see [test/qemu](../test/qemu/README.md)). Free memory on the
> real chip and pairing with the apps of the various systems still have to be tested. Try it on an Atom on the
> bench, with a USB cable at hand, not on one that is hard to reach.

## Requirements and limits

- **AtomS3 Lite**: there is a build, tried only in an emulator. Its partitions use the whole 8 MB flash and differ from
  the HomeKit build, so the first installation is over USB (`firmware-atoms3-matter.factory.bin` at `0x0`, all the settings are lost).
- The accessory is **not certified** and uses the test vendor id `0xFFF1`: the apps show a warning. Google Home
  may ask to register the test product in its developer console first.
- Each system needs its own Matter controller at home (HomePod or Apple TV, Nest Hub, Echo, Home Assistant...).
- Pairing is over the local network: the Atom must already be connected to the WiFi, and the phone must be on the
  same network. IPv6 must not be blocked on it.

## Installation

- **First time**: flash `firmware.factory.bin` at `0x0`, as in the [HomeKit guide](../README.md#1-flash-the-firmware-first-time).
- **From the HomeKit firmware, and back** (Atom Lite): upload the `firmware.bin` of the other build from **Settings → Firmware
  update**. The partitions are the same, a full flash is not needed. WiFi networks, password, language, schedule and
  features are kept. The pairings of the two builds are stored in different places: going back, the previous one is
  still there. *(By design: this switch has not been tried on a real Atom yet.)*

While one build runs, the accessory of the other one shows *No Response* in the app.

## Pairing

1. Open `http://<atom-ip>:8080/settings`: the **Matter** section shows a QR code and an 11 digit code, random and
   different for each Atom.
2. In the app choose to add a Matter device, then scan the QR code or type the digits.
3. To add another system tap **Add another system** and use the same code. Pairing stays open for 15 minutes.

*Remove all Matter pairings* restarts the Atom, ready to be paired again. WiFi and settings are not touched.

## What the apps show

| Device | Controls |
|---|---|
| Thermostat | Off, Heat, Cool, Auto, setpoint 16-30 °C, room temperature. Fan only and Dry in the apps that support them |
| Fan | Auto and 4 speeds: 25 % Quiet, 50 % Low, 75 % Medium, 100 % High. Rocking, only with the *Louver swing* feature |
| Dry (optional) | Outlet, enabled in Settings |
| Economy (optional) | Outlet, enabled in Settings |
| Louver step (optional) | Momentary outlet, only with the *Louver step* feature |

- The optional devices are grouped under a Matter bridge, because Apple Home takes the names only of bridged devices. The
  name is in the language of the web app when the device is added; later it can be changed in the app. They should also
  appear and disappear without a new pairing. *(To be confirmed with Apple Home.)*
- The unit has a single setpoint: in Auto the heating and the cooling one are always equal.
- With the unit off, turning the fan on starts *Fan only*. Turning the fan off stops the unit only in *Fan only*;
  in the other modes the command is ignored and the app goes back to the real state.
- What Matter or an app does not offer is always available from the web app and the HTTP API.

## LED, button and serial commands

| LED | Meaning |
|---|---|
| Blue, blinking | Hotspot open |
| Red, blinking | No WiFi |
| Green, 2 blinks | Connected, not paired |
| Green, steady | All right; it turns off after 1 minute |
| Yellow, blinking | Matter not started, see the status page |

Hold the button for 5 s (LED blue) to restart with the hotspot, for 15 s (LED red) to remove the Matter pairings.

Serial commands (115200 baud): `s` status and codes, `A` restart with the hotspot, `U` remove the pairings, `R` restart,
and the same `@P`, `@L`, `@F` of the HomeKit firmware.

**Safe mode**: after three crashes in a row the Atom starts without Matter. The web app keeps working, so another
firmware can be installed without reaching the Atom.

## Differences in the HTTP API

The API is the one of the [HomeKit firmware](../README.md#http-api), except for:

- `GET /api/pairing`: `kind` (`matter`), `state` (`wait`, `on`, `safe`, `fail`), `systems` (list), `paired`, `window`
  (seconds left to pair, 0 = closed), `code`, `payload`, `dry`, `eco`.
- `POST /api/pairing`: `open=1|0`, `newcode=1`, `unpair=1`, `dry=0|1`, `eco=0|1`, `retry=1` (leaves safe mode).
- The Atom announces itself on the network (mDNS) as `_fujiatom._tcp`, port 8080, with `id` and `fw` in the TXT record.

## Building

```bash
pio run -e m5stack-atom-matter -t upload     # Atom Lite
pio run -e m5stack-atoms3-matter -t upload   # AtomS3 Lite
```

The Matter code is in `include/link_matter.h`. The pairings are stored in the `spiffs` partition, that the HomeKit
build does not use, because the 20 KB of `nvs` are not enough for both (`src/matter_store.cpp`).
