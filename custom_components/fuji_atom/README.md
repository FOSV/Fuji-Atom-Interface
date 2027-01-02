# Fuji-Atom for Home Assistant

Custom integration that controls the air conditioner through the local API of the
[Fuji-Atom firmware](../../Firmware/README.md). No cloud and no MQTT broker: the Matter pairings
and the web pages keep working at the same time.

> **Status:** tested in Home Assistant 2026.10 with a *simulated* Atom that reproduces the firmware API, and with the
> firmware 3.4.0 running in an emulator with a simulated indoor unit.
> **Not tested yet with a real Atom or air conditioner.**

Requires Home Assistant **2026.10** or later. Use it with firmware **3.3.0** or later to have all the entities; it also
works with the older ones from 2.3.0 on. Updating the firmware keeps the same device and entities in Home Assistant.

## Install

### With HACS

[HACS](https://hacs.xyz) is the community store of Home Assistant: it installs the integration and tells you when there
is a new version. It must already be [installed](https://hacs.xyz/docs/use/).

1. Open **HACS**, then the **⋮** menu at the top right → **Custom repositories**.
2. Repository: `https://github.com/FOSV/Fuji-Atom-Interface`. Type: **Integration**. Press **Add**.
3. Search **Fuji-Atom** in HACS, open it and press **Download**.
4. Restart Home Assistant, then [add the Atom](#add-the-atom).

The versions listed by HACS are the releases of this repository, so they have the number of the **firmware**
(for example `v3.4.0`). The integration has its own number, shown in **Settings → Devices & services → Fuji-Atom**.
Updating it in HACS does not update the Atom: the firmware is updated from the Atom's web pages.

### By hand

1. Copy the `custom_components/fuji_atom` folder into the `custom_components` folder of your Home Assistant
   configuration (create it if it does not exist).
2. Restart Home Assistant.

### Add the Atom

1. Open **Settings → Devices & services**. The Atom should appear among the discovered devices; otherwise choose
   **Add integration → Fuji-Atom** and type its IP address.
2. Type the password of the Atom's web pages.

The *Matter* integration of Home Assistant is not needed: it exposes fewer functions than this one.

With firmware 2.3.0, Home Assistant may also offer the Atom as a *HomeKit Device*. Ignore it: that integration would
take the HomeKit pairing, which accepts one controller only.

## What you get

| Entity | Notes |
|---|---|
| Climate | Off, heat/cool (automatic), cool, heat, dry, fan only; 16–30 °C; fan auto, quiet, low, medium, high |
| Climate, *Eco* preset | Economy |
| Climate, swing | Only if *Louver swing* is enabled in the Atom's settings |
| Louver step button | Only if *Louver step* is enabled in the Atom's settings |
| On timer, off timer | Minutes left, 0 = not set. They run on the Atom |
| Weekly schedule | Switch for the whole schedule |
| Next scheduled event | Date and time, with action, mode and temperature as attributes |
| Room temperature | With history and statistics, in half degrees |
| Technical pause | The unit has stopped by itself for a while, usually to defrost. From firmware 3.3.0 |
| Filter | *To be cleaned* until the notice is reset from the wired remote. From firmware 3.3.0 |
| Unit error, error code | The code is the one on the display of the wired remote. From firmware 3.3.0, earlier only whether there is an error |
| Unit connection | Whether the Atom is talking to the unit |
| Feature auto-detection, diagnostic log | Disabled by default |

These stay on the Atom's web pages, linked from the device page: optional features, Matter pairing, language,
time zone and firmware update.

The state is read every 10 seconds, so a change made on the wired remote can take that long to appear.
A command is shown at once; if the unit does not apply it, the real value comes back at the next reading.

## Notices on the phone

An automation that tells you when the filter has to be cleaned. Choose the entity and your phone from the editor:
their names depend on your installation.

```yaml
triggers:
  - trigger: state
    entity_id: binary_sensor.fuji_atom_filter
    from: "off"
    to: "on"
actions:
  - action: notify.mobile_app_your_phone
    data:
      message: The air conditioner filter has to be cleaned.
```

Use `binary_sensor.fuji_atom_unit_error` in the same way for the errors.

## Weekly schedule from automations

The schedule is stored on the Atom and keeps running without Home Assistant. Two actions read and write it:

```yaml
action: fuji_atom.set_schedule
data:
  device_id: <your Atom>
  enabled: true
  events:            # whole list: it replaces the stored one (max 28)
    - days: [mon, tue, wed, thu, fri]
      time: "07:00"
      action: turn_on          # turn_on, turn_off or set_temperature
      mode: cool               # auto, cool, heat, dry, fan
      temperature: 25
      fan: quiet               # optional: unchanged, auto, quiet, low, medium, high
    - days: [mon, tue, wed, thu, fri]
      time: "23:00"
      action: turn_off
  skip_days: [mon]   # days to skip once
```

`enabled`, `events` and `skip_days` are independent: what you leave out stays as it is.
`fuji_atom.get_schedule` returns the same structure.

Use either this schedule or Home Assistant automations for the same job, not both.

## Tests

Python 3.14, from the root of the repository:

```bash
pip install -r tests/requirements.txt
PYTHONPATH=. pytest
```

`python tests/fake_atom.py` starts the simulated Atom on port 8080, to try the integration by hand.
