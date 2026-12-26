"""Weekly schedule: text format of the Atom <-> readable data.

The text format is described in Firmware/include/schedule.h.
"""

from __future__ import annotations

from typing import Any

DAYS = ("mon", "tue", "wed", "thu", "fri", "sat", "sun")
ACTIONS = ("turn_off", "turn_on", "set_temperature")
MODES = ("auto", "cool", "heat", "dry", "fan")
FANS = ("unchanged", "auto", "quiet", "low", "medium", "high")
DEFAULT_TEMPERATURE = 24


def days_to_mask(days: list[str]) -> int:
    """Return the bit mask, bit 0 = Monday."""
    return sum(1 << DAYS.index(day) for day in set(days))


def mask_to_days(mask: int) -> list[str]:
    """Return the days of a bit mask."""
    return [day for i, day in enumerate(DAYS) if mask >> i & 1]


def decode(text: str) -> list[dict[str, Any]]:
    """Convert the Atom's text to a list of events."""
    events = []
    for item in filter(None, text.split(";")):
        enabled, days, minute, act, mode, temp, fan = map(int, item.split(","))
        event: dict[str, Any] = {
            "enabled": enabled == 1,
            "days": mask_to_days(days),
            "time": f"{minute // 60:02d}:{minute % 60:02d}",
            "action": ACTIONS[act],
        }
        if ACTIONS[act] == "turn_on":
            event |= {"mode": MODES[mode], "temperature": temp, "fan": FANS[fan]}
        elif ACTIONS[act] == "set_temperature":
            event["temperature"] = temp
        events.append(event)
    return events


def encode(events: list[dict[str, Any]]) -> str:
    """Convert a list of validated events to the Atom's text."""
    return ";".join(
        ",".join(
            str(value)
            for value in (
                int(event["enabled"]),
                days_to_mask(event["days"]),
                event["time"].hour * 60 + event["time"].minute,
                ACTIONS.index(event["action"]),
                MODES.index(event.get("mode", "auto")),
                event.get("temperature", DEFAULT_TEMPERATURE),
                FANS.index(event["fan"]),
            )
        )
        for event in events
    )
