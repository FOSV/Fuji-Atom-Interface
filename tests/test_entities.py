"""Entities and commands."""

from datetime import timedelta

import pytest

from custom_components.fuji_atom import coordinator as coordinator_module
from homeassistant.exceptions import HomeAssistantError
from homeassistant.helpers import entity_registry as er
from homeassistant.util import dt as dt_util


def ids(hass, entry):
    """Map the key of each entity to its entity_id."""
    registry = er.async_get(hass)
    return {
        e.unique_id.removeprefix(f"{entry.entry_id}_"): e.entity_id
        for e in er.async_entries_for_config_entry(registry, entry.entry_id)
    }


async def call(hass, entity_id, service, **data):
    await hass.services.async_call(
        entity_id.split(".")[0],
        service,
        {"entity_id": entity_id, **data},
        blocking=True,
    )


async def test_states(hass, entry):
    found = ids(hass, entry)
    assert set(found) == {
        "climate", "timer_on", "timer_off", "bus", "problem", "room_temperature",
        "error_code", "next_event", "schedule", "autodet", "diag",
    }  # fmt: skip
    climate = hass.states.get(found["climate"])
    assert climate.state == "off"
    assert climate.attributes["temperature"] == 24
    assert climate.attributes["current_temperature"] == 27
    assert climate.attributes["fan_mode"] == "low"
    assert climate.attributes["preset_mode"] == "none"
    assert "swing_mode" not in climate.attributes
    assert hass.states.get(found["bus"]).state == "on"
    assert hass.states.get(found["problem"]).state == "off"
    assert hass.states.get(found["diag"]) is None  # disabled by default


@pytest.mark.parametrize(
    ("service", "data", "sent", "state", "attributes"),
    [
        ("set_hvac_mode", {"hvac_mode": "heat"}, {"mode": "heat"}, "heat", {}),
        (
            "set_hvac_mode",
            {"hvac_mode": "heat_cool"},
            {"mode": "auto"},
            "heat_cool",
            {},
        ),
        ("set_hvac_mode", {"hvac_mode": "dry"}, {"mode": "dry"}, "dry", {}),
        ("set_hvac_mode", {"hvac_mode": "fan_only"}, {"mode": "fan"}, "fan_only", {}),
        ("set_hvac_mode", {"hvac_mode": "off"}, {"power": "0"}, "off", {}),
        ("turn_on", {}, {"power": "1"}, "cool", {}),
        (
            "set_temperature",
            {"temperature": 21},
            {"temp": "21"},
            "off",
            {"temperature": 21},
        ),
        (
            "set_temperature",
            {"temperature": 21, "hvac_mode": "heat"},
            {"temp": "21", "mode": "heat"},
            "heat",
            {"temperature": 21},
        ),
        (
            "set_fan_mode",
            {"fan_mode": "medium"},
            {"fan": "med"},
            "off",
            {"fan_mode": "medium"},
        ),
        (
            "set_fan_mode",
            {"fan_mode": "quiet"},
            {"fan": "quiet"},
            "off",
            {"fan_mode": "quiet"},
        ),
        (
            "set_preset_mode",
            {"preset_mode": "eco"},
            {"eco": "1"},
            "off",
            {"preset_mode": "eco"},
        ),
    ],
)
async def test_climate(hass, atom, entry, service, data, sent, state, attributes):
    climate = ids(hass, entry)["climate"]
    await call(hass, climate, service, **data)
    assert atom.requests == [("/api/set", sent)]
    for _ in range(2):  # at once, then with the state read again from the Atom
        shown = hass.states.get(climate)
        assert shown.state == state
        assert attributes.items() <= shown.attributes.items()
        entry.runtime_data._held.clear()
        await entry.runtime_data.async_refresh()


async def test_command_not_applied(hass, atom, entry, monkeypatch):
    """The value sent is shown for a while, then the real one comes back."""
    now = 1000.0
    monkeypatch.setattr(coordinator_module, "monotonic", lambda: now)
    atom.ignore_commands = True
    climate = ids(hass, entry)["climate"]
    await call(hass, climate, "set_temperature", temperature=20)
    await entry.runtime_data.async_refresh()
    assert hass.states.get(climate).attributes["temperature"] == 20
    now += 10
    await entry.runtime_data.async_refresh()
    assert hass.states.get(climate).attributes["temperature"] == 24


async def test_timers(hass, atom, entry):
    found = ids(hass, entry)
    await call(hass, found["timer_off"], "set_value", value=90)
    assert atom.requests == [("/api/timer", {"off": "90"})]
    assert hass.states.get(found["timer_off"]).state == "90"
    assert hass.states.get(found["timer_on"]).state == "0"


async def test_schedule_switch_and_next_event(hass, atom, entry):
    found = ids(hass, entry)
    atom.next_event = {"in": 3600, "wd": 0, "min": 0, "act": 1, "mode": 1, "temp": 25}
    assert hass.states.get(found["next_event"]).state == "unknown"
    await call(hass, found["schedule"], "turn_on")
    assert atom.schedule["on"]
    shown = hass.states.get(found["next_event"])
    left = dt_util.parse_datetime(shown.state) - dt_util.utcnow()
    assert abs(left - timedelta(hours=1)) <= timedelta(seconds=31)
    assert shown.attributes["action"] == "turn_on"
    assert shown.attributes["mode"] == "cool"
    assert shown.attributes["temperature"] == 25


async def test_close_commands_are_shown_at_once(hass, atom, entry):
    found = ids(hass, entry)
    await call(hass, found["timer_on"], "set_value", value=30)
    await call(hass, found["timer_off"], "set_value", value=90)
    await call(hass, found["schedule"], "turn_on")
    assert hass.states.get(found["timer_on"]).state == "30"
    assert hass.states.get(found["timer_off"]).state == "90"
    assert hass.states.get(found["schedule"]).state == "on"


async def test_bus_not_connected(hass, atom, entry):
    found = ids(hass, entry)
    atom.ac["bound"] = False
    await entry.runtime_data.async_refresh()
    assert hass.states.get(found["climate"]).state == "unavailable"
    assert hass.states.get(found["bus"]).state == "off"
    assert hass.states.get(found["schedule"]).state == "off"


async def test_unit_error(hass, atom, entry):
    found = ids(hass, entry)
    assert hass.states.get(found["error_code"]).state == "none"
    atom.ac["error"] = 1  # firmware before 3.3.0: no code
    await entry.runtime_data.async_refresh()
    assert hass.states.get(found["problem"]).state == "on"
    assert hass.states.get(found["error_code"]).state == "unknown"


async def test_notices_appear_after_firmware_update(hass, atom, entry):
    assert not {"standby", "filter"} & set(ids(hass, entry))
    atom.identity = {"fw": "3.4.0", "id": "a1b2c3d4e5f6"}
    atom.notices = {"errcode": "", "standby": False, "filter": False}
    await entry.runtime_data.async_refresh()
    await hass.async_block_till_done()
    found = ids(hass, entry)
    assert hass.states.get(found["standby"]).state == "off"
    assert hass.states.get(found["filter"]).state == "off"

    atom.ac |= {"error": 1, "room": 21.5}
    atom.notices = {"errcode": "3A", "standby": True, "filter": True}
    await entry.runtime_data.async_refresh()
    assert hass.states.get(found["standby"]).state == "on"
    assert hass.states.get(found["filter"]).state == "on"
    assert hass.states.get(found["error_code"]).state == "3A"
    assert hass.states.get(found["room_temperature"]).state == "21.5"

    atom.ac["bound"] = False
    await entry.runtime_data.async_refresh()
    assert hass.states.get(found["filter"]).state == "unavailable"


async def test_louver_features(hass, atom, entry):
    """They appear when enabled on the Atom, without touching Home Assistant."""
    atom.features = {"swing": True, "louver": True}
    await entry.runtime_data.async_refresh()
    await hass.async_block_till_done()
    found = ids(hass, entry)
    await call(hass, found["climate"], "set_swing_mode", swing_mode="on")
    await call(hass, found["louver_step"], "press")
    assert atom.requests == [("/api/set", {"swing": "1"}), ("/api/set", {"step": "1"})]
    assert hass.states.get(found["climate"]).attributes["swing_mode"] == "on"


async def test_atom_unreachable(hass, atom, entry, monkeypatch):
    found = ids(hass, entry)
    entry.runtime_data.client.url = entry.runtime_data.client.url.with_port(1)
    with pytest.raises(HomeAssistantError):
        await call(hass, found["climate"], "turn_on")
    await entry.runtime_data.async_refresh()
    assert hass.states.get(found["climate"]).state == "unavailable"
