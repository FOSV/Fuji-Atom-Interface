# Fuji-Atom firmware

[Matter](https://csa-iot.org/all-solutions/matter/) firmware for the **Fuji-Atom Interface** (Atom Lite + 3-wire bus transceiver).
The Atom pairs directly with Apple Home, Alexa and the other Matter systems, also with more than one at the same time,
and has a web app that works from any browser, without cloud or bridges.

<p align="center">
  <img src="docs/images/web-screens-v3.4.4.png" alt="Web app in light and dark mode: controls with the chart of today, compact controls, timer, weekly schedule, editing a time, history of a day, history of a year, settings" width="900">
</p>

**Features**

- Matter accessory for Apple Home, Alexa, Google Home, SmartThings and Home Assistant, paired with a QR code
- All indoor unit modes: Auto, Cool, Heat, Dry, Fan only; 4 fan speeds plus Auto; Economy
- Web control page for any browser, installable as a web app on iPhone and Android
- On/off timers and weekly schedule with temperature changes and days off, run by the Atom itself
- History of the last 12 months: room temperature and running hours, with CSV download
- Setup from the phone, over a hotspot; up to 5 saved WiFi networks
- Firmware update from the browser (no PlatformIO or Arduino IDE needed)
- Status page with an event log
- English, Italian, Spanish, German and French web pages
- Two-way sync: changes made from the wired remote show up in the apps and on the web page
- Optional louver controls (swing, louver step) for units that support them, enabled by hand or
  suggested by passive auto-detection (experimental)

| What | Tested |
|---|---|
| Atom Lite with the [first prototype](../Previous_versions/README.md#the-first-prototype) of the board on a ducted unit, wired remote as master | ✅ |
| Apple Home (type *Thermostat*) and web app | ✅ |
| Alexa (types *Thermostat* and *Air conditioner*) | ✅ |
| Matter library of Home Assistant | Only with an emulated Atom |
| Google Home, SmartThings | Not tested |
| Atom as Master on the bus | Only with a simulated unit |
| Room temperature in half degrees | ✅ |
| Technical pause, filter and error notices | Only with a simulated unit |
| Louver controls | Not tested: no unit with louvers available |
| AtomS3 Lite | Not tested on a real one, only an emulator |

> **Coming from v2.x?** The HomeKit version ends with v2.3.0: see [Updating from v2.x](#updating-from-v2x).

---

## Contents

1. [Flash the firmware (first time)](#1-flash-the-firmware-first-time)
2. [First setup: WiFi and password](#2-first-setup-wifi-and-password)
3. [Connect the Atom to the indoor unit](#3-connect-the-atom-to-the-indoor-unit)
4. [Pair it with your apps](#4-pair-it-with-your-apps)
5. [What the apps show](#5-what-the-apps-show)
6. [Web interface](#6-web-interface)
7. [Updating the firmware](#7-updating-the-firmware)
8. [Reference: button, LED, serial commands](#8-reference-button-led-serial-commands)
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
| `firmware-atoms3.factory.bin`, `firmware-atoms3.bin` | Same files for the AtomS3 Lite (untested on a real one) |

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

## 2. First setup: WiFi and password

1. Power the Atom. Without a saved network it opens the hotspot **`FujiAtom-XXXX`** within a few seconds.
2. Join it with your phone. The password is the one of the web pages: **`fujiatom`** until you change it.
3. The WiFi page opens by itself. If it does not, open `http://10.47.80.1:8080/wifi`.
4. Choose your network, type its password and tap **Connect**. The Atom uses 2.4 GHz WiFi only.
   The network is saved only if the connection works: with a wrong password the page tells you and nothing is saved.
5. When it is connected, the page shows the new address of the Atom and the hotspot closes by itself.

Then open **Settings** on the web page and change the password: `fujiatom` is public, and it also opens the hotspot.
Choose the language there too.

<p align="center"><img src="docs/images/web-wifi.png" width="300" alt="WiFi page"></p>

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
  power of the unit off and on, or [use the button](#8-reference-button-led-serial-commands).
- The control page and the firmware update also work from the hotspot, at `http://10.47.80.1:8080/`, with the usual sign in.
- If your web password was set before v3.0.0 and has fewer than 8 characters, the hotspot uses `fujiatom`
  and the WiFi page asks for your web password too.

> Tip: give the Atom a **fixed IP address** (DHCP reservation) in your router. The web pages and
> the web app icon use that address.

---

## 3. Connect the Atom to the indoor unit

Follow the [Connection](../README.md#connection) section of the main README for wiring and safety.

**Turn the indoor unit off at the breaker** before connecting anything, then connect
red → 12V, white → LIN, black → GND, and power the unit back on.

The firmware runs as **Slave** by default, which is the recommended setup:
the wired remote stays **Master** (its DIP-Switch 1-No.2 = OFF).
Without a wired remote, or with one set as Slave (DIP-Switch 1-No.2 = ON), the Atom must be the **Master**: choose it in
**Settings → Advanced settings → Connection to the air conditioner**. The Atom restarts. If the bus does not connect
within a minute, turn the power of the indoor unit off and on. Never set two Masters.

> The Master role was tested only with a simulated unit. Without a wired remote the room temperature may be missing.
> If you try it on a real unit, please open an issue with the result.

To check that the bus works, open `http://<atom-ip>:8080/status`: the **Fuji bus** row must say *connected*.

---

## 4. Pair it with your apps

You need a Matter controller at home for each system: a HomePod or Apple TV, an Echo, a Nest Hub, a SmartThings hub or Home Assistant.
The phone must be on the same network as the Atom, and IPv6 must not be blocked on it.

1. Choose the [device type](#device-type) and turn on *Dry* and *Economy*, if you want them, in
   **Settings → Advanced settings → Matter options**, **before pairing**.
2. Open `http://<atom-ip>:8080/settings`: **Home and voice assistants** shows a QR code and an 11 digit code, random and
   different for each Atom.
3. In the app choose to add a Matter device, then scan the QR code or type the digits.
4. The app warns that the accessory is **not certified** (it uses the test vendor id `0xFFF1`): go on anyway.
   Google Home may ask to register the test product in its developer console first.

<p align="center"><img src="docs/images/web-pairing-page.png" width="300" alt="Matter pairing in the Settings page"></p>

- **More systems**: tap **Add another system** and use the same code. Pairing stays open for 15 minutes.
- **Remove all Matter pairings**, in the same *Matter options*, restarts the Atom, ready to be paired again. WiFi and settings are not touched.
- A firmware update or a language change does not require pairing again.

---

## 5. What the apps show

### Device type

**Settings → Advanced settings → Matter options** chooses how the unit appears. It applies to all the apps. After a change remove the
accessory from every app and pair it again.

- **Thermostat** (default), recommended for **Apple Home**: a thermostat and a separate fan.
- **Air conditioner**, recommended for **Alexa**, which shows every part as a separate device: a single device with on/off,
  mode, setpoint and fan. In Apple Home the *Auto* mode of this type [becomes Cool](https://developer.apple.com/forums/thread/851099).

| Device | Controls |
|---|---|
| Thermostat, or air conditioner with the fan | Off, Heat, Cool, Auto, setpoint 16-30 °C, room temperature. Fan only and Dry in the apps that support them |
| Fan (part of the air conditioner with that type) | Auto and 4 speeds: 25 % Quiet, 50 % Low, 75 % Medium, 100 % High. Rocking, only with the *Louver swing* feature |
| Dry (optional) | Outlet, enabled in *Matter options* |
| Economy (optional) | Outlet, enabled in *Matter options* |
| Louver step (optional) | Momentary outlet, only with the *Louver step* feature |

### Behaviour in detail

- **Apple Home and the optional outlets**: Home does not see parts added after pairing, and gives them generic names.
  Change name and icon in the accessory settings of Home: an outlet can be shown as an outlet, a light or a fan.
- **Fan only and Dry**: Apple Home has no such modes. With the unit off, turning the fan on starts *Fan only*.
  For Dry use its outlet or the web page. Turning the Dry outlet off turns the unit off.
- Turning the fan off stops the unit only in *Fan only*; in the other modes the command is ignored and the app goes
  back to the real state, so the unit is never turned off by mistake.
- **Single setpoint**: the Fuji unit has one target temperature, so in Auto the heating and the cooling one are always equal.
- **Hold-off after a command**: the indoor unit applies a change a few seconds after receiving it. For 6 seconds after a
  command the state read from the bus is ignored, otherwise the controls would jump back to the old value
  (`HK_HOLDOFF_MS` in `config.h`).
- What Matter or an app does not offer is always available from the web app and the HTTP API.

### Optional louver features (experimental)

Not every indoor unit has movable louvers, and the 3-wire bus does not tell which functions a unit
supports (the DIP-Switches of the wired remote are not sent on the bus either). For this reason the
louver controls are **optional features**, off by default:

| Feature | Matter apps | Web page | What it does |
|---|---|---|---|
| **Louver swing** | *Rocking* (oscillation) of the fan, in the apps that show it | *Swing* switch | Continuous louver swing on/off (state is read back from the bus) |
| **Louver step** | *Louver step* outlet | *Move louvers* button | Moves the louvers one step, like the button on the wired remote. The outlet turns itself off after one second |

The bus only offers *swing on/off* and *one step*: there is no absolute louver position and the
current position is not reported, so it cannot be shown. Only one swing bit is known, so units with
separate vertical and horizontal swing may only react on one axis. Since v3.4.4 a command from the Atom leaves the
horizontal swing as it is, before it could turn it off (not tested on a unit that has it).

There are two ways to turn them on, and you can use both:

- **By hand**: in *Settings → Advanced settings → Optional features* (or with the serial command `@F swing 1`, `@F louver 1`).
- **Auto-detection** (on by default): the firmware **only listens** to the bus and never sends anything
  to test the unit. When it sees the wired remote or the unit use a feature that is not enabled
  (for example you press the swing button on the remote), the feature is marked as *detected* and the
  bell of the web page shows a notice. **Enable** opens *Optional features*, where you turn it on, **Not now** dismisses it; nothing is
  enabled without your confirmation.
  Up to v3.3.0 a restart in the middle of a bus message could cause a false detection: *Advanced settings → Reset detections* clears it.

<p align="center">
  <img src="docs/images/web-notifications.png" width="300" alt="Notifications, with a new feature detected">
</p>

Enabling or disabling a feature restarts the Atom (about 10 seconds), because the Matter parts are
created at boot. If an app does not show the new controls, remove the accessory and add it again.

> These features could not be tested on a unit with louvers. If you try them, please open an issue
> with the result.

### Help decode more features

Several bits of the bus frames are still unknown, or known only from other projects. Turn on *Settings → Advanced settings → Diagnostics → Log unknown bits*
(or `@F diag 1`), then use the wired remote (for example the horizontal louver button). Every time one
of these bits changes, or a frame of another type (error codes, functions, zones) arrives, the full frame is written to the event log on `http://<atom-ip>:8080/status` and to the
serial monitor. Sharing that log in an issue helps adding new features.

---

## 6. Web interface

| Address | Content |
|---|---|
| `http://<atom-ip>:8080/` | **Controls** |
| `http://<atom-ip>:8080/schedule` | **Weekly schedule** |
| `http://<atom-ip>:8080/history` | **History**: temperature and running hours of the last 12 months |
| `http://<atom-ip>:8080/settings` | **Settings**: language, time zone, Matter, WiFi, password, [advanced settings](#advanced-settings) |
| `http://<atom-ip>:8080/wifi` | **WiFi networks** |
| `http://<atom-ip>:8080/update` | **Firmware update** |
| `http://<atom-ip>:8080/status` | **Status page** and event log |

All the pages ask for the password.

<p align="center">
  <img src="docs/images/web-control-light.png" width="260" alt="Control page with the chart of today">
  <img src="docs/images/web-control-dark.png" width="260" alt="Control page in the compact view, dark mode">
</p>

### Login

The first time, a login page asks for the web password (default `fujiatom`, change it in Settings).
The device stays signed in for one year. Changing the password signs out every device.
**Log out** is in the Settings page.
Wrong passwords are slowed down by one second per attempt.

### Control page

- Mode in use, room temperature, **timer** and **power** buttons
- Dial with the target temperature and − / +. It is disabled when the unit is off and in Dry and Fan only
- **Mode** tile: all five modes (Auto, Cool, Heat, Dry, Fan only), with none of the limits of the apps.
  The colour of the page follows the mode
- **Fan** tile: Auto (the A between two arrows of the wired remote), Quiet, Low, Medium, High
- **Economy** tile: tap to turn it on or off
- **Schedule** tile: shows the next event and opens the weekly schedule
- **Today** tile: chart of the room temperature and of the running time of today. The text above it gives the lowest and the
  highest half-hour average, in half degrees, and how long the unit has been on today. Tap it to open the [history](#history).
  The chart can be hidden in Settings: a *History* button stays in its place, as in the dark picture above
- Louver tiles (swing, move one step), only when the optional features are enabled
- **Warning lights** below the dial, as on the dashboard of a car: unit error (red), technical pause and filter to be cleaned
  (orange). They are grey when there is nothing to report. Tap them to open the notifications.
  When the bus is not connected or the Atom does not answer, a message takes their place
- **Bell**: number of notices, red for a fault. It opens the list with the details: the notices above, with the error code
  and its meaning (see [Error codes](#error-codes)), and the features found by auto-detection, with the buttons to enable or dismiss them. A notice goes away when its cause ends
- Refreshes every 2 seconds, so changes from the apps or the wired remote are shown too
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
  written to the wired remote and are not shown in the apps. If you use the timers of the wired
  remote, turn them off there: otherwise both apply.
- The schedule needs the time, taken from the internet (NTP). After a power cut it stays paused until the
  time is known; once known, it keeps running even if the internet goes down. Timers also work without it.
- Check the **time zone** in Settings (default: Central Europe). Daylight saving time is automatic.
- An event missed by up to 10 minutes (restart, firmware update, bus not connected) runs as soon as
  possible. After that it is **skipped**, never run late. A timer that is running survives a restart if the time was known.
- Every automatic command is checked on the bus and repeated up to twice if the unit did not follow it.
  If someone uses an app or the web page in the meantime, their command wins.
- Everything is written to the event log.

### History

> New in v3.1. Tested on an Atom Lite connected to a real unit; not on a real AtomS3 Lite.
> The pictures show simulated data.

<p align="center">
  <img src="docs/images/web-history-day.png" width="260" alt="History of one day">
  <img src="docs/images/web-history-month.png" width="260" alt="History of one month">
  <img src="docs/images/web-history-year.png" width="260" alt="History of the last 12 months">
</p>

The Atom records the room temperature and the state of the air conditioner. The page has four views: day, week, month and
year. Slide a finger on the chart to read the temperature, mode, set temperature, fan speed and Economy at that time.
**CSV** downloads all the data.

| Period | Detail |
|---|---|
| This week and the previous one (from Monday) | one value per minute |
| This month and the previous one | one value every half hour |
| Rest of the last 12 months | one value per hour |

Good to know:

- The wired remote measures the room temperature and sends it in steps of half a degree. The history
  keeps them since v3.4.4; older data stays, in whole degrees. Other decimals are averages. In the day view the line is
  the average of the hour around each minute; the cursor and the CSV give the value received.
- When a half hour or an hour has more than one mode or fan speed, only the one used longest is kept.
- Running hours are the time the unit was on, not the energy it used.
- Recording needs the time from the internet (NTP) and the bus connected. Otherwise the chart has a gap.
- A power cut loses at most the last 10 minutes or so, besides the time without power.
- The history survives restarts and firmware updates. *Erase Flash* over USB deletes it.
- When the space is full, the oldest data is deleted first. With a very unstable temperature the values per minute can cover
  less than two weeks: the chart then shows the half hours.

### Settings page

<p align="center">
  <img src="docs/images/web-settings-menu.png" width="260" alt="Settings menu">
  <img src="docs/images/web-advanced-bus.png" width="260" alt="Advanced settings: connection to the air conditioner">
</p>

- **General**
  - Language of the web pages: English, Italian, Spanish, German or French. Until you choose one, the web pages follow the
    language of the browser. The status page and the event log are always in English
  - Time zone used by the weekly schedule and the event log
  - Show or hide the chart of today. Each phone or computer has its own choice, kept for one year in a cookie.
    Safari and the app on the Home Screen of the iPhone count as two devices
- **WiFi**: saved networks, add and remove
- **Home and voice assistants**: pairing status and paired systems, QR code and pairing code, *Add another system*
- **Password** of the web pages and of the hotspot: it asks for the current one and signs out the other devices.
  If the hotspot is open, it takes the new password the next time it opens
- **Advanced settings**, **Firmware update**, **Status and event log**, **Log out**

### Advanced settings

The options that can stop the Atom from working, or require a new pairing, ask for the web password again, so they are not
changed by mistake. They stay open for 10 minutes on that device.

- **Connection to the air conditioner**: state of the bus, wired remote heard on it, and [role of the Atom](#3-connect-the-atom-to-the-indoor-unit)
- **Optional features**: enable or disable each feature; a *detected* tag shows the ones seen on the bus.
  Auto-detection on/off, and *Reset detections* to forget what was detected or dismissed
- **Matter options**: device type, *Dry* and *Economy* outlets, *Remove all Matter pairings*
- **Diagnostics**: log of unknown bits, and the last **firmware crash** with a button to download its report.
  The report is a copy of part of the memory: it may contain private data such as the WiFi password, so do not publish it.
  To read it you need the `firmware.elf` of the same version, attached to the release. Tested only with crashes forced in an emulator
- **Restart the Atom**, after a confirmation. The air conditioner stays as it is

### Install it as an app on iPhone

1. Open `http://<atom-ip>:8080/` in **Safari** and sign in.
2. Tap **Share → Add to Home Screen**.

The icon **A/C** (or *Clima* in Italian) opens the page full screen like a native app.
On Android use Chrome → menu → *Add to Home screen*.
The icon changed in v2.3.0: if you installed the web app before, remove it and add it again to see the new one.

<p align="center"><img src="docs/images/icon.png" width="96" alt="Web app icon"></p>

### Status page

`http://<atom-ip>:8080/status` shows firmware version, uptime, reason of the last restart, free memory, Matter state, the
air conditioner state (bus connection, mode, setpoint, room temperature, fan, Economy, error code, technical pause, filter) and a log of the
last events with date and time. **Copy log** copies all the lines, for example to paste them in an issue. The page does not
refresh by itself: use the button at the top right. Since v3.3.1 it looks like the other pages and is always in English.

The half degree, the technical pause (defrost, oil recovery), the filter notice and the error code are read since v3.3.0. Their
position in the frames comes from [esphome-fujitsu-halcyon](https://github.com/Omniflux/esphome-fujitsu-halcyon). The half
degree is confirmed on a real unit, the others are **still to be confirmed**: see [`include/bus_info.h`](include/bus_info.h). The meaning of the
error code is shown only in the list of the notifications: see below.

### Error codes

Since v3.4.5 the notification of a unit error also explains the code, in the language of the web app. The 44 codes come from the
installation manual of the Fujitsu ARYG30LMLE, the twin of the Fuji Electric RDG30LMLE. Some descriptions are clearer
than the official ones, and the translations are ours: to repair the unit use its service manual.

- A code that is not in the table is shown as it is, with a note.
- On units older than the G series the codes from 11 to 38 have another meaning. The Atom cannot tell the series, so a line
  below the description says it.
- The descriptions are tested **only with a simulated unit**: no real error has been read yet.

### HTTP API

Home Assistant users do not need to call it by hand: the
[Fuji-Atom integration](../custom_components/fuji_atom/README.md) does it.

The control page uses a small JSON API that you can also call from scripts or iOS Shortcuts
(it needs the session cookie, which you get by posting the password to `/login`).

```bash
# sign in once and keep the cookie
curl -c cookie.txt -d "p=yourpassword" http://<atom-ip>:8080/login

# read the state
curl -b cookie.txt http://<atom-ip>:8080/api/state
# {"bound":true,"on":true,"mode":"cool","temp":24,"room":27,"fan":"low","eco":false,"error":0,"errcode":"","standby":false,"filter":false}

# send commands (any combination)
curl -b cookie.txt -d "mode=cool&temp=25&fan=quiet" http://<atom-ip>:8080/api/set
```

In the answer `error` is 0 or 1, `errcode` is the code shown by the wired remote (empty if there is none, or if it was not
received), `standby` the technical pause and `filter` the filter to be cleaned.

| Parameter | Values |
|---|---|
| `power` | `0`, `1` |
| `mode` | `auto`, `cool`, `heat`, `dry`, `fan` (also turns the unit on) |
| `temp` | 16–30 |
| `fan` | `auto`, `quiet`, `low`, `med`, `high` |
| `eco` | `0`, `1` |
| `swing` | `0`, `1` (only with the *Louver swing* feature) |
| `step` | `1` (only with the *Louver step* feature) |

Matter endpoints (same cookie):

- `GET /api/pairing`: `kind` (`matter`), `state` (`wait`, `on`, `safe`, `fail`), `systems` (list), `paired`, `window`
  (seconds left to pair, 0 = closed), `code`, `payload`, `dry`, `eco`, `type`. `GET /api/qr.svg` is the QR code.
- `POST /api/pairing`: `open=1|0`, `newcode=1`, `unpair=1`, `dry=0|1`, `eco=0|1`, `type=thermostat|ac`, `retry=1` (leaves [safe mode](#self-recovery)).

Timers and schedule (same cookie): `POST /api/timer` with `on=<minutes>` and/or `off=<minutes>` (`0` cancels,
max 1440); `GET /api/schedule`; `POST /api/schedule` with `on=0|1`, `items=...` (whole list, format in
[`include/schedule.h`](include/schedule.h)) and `skip=<bit mask of weekdays, 1 = Monday>`.
`/api/state` also returns `clock`, `timer` (seconds left) and `week` (next event).

WiFi endpoints: `GET /api/wifi` (state, saved and visible networks, never the passwords) and `POST /api/wifi` with
`ssid=<name>&pwd=<password>`, `remove=<name>` or `scan=1`. From the hotspot a network is saved only after a successful
connection: otherwise `rejected` has its name and `error` the reason.

`POST /api/password` with `cur=<current>&new=<new>` changes the password and returns a new cookie.

Settings endpoints (same cookie): `POST /api/feature` with `f=swing|louver&on=0|1` (restarts the Atom)
or `f=...&dismiss=1`, and `POST /api/settings` with `autodet=0|1`, `diag=0|1`, `reset=1`, `today=0|1` (a cookie, only for who asks),
`tz=<POSIX time zone>`, `role=slave|master` (role on the bus, restarts the Atom).
`POST /api/advanced` with `p=<web password>` returns a second cookie, valid for 10 minutes. Without it these answer 403:
`role`, `on` of `/api/feature`, `type`, `dry`, `eco` and `unpair` of `/api/pairing`, `/api/crash`, `/api/restart`.
`POST /api/restart` restarts the Atom.
`/api/state` also returns `adv` (advanced settings open), `bus` (`role` of the Atom, `remote`: role of the wired remote heard, or empty), `swing`, `autodet`, `diag` and the `feat` object with each feature's state,
`fw` (firmware version) and `id` (MAC address of the board, 12 hexadecimal digits).

History endpoints (same cookie): `GET /api/today` (96 bytes: 48 half hours of today) and `GET /api/history` (all the data, binary, format in
[`include/history.h`](include/history.h)). `GET /api/crash` downloads the last crash report (404 if there is none); `/api/state` returns
its `size` and `time` in `crash`, or `null`.

The Atom announces itself on the network (mDNS) as `_fujiatom._tcp`, port 8080, with `id` and `fw` in the TXT record.

> The web pages use plain HTTP on your local network. Do not expose port 8080 to the internet;
> for remote access use a VPN such as Tailscale or WireGuard.

---

## 7. Updating the firmware

### From the browser (recommended)

1. Download `firmware.bin` from the [Releases](https://github.com/FOSV/Fuji-Atom-Interface/releases) page.
2. Open `http://<atom-ip>:8080/update` (or **Settings → Firmware update**).
3. Choose `firmware.bin` and tap **Update firmware**.
4. The Atom restarts by itself; after about 15 seconds the page reloads and shows the new version.

WiFi, Matter pairings, password, language, schedule and feature settings are kept.

**An update never requires pairing again.** While the Atom restarts and the home hub
reconnects, the apps can show *No Response* for 1–2 minutes: this is normal,
**do not remove the accessory**, or rooms, scenes and automations are lost. If it lasts longer, close
and reopen the app, then check *Home and voice assistants* in Settings. The page refuses `firmware.factory.bin` and files
that are not ESP32 firmware. If the upload fails, the Atom keeps running the previous firmware.

### Updating from v2.x

v3.0.0 replaces HomeKit with Matter, which also works with Apple Home.

1. Update from the browser as above, with `firmware.bin`. WiFi, password, language, schedule and features are kept.
2. Remove the old accessory from the Home app and [pair the Atom again](#4-pair-it-with-your-apps). Rooms, scenes and
   automations of the old accessory have to be made again.
3. The status page moved from port 80 to `http://<atom-ip>:8080/status`.

**AtomS3 Lite**: the partitions are different, so this update is only over USB, with `firmware-atoms3.factory.bin` at `0x0`.
All the settings are lost.

**Going back** (Atom Lite): upload the `firmware.bin` of [v2.3.0](https://github.com/FOSV/Fuji-Atom-Interface/releases/tag/v2.3.0)
from the same page. WiFi and settings are kept. *(Tried only in an emulator.)*

### Over USB

- **USB, keeping the settings**: without *Erase Flash*, flash two files: `boot_app0.bin` at `0xe000` (from the
  [Arduino core](https://github.com/espressif/arduino-esp32/blob/master/tools/partitions/boot_app0.bin)) and `firmware.bin` at `0x10000`.
- **USB, from scratch**: flash `firmware.factory.bin` at `0x0` as in step 1. It also covers the area of the settings:
  WiFi, password, schedule and Matter pairings are lost, even without *Erase Flash*.

---

## 8. Reference: button, LED, serial commands

### Button

| Hold for | LED | Action |
|---|---|---|
| 5 s | Blue | Restart with the hotspot `FujiAtom-XXXX` open |
| 15 s | Red | Remove the Matter pairings |

### LED

| LED | Meaning |
|---|---|
| Blue, blinking | Hotspot open |
| Red, blinking | No WiFi |
| Green, 2 blinks | Connected, not paired |
| Green, steady | All right; it turns off after 1 minute |
| Yellow, blinking | Matter not started, see the status page |

### Serial commands (115200 baud, with a newline)

| Command | Action |
|---|---|
| `s` | Status and pairing codes |
| `A` | Restart with the hotspot open |
| `U` | Remove the Matter pairings |
| `R` | Restart |
| `@P <password>` | Set the password of the web pages and of the hotspot (8 to 63 characters) and sign out every device |
| `@L en` / `it` / `es` / `de` / `fr` | Set the language (restarts) |
| `@F` | Show optional features, auto-detection and diagnostics |
| `@F swing 1` / `@F louver 0` | Enable/disable an optional feature (restarts) |
| `@F auto 1` / `@F diag 0` | Auto-detection / diagnostic log of unknown bits on or off |

---

## 9. Building from source

1. Install [VS Code](https://code.visualstudio.com/) with the [PlatformIO](https://platformio.org/) extension.
2. Open this `Firmware` folder.
3. Edit `include/config.h` if needed.
4. Build and upload:

```bash
pio run -e m5stack-atom -t upload      # Atom Lite
pio run -e m5stack-atoms3 -t upload    # AtomS3 Lite (never run on a real one)
pio device monitor                     # serial monitor
```

The web pages are in `include/web_pages.h`. The build compresses them with `tools/gen_pages.py`.
The browser keeps the pages and asks the Atom only for the data. After a firmware update or a language change they reload by themselves.

The build also leaves out about 300 KB of C++ exception tables of the precompiled libraries (`tools/trim_unwind.py`). Do not use `try`/`catch` in the C++ code: an exception would restart the Atom instead of reaching the `catch`.

The binaries are in `.pio/build/<env>/`: `firmware.bin` and `firmware.factory.bin`.

The project uses the [pioarduino](https://github.com/pioarduino/platform-espressif32) platform,
because the firmware needs Arduino-ESP32 core 3.x, which the official PlatformIO platform does not support.

### Build options (`include/config.h`)

| Option | Default | Description |
|---|---|---|
| `FUJI_SECONDARY` | `true` | Role of a new device: `true` = Atom Slave (recommended), `false` = Atom Master. It can be changed in Settings |
| `RX_PIN` / `TX_PIN` | 19 / 22 | Bus pins (AtomS3: 6 / 5) |
| `TEMP_MIN` / `TEMP_MAX` | 16 / 30 | Setpoint range |
| `HK_HOLDOFF_MS` | 6000 | Time the bus state is ignored after a command |
| `FUJI_DEBUG` | `false` | Print bus frames on the serial monitor |
| `DEFAULT_LANG` | `"en"` | Language of a new device (`"en"`, `"it"`, `"es"`, `"de"` or `"fr"`) |
| `TIMEZONE` | Central Europe | Default time zone (POSIX), can be changed in Settings |
| `WEB_PORT` | 8080 | Port of the control and update pages |
| `WEB_DEFAULT_PASS` | `"fujiatom"` | Password of the web pages and of the hotspot on a new device |
| `WIFI_SSID`, `WIFI_PASSWORD` | not set | Optional hard-coded credentials |

### Project layout

```
Firmware/
├── platformio.ini
├── partitions_8mb.csv  partitions of the AtomS3 Lite
├── include/
│   ├── config.h        build options
│   ├── link_matter.h   Matter devices and pairing
│   ├── web_pages.h     HTML/CSS/JS of the web pages
│   ├── patient_web_server.h  web server that ignores idle connections
│   ├── wifi_manager.h saved networks, automatic hotspot
│   ├── wifi_known.h   list of saved networks
│   ├── schedule.h      weekly schedule: format and date logic
│   ├── history.h       history: compressed format in the flash
│   └── web_icons.h     web app icons (generated)
├── lib/
│   └── FujiHeatPump/   bus protocol library (bundled, with a frame hook)
├── src/
│   ├── main.cpp        bus task, optional features, timers, web server
│   ├── matter_store.cpp  where Matter keeps the pairings
│   └── matter_trim.cpp   parts of the Matter library left out
├── test/host/          tests of the schedule, of the history, of the WiFi, of the bus library and of the other bus readings that run on a computer
├── test/qemu/          the firmware in the emulator
├── tools/
│   ├── gen_pages.py    compresses the web pages at every build
│   ├── trim_unwind.py  leaves out the C++ exception tables that are not used
│   └── icon_draw.py    draws the icon and regenerates web_icons.h
└── docs/images/        screenshots
```

### How it works inside

- A FreeRTOS task on core 0 talks to the 3-wire bus with the
  [FujiHeatPump](https://github.com/unreality/FujiHeatPump) library: it answers the frames of the
  indoor unit, sends pending commands and stores the latest state.
- Matter and the main loop use the same command queue and state as the web server (port 8080), so the apps, the web page
  and the wired remote always agree. Matter attributes are updated only when a value changes.
- The Matter pairings are in the `spiffs` partition, because the 20 KB of `nvs` are not enough for everything
  (`src/matter_store.cpp`).
- The history is in the second half of the 64 KB `coredump` partition (`include/history.h`), so the partitions do not change.
  The first half stays free for the crash report of ESP-IDF, about 23 KB in the emulator. A larger report would overwrite the
  first blocks of the history: they are found damaged and used again.
- A hook in the bundled FujiHeatPump library passes every bus frame to the firmware, which uses it
  for feature auto-detection and for the diagnostic log. Detection only reads frames, it never sends.
- Language, web password, session token and feature settings are stored in NVS and survive firmware updates.

### Self-recovery

The ESP32 can keep only 16 network sockets open, and a device that leaves the network without closing its connections
would keep them occupied forever. The firmware prevents this and recovers by itself from other problems:

- **TCP keepalive** on every socket: connections to devices that disappeared are closed within about 2 minutes.
- **Socket check** every 10 seconds: if (almost) all sockets stay in use for one minute, the Atom restarts.
- **Memory check**: restart if free memory gets critically low.
- **Watchdog**: restart if the main loop hangs for 30 seconds.
- **Safe mode**: after three crashes in a row the Atom starts without Matter. The web app keeps working, so another
  firmware can be installed without reaching the Atom.
- The web page polls the state only while it is visible.

The status page shows uptime, **reason of the last restart**, free memory and open sockets, so a
problem can be diagnosed afterwards.

---

## 10. Troubleshooting

| Problem | What to check |
|---|---|
| Web pages and apps stop answering but ping works | See *Last restart* and *Open sockets* on the status page and open an issue |
| *Fuji bus: NOT connected* on the status page | Wiring (red/white/black), unit powered, role of the Atom vs. the remote's DIP-Switch (*Advanced settings → Connection to the air conditioner*). Set `FUJI_DEBUG true` and look for `<--` / `-->` frames on the serial monitor |
| *No Response* in an app right after an update | Normal for 1–2 minutes while the Atom restarts: do not remove the accessory. Then check *Home and voice assistants* in Settings |
| The app does not find the Atom or pairing fails | Phone and Atom on the same network, IPv6 not blocked, a Matter controller at home. In Settings the pairing must be open: tap *Add another system* |
| *Dry* or *Economy* do not appear in Apple Home | Turn them on in *Matter options*, then remove the accessory from Home and pair it again |
| Alexa shows several devices | Choose the *Air conditioner* [device type](#device-type). *Dry* and *Economy* stay separate |
| The web page keeps asking for the password | The password was changed: sign in again |
| `E (xxx) gpio: ... input-only pad has no internal PU` at boot | Harmless: GPIO39 has no internal pull-up, the Atom has an external one |
| The weekly schedule does not run | Open its page: it says if the Atom does not know the time (it needs internet access to `pool.ntp.org`) or if the time zone is wrong. Then check the event log on the status page |
| Forgot the web password | Set a new one with `@P` on the serial monitor |
| A louver control does nothing | Your unit may not support it, or uses a different bit: disable the feature in *Advanced settings* and, if you can, share a diagnostic log |
| Web app icon stops working | The Atom got a new IP address: reserve a fixed IP in the router and add the web app again |

---

## 11. Credits and licenses

- [Matter](https://github.com/project-chip/connectedhomeip) and [ESP-Matter](https://github.com/espressif/esp-matter), Apache License 2.0
- [FujiHeatPump](https://github.com/unreality/FujiHeatPump) and [FujiHK](https://github.com/unreality/FujiHK) by Raal Goff, MIT License.
  FujiHeatPump is bundled in `lib/` with a small addition (frame hook), see its README.
  This firmware is inspired by FujiHK.
- Up to v2.3 the firmware was built on [HomeSpan](https://github.com/HomeSpan/HomeSpan) by Gregg E. Berman.
- Firmware for the [Fuji-Atom Interface](../README.md) by FOSV.
