# Fuji-Atom for Home Assistant

Custom integration that controls the air conditioner through the local API of the
[Fuji-Atom firmware](../../Firmware/README.md). No cloud, no MQTT broker, and no change to the firmware:
the HomeKit pairing and the web pages keep working at the same time.

> **Status:** tested in Home Assistant 2026.10 with a *simulated* Atom that reproduces the firmware API, and with the
> Matter firmware 3.0.0-beta1 running in an emulator with a simulated indoor unit.
> **Not tested yet with a real Atom or air conditioner.**

Requires firmware **2.3.0** or later, HomeKit or Matter version. Changing between the two keeps the same
device and entities in Home Assistant.

## Install

1. Copy the `custom_components/fuji_atom` folder into the `custom_components` folder of your Home Assistant
   configuration (create it if it does not exist).
2. Restart Home Assistant.
3. Open **Settings → Devices & services**. The Atom should appear among the discovered devices; otherwise choose
   **Add integration → Fuji-Atom** and type its IP address.
4. Type the password of the Atom's web pages.

With the HomeKit firmware, Home Assistant may also offer the Atom as a *HomeKit Device* when it is not paired with Apple Home. Ignore it:
that integration would take the HomeKit pairing, which accepts one controller only.
With the Matter firmware the *Matter* integration is not needed: it exposes fewer functions than this one.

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
| Room temperature | With history and statistics |
| Unit connection, unit error, error code | Diagnostics |
| Feature auto-detection, diagnostic log | Disabled by default |

These stay on the Atom's web pages, linked from the device page: optional features, HomeKit pairing, language,
time zone and firmware update.

The state is read every 10 seconds, so a change made on the wired remote can take that long to appear.
A command is shown at once; if the unit does not apply it, the real value comes back at the next reading.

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
