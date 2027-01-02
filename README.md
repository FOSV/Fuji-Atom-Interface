# Fuji-Atom Interface

Control your **Fuji Electric indoor unit** (with 3-wire remote controller) from **Apple Home, Alexa and other
[Matter](https://csa-iot.org/all-solutions/matter/) systems**, from [Home Assistant](https://www.home-assistant.io/) or from any browser.

This repository has everything you need: an open interface board for the
[M5Stack Atom Lite](https://shop.m5stack.com/collections/m5-controllers/products/atom-lite-esp32-development-kit) (ESP32), its firmware
with a web app, and an integration for Home Assistant. It works on your local network, without a cloud service of its own,
and the wired remote keeps working.

**[⬇️ Download the latest firmware](https://github.com/FOSV/Fuji-Atom-Interface/releases/latest)** ·
**[📦 Download the board files](Fuji_HK_V2_R2.0.zip)** ·
**[📖 Firmware guide](Firmware/README.md)**

<p align="center">
  <img src="Firmware/docs/images/web-screens-v3.4.4.png" alt="Web app in light and dark mode: controls with the chart of today, compact controls, timer, weekly schedule, editing a time, history of a day, history of a year, settings" width="900">
</p>
<p align="center"><sub>The web app, served by the Atom. The chart of today can be hidden for a more compact view, as in the second picture. Light or dark follows your device. The pictures show simulated data.</sub></p>

| I want to... | Go to |
| ------------ | ----- |
| Know what it does and what has been tested | [Features](#features), [What has been tested](#what-has-been-tested) |
| Start from zero | [Quick start](#quick-start) |
| Order or build the board | [The board](#the-board-v2_rev20), [Bill of Materials](#bill-of-materials), [Assembly](#assembly) |
| Connect it to the air conditioner | [Connection](#connection) |
| Install, update or use the firmware | [Firmware](#firmware), [full guide](Firmware/README.md) |
| Use it in Home Assistant with all its functions | [Home Assistant](#home-assistant) (experimental) |
| Find the older boards | [Previous versions](Previous_versions/README.md) |

## Features

* **Matter**: thermostat (Off / Heat / Cool / Auto) and fan speed, optional Dry and Economy, synced with the wired remote.
  It appears as a thermostat with a separate fan, best for Apple Home, or as a single air conditioner, best for Alexa
* **Web app** for any browser, which can be added to the phone's home screen: all the modes, fan, Economy, settings and event log
* **Timers and weekly schedule**, run by the Atom itself: turn on, turn off or change temperature on chosen days
* **History** (new in v3.1): charts of room temperature and running hours by day, week, month and year, with CSV download.
  Temperatures are kept in half degrees since v3.4.4
* **Home Assistant integration** on the local API, without cloud or MQTT (experimental)
* **Master or Slave** on the bus, chosen from the web app (new in v3.2; the Master role was never tried on a real unit)
* **Notices of the unit** (new in v3.3): defrost or other technical pause, filter to be cleaned, error code. Since v3.4 they are
  warning lights below the thermostat, with the details in a notification center
* **Setup from the phone**: without a known WiFi network the Atom opens its own hotspot when it starts; up to 5 saved networks
* **Updates from the browser**: no PlatformIO or Arduino IDE needed
* **Remote check and restart** (new in v3.4), handy when the Atom is above a false ceiling: restart it from the web app, and read its state
  and event log on the status page, with **Copy log** to paste them in an issue
* **Crash report** (new in v3.1), to download from the web app if the firmware crashes
* **Optional louver controls** (swing, louver step), off by default, for units that support them (experimental)
* **Five languages**: English, Italian, Spanish, German and French

## What has been tested

| Part | Status |
| ---- | ------ |
| Atom Lite with the [first prototype](Previous_versions/README.md#the-first-prototype) of the board, on a ducted unit with the wired remote as master | ✅ Tested on a real unit |
| [V2_Rev1.5](Previous_versions/README.md) board | ✅ Tested by other users, firmware version not known |
| Apple Home, Alexa, web app, history | ✅ Tested on a real unit |
| **V2_Rev2.0 board** | ⚠️ Tested on the bench, not on an indoor unit yet |
| **AtomS3 Lite** | ⚠️ Firmware available, never run on a real one |
| **Home Assistant** | ⚠️ Tested only with a simulated Atom and an emulated one |
| Google Home, SmartThings | ⚠️ Not tested |
| Atom as **Master** (no wired remote, or remote set as Slave) | ⚠️ Tested only with a simulated unit |
| Room temperature in half degrees | ✅ Tested on a real unit |
| Technical pause, filter and error notices | ⚠️ Tested only with a simulated unit |
| Louver controls | ⚠️ Not tested: no unit with louvers available |
| Crash report | ⚠️ Tested only with crashes forced in an emulator |

If you try one of the parts not tested yet, please [open an issue](https://github.com/FOSV/Fuji-Atom-Interface/issues) with the result, good or bad.

## Quick start

1. **Get the hardware**: an Atom Lite and the [board](#the-board-v2_rev20).
2. **Flash the Atom**, disconnected from the board: download `firmware.factory.bin` from the
   [latest release](https://github.com/FOSV/Fuji-Atom-Interface/releases/latest) and write it at address `0x0` with the
   [Espressif web flasher](https://espressif.github.io/esptool-js/) (Chrome or Edge).
3. **Set up the WiFi**: join the `FujiAtom-XXXX` hotspot with your phone (password `fujiatom`) and choose your network.
   Then change the password in **Settings**.
4. **Turn the indoor unit off at the breaker** and connect the interface: read [Connection](#connection) first.
5. **Pair it**: first choose the device type, Dry and Economy in **Settings → Advanced settings → Matter options** of the web app,
   `http://<atom-ip>:8080/settings`. Then scan the QR code in **Settings → Home and voice assistants**.

Every step is explained in the [firmware guide](Firmware/README.md).

## The board: V2_Rev2.0

<p align="center">
  <img src="docs/images/Fuji_HK_V2_R2.0_top.png" alt="V2_Rev2.0 board, top side" width="49%">
  <img src="docs/images/Fuji_HK_V2_R2.0_bottom.png" alt="V2_Rev2.0 board, bottom side" width="49%">
</p>

**📦 Download: [Fuji_HK_V2_R2.0.zip](Fuji_HK_V2_R2.0.zip)**

V2_Rev2.0 is the latest version, the recommended one and the only one that will be maintained from now on, because its complete and up-to-date documentation is available.

* **5V supply** for the Atom, as required by the Atom Lite specifications
* **Reverse polarity protection**: the Schottky diode D1, in series with the 12V input, blocks the current if 12V and GND are swapped
* **TJA1028** LIN transceiver, instead of the MCP2025 (EOL)
* **Power LED**
* **LCSC part number of every component** and **pick and place file** for SMT assembly

> ⚠️ ***V2_Rev2.0 has been tested on the bench, but not on an indoor unit yet.
> The included firmware is tested with the [first prototype](Previous_versions/README.md#the-first-prototype); [V2_Rev1.5](Previous_versions/README.md) was tested by other users.***

**What is in the archive:** Altium schematic and PCB sources, schematic in PDF, Gerber and drill files, design rule check report, BOM with the LCSC part numbers, pick and place file.

**How to order it:** when the JLCPCB site prompts you to upload Gerber files, directly upload the archive.
If you use the assembly service, check the parts and the rotation of each component in JLCPCB's preview.

**Coming from an older board?** The J3 pinout is the same (pin 1 = GND, pin 2 = LIN, pin 3 = 12V): existing cables can be reused.
Older boards and their documentation are in [Previous versions](Previous_versions/README.md).

## Platform

| | [Atom Lite](https://shop.m5stack.com/collections/m5-controllers/products/atom-lite-esp32-development-kit) | [AtomS3 Lite](https://shop.m5stack.com/products/atoms3-lite-esp32s3-dev-kit) |
| --- | --- | --- |
| Status | ✅ Tested, recommended | ⚠️ Never tested on a real one |
| Firmware files | `firmware...` | `firmware-atoms3...` |
| Bus pins (transmit / receive) | G22 / G19 | G5 / G6 |

The power pins and the position of the bus pins are the same, so the AtomS3 Lite should fit the same board.

## Connection

### ⚠️ Please read the following instructions carefully, otherwise you may fry the PCB on your Indoor Unit ⚠

> Before accessing any internal part of the Indoor Unit or Remote Controller, make sure that you turn off the power to the Indoor Unit via the breaker in your electrical panel.  
> If there is no dedicated switch for the Indoor Unit in your electrical panel, is strongly recommended to turn off the main breaker.

**💡 You need to connect the Fuji-Atom Interface in parallel with Remote Controller 💡**

> You can connect the Fuji-Atom Interface in parallel to the ***terminal block of any Remote Controller*** or equally directly to the ***terminal block of the Indoor Unit*** where you will already find the 3-Wires Harness of the Remote Controller(s) already installed.

<img width="567" alt="Schermata 2023-04-23 alle 18 20 11" src="https://user-images.githubusercontent.com/80490825/233852186-4470e527-0e55-4823-94c5-cd5092e50f6d.png">

### Master/Slave configuration
Fuji's indoor units can be controlled by a maximum of two Remote Controllers.  
So, if you already have two Remote Controllers, you must disconnect one of them (preferably the Slave) in order to install the Fuji-Atom Interface.  
Then, the Fuji-Atom Interface will replace one of the two Remote Controllers.

There are three possible configurations:
* **Remote Controller = Master Unit --- & --- Atom = Slave Unit** (Suggested)  
To do so, make sure the Atom is set to be a **Slave Unit** (the [included firmware](Firmware/README.md) is a **Slave Unit by default**; the [Unreality's firmware](https://github.com/unreality/FujiHK#secondary-mode) also **automatically sets itself as a Slave Unit**).  
Also, make sure that **DIP-Switch 1-No.2** of the existing Remote Controller is set to **OFF** so that it assumes the role of the **Master Unit**.

```mermaid
graph TD;
    A(Indoor Unit)---B("Remote Controller 1 (Master)");
    A---C("Atom (Slave)");
```

* **Remote Controller = Slave Unit --- & --- Atom = Master Unit**  
In this configuration you have to set **DIP-Switch 1-No.2** of the existing Remote Controller to **ON** while you have to set the Atom to be the Master Unit in **Settings → Advanced settings → Connection to the air conditioner** of the web app (Not recommended because **a Slave Unit will not work in the absence of a Master Unit**, so if the Atom dies you will not be able to control the Indoor Unit via Remote Controller).

```mermaid
graph TD;
    A(Indoor Unit)---B("Atom (Master)");
    A---C("Remote Controller 1 (Slave)");
```

* **Remote Controller = Not present --- & --- Atom = Master Unit**  
If you strangely do not have a Remote Controller, you only need to set the Atom to be the Master Unit, in **Settings → Advanced settings → Connection to the air conditioner** of the web app. This was never tried on a real unit: the room temperature may be missing, and the unit may need its power turned off and on after the change.

```mermaid
graph TD;
    A(Indoor Unit)---B("Atom (Master)");
```

### Wiring

Connect the wires in this way:

* **Red   (on Indoor Unit or Remote Controller)  ->  12V (on Fuji-Atom Interface)**
* **White (on Indoor Unit or Remote Controller)  ->  LIN (on Fuji-Atom Interface)**
* **Black (on Indoor Unit or Remote Controller)  ->  GND (on Fuji-Atom Interface)**

Complete [Installation Manual of UTY-RNNUM Remote Controller (3-Wires)](https://manuals.plus/fujitsu/uty-rnnum-air-conditioner-remote-controller-manual#53_connection_of_remote_controller_cable)

## Firmware

The [`Firmware`](Firmware) folder contains the source code of the Matter firmware, built on the
[FujiHeatPump](https://github.com/unreality/FujiHeatPump) library. The files ready to install are in the
[Releases](https://github.com/FOSV/Fuji-Atom-Interface/releases/latest):

| File | Use |
| ---- | --- |
| `firmware.factory.bin` | Atom Lite, first installation over USB |
| `firmware.bin` | Atom Lite, updates from the web app |
| `firmware-atoms3.factory.bin`, `firmware-atoms3.bin` | The same for the AtomS3 Lite |
| `firmware.elf.xz`, `firmware-atoms3.elf.xz` | Only to read crash reports, not to be installed |

* **Updating from v3.0.0 or later**: upload `firmware.bin` at `http://<atom-ip>:8080/update`. Pairings and settings are kept.
* **Coming from v2.x (HomeKit)?** Matter replaces HomeKit and the Atom has to be paired again: see [Updating from v2.x](Firmware/README.md#updating-from-v2x).
* **Not certified**: this is a do-it-yourself Matter accessory, so the apps show a warning when you pair it.

What the apps show, web app, HTTP API, building from source and troubleshooting: **[Firmware/README.md](Firmware/README.md)**.

The board can also be used with other firmware, for example your own [ESPHome](https://github.com/esphome/esphome) configuration.
This repository does not include one.

## Home Assistant

> ⚠️ **Experimental**: tested with a simulated Atom and with the firmware in an emulator, not with a real Atom yet.

The [Fuji-Atom integration](custom_components/fuji_atom/README.md) uses the local API of the firmware (v3.0.0 or later recommended),
so it does not need the cloud, MQTT or the Matter integration. It works alongside the apps already paired and gives you:

* climate entity with all the modes, fan speeds and Economy as a preset
* on and off timers, and the weekly schedule stored on the Atom, also from automations
* room temperature, technical pause, filter to be cleaned, error code and connection sensors

Install it with HACS, adding this repository as a custom repository, or by hand: see the [guide](custom_components/fuji_atom/README.md#install).

## Bill of Materials

<details>
<summary><b>Show the V2_Rev2.0 components</b></summary>

| Manufacturer Code | Description | Designator | LCSC | Notes | Replaceable |
| ----------------- | ----------- | ---------- | ---- | ----- | ----------- |
| TJA1028TK/3V3/20 | LIN transceiver with 3.3V regulator, HVSON8 | U2 | C2895011 | Use the 3V3 version, not the 5V0 one | N |
| TPS82140SILR | DC DC converter module 0.9-6V 2A | U1 | C544385 | | N |
| B5819W | Schottky diode 40V 1A SOD-123 | D1 | C8598 | Reverse polarity protection. Mind the orientation: cathode towards the edge of the board, away from J3 (no mark on the silkscreen) | Y |
| C2012X5R1C106M125AC | Capacitor 10UF 16V X5R 0805 | C1, C3 | C95841 | | Y |
| 0805YD226MAT2A | Capacitor 22UF 16V X5R 0805 | C2 | C3039691 | | Y |
| CPF0805B133KE | Resistor SMD 133K OHM 0.1% 0805 | R1 | C723662 | Output voltage divider | Y |
| CPF0805B24K9E1 | Resistor SMD 24.9K OHM 0.1% 0805 | R2 | C865327 | Output voltage divider (5V) | Y |
| CPF0805B10K7E1 | Resistor SMD 10.7K OHM 0.1% 0805 | R3 | C110775 | | Y |
| 0805W8F6801T5E | Resistor SMD 6.8K OHM 1% 125mW 0805 | R4 | C17772 | Power good LED / PG pull-up, keep it ≥ 6 kΩ (see note) | Y |
| 150080VS75000 | LED GREEN CLEAR 0805 SMD | L1 | C2297 | | Y |
| TSM-105-01-F-SV | Connector HEADER SMD 5POS 2.54MM | J1 | C2883762 | | Y |
| TSM-104-01-F-SV | Connector HEADER SMD 4POS 2.54MM | J2 | C2883761 | | Y |
| S3B-ZR-SM4A-TF(LF)(SN) | Connector HEADER SMD R/A 3POS 1.5MM | J3 | C72591 | | Y |

> Some LCSC part numbers are equivalents from another manufacturer, with the same value and package.

> **Note on R4.** R4 feeds the power good LED from 12 V and is also the pull-up of the open-drain PG pin of the TPS82140.
> When PG is low (at every power-up, shutdown or fault) the pin sinks 12 V / R4. The datasheet allows 10 mA absolute maximum
> and specifies operation at 2 mA, so R4 must be at least 6 kΩ: with 6.8 kΩ the pin sinks about 1.8 mA and the LED runs at about 1.5 mA.

</details>

## Components availability

In case a component is not available, replace it with one of equal characteristics.  
("Description" column of the BoM)

Components of equal characteristics on the BoM can be found by typing the part number on [Octopart](https://octopart.com/).  
("Manufacturer Code" column of the BoM)

As for the capacitors, do not get stuck on the choice of temperature coefficient on the BoM if you should not find it, but quietly 
choose from these nine values: X5S X5R X5P X6S X6R X6P X7S X7R X7P.  
(The scale is: from the "worst" X5S, to the best X7P).  

**🚫 Be careful, the two ICs cannot be replaced because of different pins layout: U1 and U2 🚫**

## Assembly

Since the PCB is designed for **SMT** (Surface-Mount Technology), **you need** to ask the PCB manufacturer to provide you with the **solder paste stencil**, you can find it under "SMT-Stencil".

Then you can easily follow this procedure:
1) Apply solder paste to the PCB using the solder paste stencil;
2) Place the components with tweezers (pay attention to components orientation where specified);
3) Heat the PCB around 150°-250°C (depends on the solder paste) with a hot air gun or a heating plate.

This procedure is much easier and safer if done by heated plate instead of hot air gun.

So basically, you will need three things:
- Heating Plate (also known as Reflow Station)
- Solder paste
- Tweezers 

Here's a [cheap Heating Plate on AliExpress](https://it.aliexpress.com/item/1005005424633746.html).

## Schematic

The same schematic is available in PDF and Altium format in the [Fuji_HK_V2_R2.0.zip](Fuji_HK_V2_R2.0.zip) archive.

<p align="center">
  <a href="docs/images/Fuji_HK_V2_R2.0_schematic.png"><img src="docs/images/Fuji_HK_V2_R2.0_schematic.png" alt="V2_Rev2.0 schematic" width="650"></a>
</p>

## Credits

It all started from [fuji-iot](https://github.com/jaroslawprzybylowicz/fuji-iot) by Jarosław Przybyłowicz, which connects Fuji Electric units to a Raspberry Pi. The [FujiHeatPump](https://github.com/unreality/FujiHeatPump) library by unreality, used by the included firmware, is based on that work.

This interface was inspired by the project in the [Unreality's repo](https://github.com/unreality/FujiHK).

[This](https://community.home-assistant.io/t/fujitsu-ac-heat-pump-integration-via-esphome-esp32/407610/80?u=fosv) is the first prototype I shared on [Home Assistant Community](https://community.home-assistant.io/). Its files are in [Previous versions](Previous_versions/README.md#the-first-prototype).

## License

<a rel="license" href="http://creativecommons.org/licenses/by-nc-sa/4.0/"><img alt="Creative Commons License" style="border-width:0" src="https://i.creativecommons.org/l/by-nc-sa/4.0/88x31.png" /></a><br />This work is licensed under a <a rel="license" href="http://creativecommons.org/licenses/by-nc-sa/4.0/">Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License</a>.
