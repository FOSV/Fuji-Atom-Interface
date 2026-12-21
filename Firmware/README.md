# Fuji-Atom HomeKit firmware

Native Apple HomeKit firmware for the **Fuji-Atom Interface** (Atom Lite + 3-wire bus transceiver).
No Home Assistant or bridge is needed: the Atom pairs directly with the Apple Home app and also
offers a web page that works from any browser.

<p align="center">
  <img src="docs/images/preview.png" alt="Web interface: controls (light and dark), login, firmware update" width="900">
</p>

**Features**

- Native HomeKit accessory built on [HomeSpan](https://github.com/HomeSpan/HomeSpan) 2.x
- All indoor unit modes: Auto, Cool, Heat, Dry, Fan only; 4 fan speeds plus Auto; Economy
- Web control page for any browser, installable as a web app on iPhone and Android
- Firmware update from the browser (no PlatformIO or Arduino IDE needed)
- Status page with an event log
- Italian and English for HomeKit names and web pages
- Two-way sync: changes made from the wired remote show up in HomeKit and on the web page

> **Tested** on Atom Lite with the Fuji-Atom Interface V2_Rev1.5.
> The AtomS3 Lite build compiles but has **not** been tested on the interface.

---

## Contents

1. [Flash the firmware (first time)](#1-flash-the-firmware-first-time)
2. [First setup: WiFi and pairing code](#2-first-setup-wifi-and-pairing-code)
3. [Connect the Atom to the indoor unit](#3-connect-the-atom-to-the-indoor-unit)
4. [Add it to the Home app](#4-add-it-to-the-home-app)
5. [How the HomeKit side works](#5-how-the-homekit-side-works)
6. [Web interface](#6-web-interface)
7. [Updating the firmware](#7-updating-the-firmware)
8. [Reference: serial commands, button, LED](#8-reference-serial-commands-button-led)
9. [Building from source](#9-building-from-source)
10. [Troubleshooting](#10-troubleshooting)
11. [Credits and licenses](#11-credits-and-licenses)

---

## 1. Flash the firmware (first time)

Download the files of the latest version from the [Releases](https://github.com/FOSV/Fuji-Atom-Interface/releases) page:

| File | Used for |
|---|---|
| `firmware.factory.bin` | **First installation over USB** (contains bootloader, partitions and app) |
| `firmware.bin` | **Later updates** over WiFi from the web page |
| `firmware-atoms3.factory.bin`, `firmware-atoms3.bin` | Same files for the AtomS3 Lite (untested) |

You need a computer with **Chrome or Edge** (Safari and Firefox cannot access serial ports) and a
USB-C cable that carries data, not just power.

1. Disconnect the Atom from the interface and plug it into the computer.
   If the computer does not see it, install the USB-serial driver: **CH9102** on recent Atom Lite, **FTDI** on older ones.
2. Open the Espressif web flasher: **https://espressif.github.io/esptool-js/**
3. Set the baud rate to `921600`, click **Connect** and select the Atom's port.
4. Click **Erase Flash** and wait for it to finish (recommended on the first installation, it removes any previous firmware such as ESPHome).
5. In the file row set Flash Address `0x0`, select `firmware.factory.bin` and click **Program**.
6. When it finishes, click **Disconnect**.

If the connection fails, unplug the Atom, keep the center button pressed while plugging it back in, then release it.

<details>
<summary>Command line alternative (esptool)</summary>

```bash
pip install esptool
esptool.py --chip esp32 erase_flash
esptool.py --chip esp32 --baud 921600 write_flash 0x0 firmware.factory.bin
```
For the AtomS3 Lite use `--chip esp32s3` and `firmware-atoms3.factory.bin`.
</details>

---

## 2. First setup: WiFi and pairing code

Choose one of the two ways.

### A. From the serial monitor (with the Atom still on USB)

Open a serial monitor at **115200 baud** that sends a newline after each line
(Arduino IDE Serial Monitor set to *Newline*, the *Console* tab of the web flasher, PuTTY, `screen`…).

1. Type `W` and press Enter. HomeSpan lists the WiFi networks it can see: choose yours by number and type the password.
2. Type `S 11122333` (any 8 digits of your choice) to set the **HomeKit pairing code**.
   If you skip this step the code is the HomeSpan default `466-37-726`.
3. Type `@P yourpassword` to change the **web pages password** (default `fujiatom`, minimum 6 characters).
4. Optional: `@L it` for Italian, `@L en` for English (default).

### B. From the setup access point (no computer needed)

1. Press and hold the Atom button for **3 seconds** until the LED flashes rapidly, then release it: you are in *Command Mode*.
2. Short-press the button until the LED blinks **3 times** in a row, then pause (Action 3, *Access Point*).
3. Press and hold for 3 seconds to confirm.
4. On your phone join the WiFi network **`FujiAtom-XXXX`**, password **`homespan`**.
5. In the page that opens, choose your home network, type its password and the pairing code, then submit.

When the Atom is connected to WiFi and waiting to be paired, the LED **blinks twice every 3 seconds**.

> Tip: give the Atom a **fixed IP address** (DHCP reservation) in your router. The web pages and
> the web app icon use that address.

---

## 3. Connect the Atom to the indoor unit

Follow the [Connection](../README.md#connection) section of the main README for wiring and safety.

**Turn the indoor unit off at the breaker** before connecting anything, then connect
red → 12V, white → LIN, black → GND, and power the unit back on.

The firmware runs as **Slave** by default, which is the recommended setup:
the wired remote stays **Master** (its DIP-Switch 1-No.2 = OFF).
If you need the Atom to be the Master, change `FUJI_SECONDARY` in `include/config.h` and
[build the firmware yourself](#9-building-from-source).

To check that the bus works, open `http://<atom-ip>/status`: the **Fuji bus** row must say *connected*.

---

## 4. Add it to the Home app

1. Open the Home app → **+** → **Add Accessory** → **More options…**
2. Select **Air Conditioner** (or *Condizionatore* in Italian).
3. Enter the pairing code you set (or `466-37-726`). The Home app warns that the accessory is not certified: tap *Add Anyway*.
4. Assign a room. The controls appear grouped in a single tile; to see them as separate tiles
   use *Accessory settings → Show as Separate Tiles*.

---

## 5. How the HomeKit side works

The Home app offers a fixed set of controls for each accessory type, so the five Fuji modes are
spread over a few controls with **one simple rule: each mode is turned off from the control that turned it on**.

| Control | Type in Home | What it does |
|---|---|---|
| **Air Conditioner** | Thermostat | Menu **Off / Heat / Cool / Auto**, one target temperature (16–30 °C), room temperature |
| **Fan** | Fan | **Slider = fan speed** in every mode: 20 % Quiet, 40 % Low, 60 % Medium, 80 % High, 100 % Auto. **Power button = Fan only mode** |
| **Dry** | Switch | ON: unit on in Dry mode. OFF: unit off |
| **Economy** | Switch | Economy mode on/off |

### Behaviour in detail

- **Heat, Cool, Auto, Off** are chosen from the thermostat menu.
- **Fan only**: tap the Fan power button while the unit is off. Turn the Fan off to stop it.
- **Dry**: turn the Dry switch on. Turn it off to stop the unit.
- While Fan only or Dry is active, the thermostat shows **Off** (Apple does not allow extra entries in
  its menu). Choosing Heat, Cool or Auto from the thermostat switches the unit straight to that mode.
- The Fan tile is shown **on whenever the unit is on**, so the speed can be changed in every mode.
  In Heat, Cool, Auto and Dry, turning the Fan off or dragging it to 0 is ignored: it never turns
  the unit off by mistake.
- Commands from the **wired remote** are read from the bus and reflected in HomeKit within about a second.

### Why some things behave this way

- **Single setpoint.** The Fuji unit has a single target temperature. The HomeKit *Heater Cooler*
  type would show a min/max range in Auto, so a *Thermostat* is used instead.
- **Hold-off after a command.** The indoor unit applies a change a few seconds after receiving it.
  For 6 seconds after a command from HomeKit or the web page, the state read from the bus is ignored,
  otherwise the controls would jump back to the old value (`HK_HOLDOFF_MS` in `config.h`).
- **No swing control.** It is not exposed because the tested unit is a ducted one.

### Language of the names

HomeKit names follow the language setting (`@L it` / `@L en`, or the link on the web page):

| English | Italiano |
|---|---|
| Air Conditioner | Condizionatore |
| Fan | Ventola |
| Dry | Deumidificazione |
| Economy | Economy |

The serial command `@L` restarts the Atom and applies the new names right away. Changing the language
from the web page applies to the web pages immediately and to HomeKit names at the next restart.

---

## 6. Web interface

The Atom serves two sets of pages:

| Address | Content | Access |
|---|---|---|
| `http://<atom-ip>:8080/` | **Controls** | password |
| `http://<atom-ip>:8080/update` | **Firmware update** | password |
| `http://<atom-ip>/status` | HomeSpan **status page** and event log | open (read only) |

<p align="center">
  <img src="docs/images/web-control-light.png" width="260" alt="Control page">
  <img src="docs/images/web-control-dark.png" width="260" alt="Control page, dark mode">
  <img src="docs/images/web-control-it.png" width="260" alt="Control page in Italian">
</p>

### Login

The first time, a login page asks for the web password (default `fujiatom`, change it with `@P`).
The device stays signed in for one year. Changing the password signs out every device.
**Log out** is at the bottom of the control page.
Wrong passwords are slowed down by one second per attempt.

### Control page

- Power button
- Target temperature with − / + and the room temperature
- **All five modes** in one row (Auto, Cool, Heat, Dry, Fan): the web page has none of the Home app limits
- Fan speed: Auto, Quiet, Low, Medium, High
- Economy switch
- Warnings when the bus is not connected or the unit reports an error
- Refreshes every 2 seconds, so changes from HomeKit or the wired remote are shown too
- Follows the light/dark theme of the device
- The link at the bottom right switches between **English and Italian**; the choice is saved on the Atom

### Install it as an app on iPhone

1. Open `http://<atom-ip>:8080/` in **Safari** and sign in.
2. Tap **Share → Add to Home Screen**.

The icon **A/C** (or *Clima* in Italian) opens the page full screen like a native app.
On Android use Chrome → menu → *Add to Home screen*.

<p align="center"><img src="docs/images/icon.png" width="96" alt="Web app icon"></p>

### Status page

`http://<atom-ip>/status` is HomeSpan's own page on port 80. Besides firmware version, uptime, WiFi
signal and paired Apple devices, it shows the air conditioner state (bus connection, mode, setpoint,
room temperature, fan, Economy, error code) and a log of the last 50 events with date and time.

### HTTP API

The control page uses a small JSON API that you can also call from scripts or iOS Shortcuts
(it needs the session cookie, which you get by posting the password to `/login`).

```bash
# sign in once and keep the cookie
curl -c cookie.txt -d "p=yourpassword" http://<atom-ip>:8080/login

# read the state
curl -b cookie.txt http://<atom-ip>:8080/api/state
# {"bound":true,"on":true,"mode":"cool","temp":24,"room":27,"fan":"low","eco":false,"error":0}

# send commands (any combination)
curl -b cookie.txt -d "mode=cool&temp=25&fan=quiet" http://<atom-ip>:8080/api/set
```

| Parameter | Values |
|---|---|
| `power` | `0`, `1` |
| `mode` | `auto`, `cool`, `heat`, `dry`, `fan` (also turns the unit on) |
| `temp` | 16–30 |
| `fan` | `auto`, `quiet`, `low`, `med`, `high` |
| `eco` | `0`, `1` |

> The web pages use plain HTTP on your local network. Do not expose port 8080 to the internet;
> for remote access use a VPN such as Tailscale or WireGuard.

---

## 7. Updating the firmware

### From the browser (recommended)

1. Download `firmware.bin` from the [Releases](https://github.com/FOSV/Fuji-Atom-Interface/releases) page.
2. Open `http://<atom-ip>:8080/update` (or tap **Update** at the bottom of the control page).
3. Choose `firmware.bin` and tap **Update firmware**.
4. The Atom restarts by itself; after about 15 seconds the page reloads and shows the new version.

WiFi, HomeKit pairing, password and language are kept. The page refuses `firmware.factory.bin` and files
that are not ESP32 firmware. If the upload fails, the Atom keeps running the previous firmware.

### Other ways

- **USB**: flash `firmware.factory.bin` at `0x0` as in step 1, **without** *Erase Flash* to keep the settings.
- **HomeSpan OTA** from Arduino IDE or PlatformIO (`upload_protocol = espota`), password `homespan-ota`, change it with the serial command `O`.

---

## 8. Reference: serial commands, button, LED

### Serial commands (115200 baud)

| Command | Action |
|---|---|
| `W` | Set WiFi credentials |
| `S <8 digits>` | Set the HomeKit pairing code |
| `@P <password>` | Set the web pages password (min 6 characters) and sign out every device |
| `@L it` / `@L en` | Set the language of HomeKit names and web pages (restarts) |
| `O` | Set the HomeSpan OTA password |
| `U` | Unpair from HomeKit |
| `R` | Restart |
| `F` | Factory reset: erase WiFi and HomeKit pairing |
| `E` | Erase **all** stored data (also web password and language) |
| `?` | List all commands |

### Button (Command Mode)

Hold the button for 3 s until the LED flashes rapidly, release, then short-press to choose the action
(the LED blinks the action number) and hold 3 s again to run it:

| Blinks | Action |
|---|---|
| 1 | Exit |
| 2 | Restart |
| 3 | Start the setup access point `FujiAtom-XXXX` |
| 4 | Unpair from HomeKit |
| 5 | Erase WiFi credentials |

Holding the button for **10 seconds** performs a factory reset (WiFi and pairing).

### LED

| Pattern | Meaning |
|---|---|
| 1 blink every 3 s | No WiFi credentials |
| On 1 s / off 1 s | Connecting to WiFi |
| 2 blinks every 3 s | Connected to WiFi, not paired with HomeKit |
| On, 2 short off every 3 s | Paired, waiting for a home hub to connect |
| Steady on | Working normally |

To save light, the LED switches off 60 seconds after the last state change.

---

## 9. Building from source

1. Install [VS Code](https://code.visualstudio.com/) with the [PlatformIO](https://platformio.org/) extension.
2. Open this `Firmware` folder.
3. Edit `include/config.h` if needed.
4. Build and upload:

```bash
pio run -e m5stack-atom -t upload      # Atom Lite
pio run -e m5stack-atoms3 -t upload    # AtomS3 Lite (untested on the interface)
pio device monitor                     # serial monitor
```

The binaries are in `.pio/build/<env>/`: `firmware.bin` and `firmware.factory.bin`.

The project uses the [pioarduino](https://github.com/pioarduino/platform-espressif32) platform,
because HomeSpan 2.x needs Arduino-ESP32 core 3.x, which the official PlatformIO platform does not support.

### Build options (`include/config.h`)

| Option | Default | Description |
|---|---|---|
| `FUJI_SECONDARY` | `true` | `true` = Atom Slave (recommended), `false` = Atom Master |
| `RX_PIN` / `TX_PIN` | 19 / 22 | Bus pins (AtomS3: 6 / 5) |
| `TEMP_MIN` / `TEMP_MAX` | 16 / 30 | Setpoint range |
| `HK_HOLDOFF_MS` | 6000 | Time the bus state is ignored after a command |
| `FUJI_DEBUG` | `false` | Print bus frames on the serial monitor |
| `DEFAULT_LANG` | `"en"` | Language of a new device (`"it"` or `"en"`) |
| `TIMEZONE` | Central Europe | POSIX time zone for the event log |
| `WEB_PORT` | 8080 | Port of the control and update pages |
| `WEB_DEFAULT_PASS` | `"fujiatom"` | Web password of a new device |
| `WIFI_SSID`, `WIFI_PASSWORD`, `PAIRING_CODE` | not set | Optional hard-coded credentials |

### Project layout

```
Firmware/
├── platformio.ini
├── include/
│   ├── config.h        build options
│   ├── web_pages.h     HTML/CSS/JS of the web pages
│   └── web_icons.h     web app icons (generated)
├── src/
│   └── main.cpp        bus task, HomeKit services, web server
├── tools/
│   └── icon_draw.py    draws the icon and regenerates web_icons.h
└── docs/images/        screenshots
```

### How it works inside

- A FreeRTOS task on core 0 talks to the 3-wire bus with the
  [FujiHeatPump](https://github.com/unreality/FujiHeatPump) library: it answers the frames of the
  indoor unit, sends pending commands and stores the latest state.
- HomeSpan runs on core 1. Each HomeKit service queues commands when you change something and,
  every 500 ms, updates its characteristics from the latest bus state (only when a value changes).
- The web server (port 8080) uses the same command queue and state, so HomeKit, the web page and
  the wired remote always agree.
- Language, web password and session token are stored in NVS and survive firmware updates.

---

## 10. Troubleshooting

| Problem | What to check |
|---|---|
| *Fuji bus: NOT connected* on the status page | Wiring (red/white/black), unit powered, Master/Slave setting vs. the remote's DIP-Switch. Set `FUJI_DEBUG true` and look for `<--` / `-->` frames on the serial monitor |
| The Home app rejects the pairing code | The Atom may still be paired with an old home: send `U` on the serial monitor, or remove the accessory from the Home app first |
| The Home app still shows old controls after an update | Remove the accessory from the Home app and add it again |
| The web page keeps asking for the password | The password was changed with `@P`: sign in again |
| `E (xxx) gpio: ... input-only pad has no internal PU` at boot | Harmless: GPIO39 has no internal pull-up, the Atom has an external one |
| Forgot the web password | Set a new one with `@P` on the serial monitor |
| Web app icon stops working | The Atom got a new IP address: reserve a fixed IP in the router and add the web app again |

---

## 11. Credits and licenses

- [HomeSpan](https://github.com/HomeSpan/HomeSpan) by Gregg E. Berman, MIT License
- [FujiHeatPump](https://github.com/unreality/FujiHeatPump) and [FujiHK](https://github.com/unreality/FujiHK) by Raal Goff, MIT License.
  This firmware is inspired by FujiHK and rewritten for HomeSpan 2.x.
- Firmware for the [Fuji-Atom Interface](../README.md) by FOSV.
