# Fuji-Atom HomeKit firmware

Native Apple HomeKit firmware for the **Fuji-Atom Interface** (Atom Lite + 3-wire bus transceiver).
No Home Assistant or bridge is needed: the Atom pairs directly with the Apple Home app and also
offers a web page that works from any browser.

<p align="center">
  <img src="docs/images/preview.png" alt="Web interface: controls (light and dark), timers, weekly schedule" width="900">
</p>

> There is also a [Matter build](docs/matter.md) (beta, never run on a real Atom yet) for Apple Home, Google Home,
> Alexa, SmartThings and Home Assistant. This guide is about the HomeKit one.

**Features**

- Native HomeKit accessory built on [HomeSpan](https://github.com/HomeSpan/HomeSpan) 2.x
- All indoor unit modes: Auto, Cool, Heat, Dry, Fan only; 4 fan speeds plus Auto; Economy
- Web control page for any browser, installable as a web app on iPhone and Android
- On/off timers and weekly schedule with temperature changes and days off, run by the Atom itself
- Firmware update from the browser (no PlatformIO or Arduino IDE needed)
- Status page with an event log
- English, Italian, Spanish, German and French for HomeKit names and web pages
- Two-way sync: changes made from the wired remote show up in HomeKit and on the web page
- HomeKit pairing from the web page: status, QR code, pairing code, unpair
- Optional louver controls (swing, louver step) for units that support them, enabled by hand or
  suggested by passive auto-detection (experimental)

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

### A. From the hotspot (no computer needed)

> New in v3.0.0: compiled and tested with a simulated radio, **not tested on a real Atom yet**.

1. Power the Atom. Without a saved network it opens the hotspot **`FujiAtom-XXXX`** within a few seconds.
2. Join it with your phone. The password is the one of the web pages: **`fujiatom`** until you change it.
3. The WiFi page opens by itself. If it does not, open `http://10.47.80.1:8080/wifi`.
4. Choose your network, type its password and tap **Connect**. The Atom uses 2.4 GHz WiFi only.
   The network is saved only if the connection works: with a wrong password the page tells you and nothing is saved.
5. When it is connected, the page shows the new address of the Atom and the hotspot closes by itself.

Then open **Settings** on the web page and change the password: `fujiatom` is public, and it also opens the hotspot.
The HomeKit pairing code is `466-37-726` until you change it there too.

<p align="center"><img src="docs/images/web-wifi.png" width="300" alt="WiFi page"></p>

### B. From the serial monitor (with the Atom still on USB)

Open a serial monitor at **115200 baud** that sends a newline after each line
(Arduino IDE Serial Monitor set to *Newline*, the *Console* tab of the web flasher, PuTTY, `screen`…).

1. Type `W` and press Enter. HomeSpan lists the WiFi networks it can see: choose yours by number and type the password.
2. Type `S 11122333` (any 8 digits of your choice) to set the **HomeKit pairing code**.
   If you skip this step the code is the HomeSpan default `466-37-726`.
3. Type `@P yourpassword` to change the **password of the web pages and of the hotspot** (default `fujiatom`, 8 to 63 characters).
   You can also change it later in **Settings → Password**.
   Change it: anyone nearby who knows the default one can join the hotspot when it is open.
4. Optional: language with `@L en` (default), `@L it`, `@L es`, `@L de` or `@L fr`. You can also choose it later in the web Settings page.

### Saved networks and hotspot

- The Atom keeps up to **5 networks** and joins the visible one with the strongest signal. Hidden networks work too.
  Add or remove them in **Settings → WiFi**. While the Atom is connected, the password of a network you add is not checked.
- **After power on** the hotspot opens if there is no saved network, if none is found, or if the saved ones
  refuse the connection twice (for example because the router password has changed).
- With the hotspot open, the Atom keeps looking for the saved networks and closes it as soon as it connects.
  After a power cut, when the router starts later than the Atom, there is nothing to do.
  With a phone on the hotspot it looks around every 30 seconds. The search pauses, for 5 minutes since the last use of
  the WiFi page, only if you opened the hotspot with the button or if a visible network has just refused the connection.
- Once connected, the hotspot does **not** open if the router goes off later: the Atom connects again by itself, usually
  within a minute from when the network is back. To open it, turn the
  power of the unit off and on, or use the button (Action 3).
- The control page and the firmware update also work from the hotspot, at `http://10.47.80.1:8080/`, with the usual sign in.
- If your web password was set before v3.0.0 and has fewer than 8 characters, the hotspot uses `fujiatom`
  and the WiFi page asks for your web password too.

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

**Easiest way, from the web page:** open `http://<atom-ip>:8080/settings` and look at the **HomeKit** section.
If you set or generate the pairing code there, it shows a **QR code**: scan it with the iPhone camera,
or, if the page is open on the iPhone itself, tap **Add to Home**.

<p align="center"><img src="docs/images/web-pairing.png" width="300" alt="HomeKit pairing in the Settings page"></p>

**Manually:**

1. Open the Home app → **+** → **Add Accessory** → **More options…**
2. Select **Air Conditioner** (or its name in the chosen language, such as *Condizionatore*).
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
- **Louvers are optional.** The tested unit is a ducted one without louvers, so louver controls
  are off by default: see the next section.

### Optional louver features (experimental)

Not every indoor unit has movable louvers, and the 3-wire bus does not tell which functions a unit
supports (the DIP-Switches of the wired remote are not sent on the bus either). For this reason the
louver controls are **optional features**, off by default:

| Feature | Home app | Web page | What it does |
|---|---|---|---|
| **Louver swing** | *Oscillate* in the Fan tile | *Swing* switch | Continuous louver swing on/off (state is read back from the bus) |
| **Louver step** | *Louver step* switch | *Move louvers* button | Moves the louvers one step, like the button on the wired remote. The switch turns itself off after one second |

The bus only offers *swing on/off* and *one step*: there is no absolute louver position and the
current position is not reported, so it cannot be shown. Only one swing bit is known, so units with
separate vertical and horizontal swing may only react on one axis.

There are two ways to turn them on, and you can use both:

- **By hand**: in *Settings → Optional features* (or with the serial command `@F swing 1`, `@F louver 1`).
- **Auto-detection** (on by default): the firmware **only listens** to the bus and never sends anything
  to test the unit. When it sees the wired remote or the unit use a feature that is not enabled
  (for example you press the swing button on the remote), the feature is marked as *detected* and the
  web page shows a banner offering to enable it. You choose **Enable** or **Not now**; nothing is
  enabled without your confirmation.

<p align="center">
  <img src="docs/images/web-feature-detected.png" width="300" alt="New feature detected banner">
</p>

Enabling or disabling a feature restarts the Atom (about 10 seconds), because HomeKit services are
created at boot. The Home app then shows the new controls; if it does not, remove the accessory and
add it again.

> These features could not be tested on a unit with louvers. If you try them, please open an issue
> with the result.

### Help decode more features

Several bits of the bus frames are still unknown. Turn on *Settings → Diagnostics → Log unknown bits*
(or `@F diag 1`), then use the wired remote (for example the horizontal louver button). Every time an
unknown bit changes, the full frame is written to the event log on `http://<atom-ip>/status` and to the
serial monitor. Sharing that log in an issue helps adding new features.

### Pairing code

HomeSpan does not store the pairing code in clear, only a verifier. The web page can therefore show the
code and the QR code only when the code was set from the web page; a code set from the serial monitor
is shown as *unknown* (if you never changed it, it is `466-37-726`). Changing the code affects new
pairings only: the existing pairing keeps working.

### When pairing again is needed

Only after *Remove HomeKit pairing*, the serial commands `U`, `F`, `E`, a 10-second button press,
or a USB flash with *Erase Flash*. A firmware update keeps the pairing.

### Language of the names

HomeKit names follow the language chosen in the web Settings page or with the serial command `@L`:

| English | Italiano | Español | Deutsch | Français |
|---|---|---|---|---|
| Air Conditioner | Condizionatore | Aire acondicionado | Klimaanlage | Climatiseur |
| Fan | Ventola | Ventilador | Lüfter | Ventilateur |
| Dry | Deumidificazione | Deshumidificación | Entfeuchten | Déshumidification |
| Economy | Economy | Economy | Economy | Economy |
| Louver step | Sposta alette | Mover lamas | Lamellen bewegen | Déplacer les volets |

The serial command `@L` restarts the Atom and applies the new names right away. Changing the language
from the web page applies to the web pages immediately and to HomeKit names at the next restart.

---

## 6. Web interface

The Atom serves two sets of pages:

| Address | Content | Access |
|---|---|---|
| `http://<atom-ip>:8080/` | **Controls** | password |
| `http://<atom-ip>:8080/schedule` | **Weekly schedule** | password |
| `http://<atom-ip>:8080/settings` | **Settings**: language, time zone, HomeKit pairing, optional features, auto-detection, diagnostics | password |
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
**Log out** is in the Settings page.
Wrong passwords are slowed down by one second per attempt.

### Control page

- Mode in use, room temperature, **timer** and **power** buttons
- Dial with the target temperature and − / +. It is disabled when the unit is off and in Dry and Fan only
- **Mode** tile: all five modes (Auto, Cool, Heat, Dry, Fan only), with none of the Home app limits.
  The colour of the page follows the mode
- **Fan** tile: Auto, Quiet, Low, Medium, High
- **Economy** tile: tap to turn it on or off
- **Schedule** tile: shows the next event and opens the weekly schedule
- Louver tiles (swing, move one step), only when the optional features are enabled
- Banner offering to enable a feature found by auto-detection
- Warnings when the bus is not connected or the unit reports an error
- Refreshes every 2 seconds, so changes from HomeKit or the wired remote are shown too
- Follows the light/dark theme of the device
- The **gear** at the top right opens Settings. On every other page the **arrow** at the top left goes back

### Timers and weekly schedule

<p align="center">
  <img src="docs/images/web-timer.png" width="260" alt="On and off timers">
  <img src="docs/images/web-schedule.png" width="260" alt="Weekly schedule">
  <img src="docs/images/web-schedule-edit.png" width="260" alt="Editing a time of the weekly schedule">
</p>

**Timers** (clock button on the control page): *Turn off in* and *Turn on in*, in 30 minute steps up to
24 hours. They run once and can be used together. When the unit is turned on by a timer it uses its
last mode and temperature.

**Weekly schedule**: up to 28 times, each with its own days, that

- **turn on** the unit with a mode, a temperature and, if you want, a fan speed;
- **turn off** the unit;
- **change the temperature** only (set back). This never turns the unit on: it is ignored if the unit is
  off, in Dry or in Fan only.

**Days off** skip the schedule once on the chosen days, starting from today; then it resumes by itself.
The switch at the top stops the whole schedule and keeps the times.

Good to know:

- Timers and schedule run **on the Atom** and send the same commands as the web page. They are not
  written to the wired remote and are not shown in the Home app. If you use the timers of the wired
  remote, turn them off there: otherwise both apply.
- The schedule needs the time, taken from the internet (NTP). After a power cut it stays paused until the
  time is known; once known, it keeps running even if the internet goes down. Timers also work without it.
- Check the **time zone** in Settings (default: Central Europe). Daylight saving time is automatic.
- An event missed by up to 10 minutes (restart, firmware update, bus not connected) runs as soon as
  possible. After that it is **skipped**, never run late. A timer that is running survives a restart if the time was known.
- Every automatic command is checked on the bus and repeated up to twice if the unit did not follow it.
  If someone uses HomeKit or the web page in the meantime, their command wins.
- Everything is written to the event log.

### Settings page

<p align="center"><img src="docs/images/web-settings.png" width="280" alt="Settings page"></p>

- **Language** of the web pages and of the HomeKit names: English, Italian, Spanish, German or French.
  Until you choose one, the web pages follow the language of the browser. The event log and the status page
  are in Italian or English only
- **Time zone** used by the weekly schedule and the event log
- **HomeKit**: pairing status (paired Apple devices and active connections), QR code and pairing code,
  *Add to Home* button, change the pairing code (or generate a random one), *Remove HomeKit pairing*
- **Optional features**: enable or disable each feature; a *detected* tag shows the ones seen on the bus
- **WiFi**: saved networks, add and remove
- **Password** of the web pages and of the hotspot: it asks for the current one and signs out the other devices.
  If the hotspot is open, it takes the new password the next time it opens
- **Auto-detection**: on/off, and *Reset detections* to forget what was detected or dismissed
- **Diagnostics**: log of unknown bits
- Links to the status page and firmware update, log out, installed version

### Install it as an app on iPhone

1. Open `http://<atom-ip>:8080/` in **Safari** and sign in.
2. Tap **Share → Add to Home Screen**.

The icon **A/C** (or *Clima* in Italian) opens the page full screen like a native app.
On Android use Chrome → menu → *Add to Home screen*.
The icon changed in v2.3.0: if you installed the web app before, remove it and add it again to see the new one.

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
| `swing` | `0`, `1` (only with the *Louver swing* feature) |
| `step` | `1` (only with the *Louver step* feature) |

Pairing endpoints (same cookie): `GET /api/pairing` (status, code, setup payload), `GET /api/qr.svg`,
`POST /api/pairing` with `code=12345678` or `unpair=1`.

Timers and schedule (same cookie): `POST /api/timer` with `on=<minutes>` and/or `off=<minutes>` (`0` cancels,
max 1440); `GET /api/schedule`; `POST /api/schedule` with `on=0|1`, `items=...` (whole list, format in
[`include/schedule.h`](include/schedule.h)) and `skip=<bit mask of weekdays, 1 = Monday>`.
`/api/state` also returns `clock`, `timer` (seconds left) and `week` (next event).

WiFi endpoints: `GET /api/wifi` (state, saved and visible networks, never the passwords) and `POST /api/wifi` with
`ssid=<name>&pwd=<password>`, `remove=<name>` or `scan=1`. From the hotspot a network is saved only after a successful
connection: otherwise `rejected` has its name and `error` the reason.

`POST /api/password` with `cur=<current>&new=<new>` changes the password and returns a new cookie.

Settings endpoints (same cookie): `POST /api/feature` with `f=swing|louver&on=0|1` (restarts the Atom)
or `f=...&dismiss=1`, and `POST /api/settings` with `autodet=0|1`, `diag=0|1`, `reset=1`,
`tz=<POSIX time zone>`.
`/api/state` also returns `swing`, `autodet`, `diag` and the `feat` object with each feature's state,
`fw` (firmware version) and `id` (MAC address of the board, 12 hexadecimal digits).

> The web pages use plain HTTP on your local network. Do not expose port 8080 to the internet;
> for remote access use a VPN such as Tailscale or WireGuard.

---

## 7. Updating the firmware

### From the browser (recommended)

1. Download `firmware.bin` from the [Releases](https://github.com/FOSV/Fuji-Atom-Interface/releases) page.
2. Open `http://<atom-ip>:8080/update` (or **Settings → Firmware update**).
3. Choose `firmware.bin` and tap **Update firmware**.
4. The Atom restarts by itself; after about 15 seconds the page reloads and shows the new version.

WiFi, HomeKit pairing, password, language, schedule and feature settings are kept.

**An update never requires pairing again.** While the Atom restarts and the home hub (HomePod or
Apple TV) reconnects, the Home app can show *No Response* for 1–2 minutes: this is normal,
**do not remove the accessory**, or rooms, scenes and automations are lost. If it lasts longer, close
and reopen the Home app, then check the HomeKit section of the Settings page. The page refuses `firmware.factory.bin` and files
that are not ESP32 firmware. If the upload fails, the Atom keeps running the previous firmware.

### Other way

- **USB, keeping the settings**: without *Erase Flash*, flash two files: `boot_app0.bin` at `0xe000` (from the
  [Arduino core](https://github.com/espressif/arduino-esp32/blob/master/tools/partitions/boot_app0.bin)) and `firmware.bin` at `0x10000`.
- **USB, from scratch**: flash `firmware.factory.bin` at `0x0` as in step 1. It also covers the area of the settings:
  WiFi, password, schedule and HomeKit pairing are lost, even without *Erase Flash*.

HomeSpan's own OTA (Arduino IDE / espota) is disabled since v2.1.1 to save resources: use the web page.

---

## 8. Reference: serial commands, button, LED

### Serial commands (115200 baud)

| Command | Action |
|---|---|
| `W` | Add a WiFi network (restarts) |
| `A` | Restart with the hotspot open |
| `X` | Erase all the WiFi networks (restarts) |
| `S <8 digits>` | Set the HomeKit pairing code (the web page cannot show a code set this way) |
| `@P <password>` | Set the password of the web pages and of the hotspot (8 to 63 characters) and sign out every device |
| `@L en` / `it` / `es` / `de` / `fr` | Set the language of HomeKit names and web pages (restarts) |
| `@F` | Show optional features, auto-detection and diagnostics |
| `@F swing 1` / `@F louver 0` | Enable/disable an optional feature (restarts) |
| `@F auto 1` / `@F diag 0` | Auto-detection / diagnostic log of unknown bits on or off |
| `U` | Unpair from HomeKit |
| `R` | Restart |
| `F` | Factory reset: erase WiFi and HomeKit pairing |
| `E` | Erase **all** stored data (also web password, language and features) |
| `?` | List all commands |

### Button (Command Mode)

Hold the button for 3 s until the LED flashes rapidly, release, then short-press to choose the action
(the LED blinks the action number) and hold 3 s again to run it:

| Blinks | Action |
|---|---|
| 1 | Exit |
| 2 | Restart |
| 3 | Restart with the hotspot `FujiAtom-XXXX` open |
| 4 | Unpair from HomeKit |
| 5 | Erase all the WiFi networks |

Holding the button for **10 seconds** performs a factory reset (WiFi and pairing).

### LED

| Pattern | Meaning |
|---|---|
| 1 blink every 3 s | No WiFi network saved, hotspot open |
| On 1 s / off 1 s | Looking for the saved WiFi networks (the hotspot may be open) |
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
pio run -e m5stack-atom-matter -t upload    # Atom Lite, Matter instead of HomeKit (beta)
pio run -e m5stack-atoms3-matter -t upload  # AtomS3 Lite, same (never run on a real one)
pio device monitor                     # serial monitor
```

The web pages are in `include/web_pages.h`. The build compresses them with `tools/gen_pages.py`.
The browser keeps the pages and asks the Atom only for the data. After a firmware update or a language change they reload by themselves.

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
| `DEFAULT_LANG` | `"en"` | Language of a new device (`"en"`, `"it"`, `"es"`, `"de"` or `"fr"`) |
| `TIMEZONE` | Central Europe | Default time zone (POSIX), can be changed in Settings |
| `WEB_PORT` | 8080 | Port of the control and update pages |
| `WEB_DEFAULT_PASS` | `"fujiatom"` | Password of the web pages and of the hotspot on a new device |
| `WIFI_SSID`, `WIFI_PASSWORD`, `PAIRING_CODE` | not set | Optional hard-coded credentials |

### Project layout

```
Firmware/
├── platformio.ini
├── include/
│   ├── config.h        build options
│   ├── link_homekit.h  HomeKit services and pairing
│   ├── link_matter.h   Matter devices and pairing
│   ├── web_pages.h     HTML/CSS/JS of the web pages
│   ├── patient_web_server.h  web server that ignores idle connections
│   ├── wifi_manager.h saved networks, automatic hotspot
│   ├── wifi_known.h   list of saved networks
│   ├── schedule.h      weekly schedule: format and date logic
│   └── web_icons.h     web app icons (generated)
├── lib/
│   └── FujiHeatPump/   bus protocol library (bundled, with a frame hook)
├── src/
│   └── main.cpp        bus task, optional features, timers, web server
├── test/host/          tests of the schedule, of the WiFi and of the bus library that run on a computer
├── test/qemu/          Matter build in the emulator
├── tools/
│   ├── gen_pages.py    compresses the web pages at every build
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
- A hook in the bundled FujiHeatPump library passes every bus frame to the firmware, which uses it
  for feature auto-detection and for the diagnostic log. Detection only reads frames, it never sends.
- Language, web password, session token and feature settings are stored in NVS and survive firmware updates.

### Self-recovery

The ESP32 can keep only 16 network sockets open. HomeKit hubs and iPhones keep connections open,
and a device that leaves the network without closing them would leave sockets occupied forever:
after some hours no new connection could be accepted, so the web pages and HomeKit stop answering
while the Atom still replies to ping. The firmware prevents and recovers from this:

- **TCP keepalive** on every socket: connections to devices that disappeared are closed within about 2 minutes.
- **Socket check** every 10 seconds: if (almost) all sockets stay in use for one minute, the Atom restarts.
- **Memory check**: restart if free memory gets critically low.
- **Watchdog**: restart if the main loop hangs for 30 seconds.
- The web page polls the state only while it is visible.

The status page shows uptime, **reason of the last restart**, free memory and open sockets, so a
problem can be diagnosed afterwards.

---

## 10. Troubleshooting

| Problem | What to check |
|---|---|
| Web pages and HomeKit stop answering but ping works | Fixed in v2.1.2 (see [Self-recovery](#self-recovery)). If it still happens, check *Last restart* and *Open sockets* on the status page and open an issue |
| *Fuji bus: NOT connected* on the status page | Wiring (red/white/black), unit powered, Master/Slave setting vs. the remote's DIP-Switch. Set `FUJI_DEBUG true` and look for `<--` / `-->` frames on the serial monitor |
| *No Response* in the Home app right after an update | Normal for 1–2 minutes while the Atom restarts: do not remove the accessory. Then check the HomeKit section of the Settings page |
| The Home app rejects the pairing code | The Atom may still be paired with an old home: send `U` on the serial monitor, or remove the accessory from the Home app first |
| The Home app still shows old controls after an update | Remove the accessory from the Home app and add it again |
| The web page keeps asking for the password | The password was changed: sign in again |
| `E (xxx) gpio: ... input-only pad has no internal PU` at boot | Harmless: GPIO39 has no internal pull-up, the Atom has an external one |
| The weekly schedule does not run | Open its page: it says if the Atom does not know the time (it needs internet access to `pool.ntp.org`) or if the time zone is wrong. Then check the event log on the status page |
| Forgot the web password | Set a new one with `@P` on the serial monitor |
| A louver control does nothing | Your unit may not support it, or uses a different bit: disable the feature in Settings and, if you can, share a diagnostic log |
| Web app icon stops working | The Atom got a new IP address: reserve a fixed IP in the router and add the web app again |

---

## 11. Credits and licenses

- [HomeSpan](https://github.com/HomeSpan/HomeSpan) by Gregg E. Berman, MIT License
- [FujiHeatPump](https://github.com/unreality/FujiHeatPump) and [FujiHK](https://github.com/unreality/FujiHK) by Raal Goff, MIT License.
  FujiHeatPump is bundled in `lib/` with a small addition (frame hook), see its README.
  This firmware is inspired by FujiHK and rewritten for HomeSpan 2.x.
- Firmware for the [Fuji-Atom Interface](../README.md) by FOSV.
