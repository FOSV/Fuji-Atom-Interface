"""Weekly schedule actions."""

import pytest
import voluptuous as vol

from custom_components.fuji_atom.schedule import decode
from homeassistant.helpers import device_registry as dr


async def call(hass, entry, service, **data):
    (device,) = dr.async_entries_for_config_entry(dr.async_get(hass), entry.entry_id)
    return await hass.services.async_call(
        "fuji_atom",
        service,
        {"device_id": device.id, **data},
        blocking=True,
        return_response=True,
    )


async def test_read_and_write_back(hass, atom, entry):
    before = atom.schedule["items"]
    read = await call(hass, entry, "get_schedule")
    assert read["events"] == [
        {
            "enabled": True,
            "days": ["mon", "tue", "wed", "thu", "fri"],
            "time": "07:00",
            "action": "turn_on",
            "mode": "cool",
            "temperature": 25,
            "fan": "quiet",
        },
        {
            "enabled": False,
            "days": ["sat", "sun"],
            "time": "23:00",
            "action": "turn_off",
        },
    ]
    assert await call(hass, entry, "set_schedule", events=read["events"]) == read
    assert atom.schedule["items"] == before


async def test_partial_changes(hass, atom, entry):
    before = atom.schedule["items"]
    result = await call(hass, entry, "set_schedule", enabled=True, skip_days=["sun"])
    assert result["enabled"]
    assert result["skip_days"] == ["sun"]
    assert atom.schedule == {"on": True, "items": before, "skip": 64}
    result = await call(hass, entry, "set_schedule", events=[], skip_days=[])
    assert result == {"enabled": True, "events": [], "skip_days": []}


@pytest.mark.parametrize(
    "change",
    [
        {"temperature": 31},
        {"days": []},
        {"mode": "boh"},
        {"time": "25:00"},
        {"temperature": None},
    ],
)
async def test_invalid_event(hass, atom, entry, change):
    event = {
        "days": ["mon"],
        "time": "07:00",
        "action": "turn_on",
        "mode": "cool",
        "temperature": 25,
    }
    with pytest.raises(vol.Invalid):
        await call(hass, entry, "set_schedule", events=[event | change])
    assert atom.requests == []


def test_set_temperature_event():
    assert decode("1,64,1439,2,0,16,0") == [
        {
            "enabled": True,
            "days": ["sun"],
            "time": "23:59",
            "action": "set_temperature",
            "temperature": 16,
        }
    ]
