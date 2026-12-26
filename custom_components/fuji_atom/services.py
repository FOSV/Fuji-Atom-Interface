"""Actions to read and write the weekly schedule."""

from __future__ import annotations

from typing import Any

import voluptuous as vol

from homeassistant.const import ATTR_DEVICE_ID
from homeassistant.core import (
    HomeAssistant,
    ServiceCall,
    ServiceResponse,
    SupportsResponse,
    callback,
)
from homeassistant.exceptions import ServiceValidationError
from homeassistant.helpers import config_validation as cv, device_registry as dr

from .const import DOMAIN, TEMP_MAX, TEMP_MIN
from .coordinator import FujiAtomCoordinator
from .schedule import (
    ACTIONS,
    DAYS,
    FANS,
    MODES,
    days_to_mask,
    decode,
    encode,
    mask_to_days,
)

MAX_EVENTS = 28


def _complete(event: dict[str, Any]) -> dict[str, Any]:
    """Refuse an event that does not say what to do."""
    if event["action"] == "turn_on" and "mode" not in event:
        raise vol.Invalid("mode is required to turn on")
    if event["action"] != "turn_off" and "temperature" not in event:
        raise vol.Invalid("temperature is required")
    return event


EVENT_SCHEMA = vol.All(
    vol.Schema(
        {
            vol.Optional("enabled", default=True): cv.boolean,
            vol.Required("days"): vol.All(
                cv.ensure_list, [vol.In(DAYS)], vol.Length(min=1)
            ),
            vol.Required("time"): cv.time,
            vol.Required("action"): vol.In(ACTIONS),
            vol.Optional("mode"): vol.In(MODES),
            vol.Optional("temperature"): vol.All(
                vol.Coerce(int), vol.Range(min=TEMP_MIN, max=TEMP_MAX)
            ),
            vol.Optional("fan", default="unchanged"): vol.In(FANS),
        }
    ),
    _complete,
)
GET_SCHEMA = vol.Schema({vol.Required(ATTR_DEVICE_ID): cv.string})
SET_SCHEMA = vol.All(
    GET_SCHEMA.extend(
        {
            vol.Optional("enabled"): cv.boolean,
            vol.Optional("events"): vol.All(
                cv.ensure_list, [EVENT_SCHEMA], vol.Length(max=MAX_EVENTS)
            ),
            vol.Optional("skip_days"): vol.All(cv.ensure_list, [vol.In(DAYS)]),
        }
    ),
    cv.has_at_least_one_key("enabled", "events", "skip_days"),
)


def _coordinator(call: ServiceCall) -> FujiAtomCoordinator:
    """Return the Atom chosen by the user."""
    device = dr.async_get(call.hass).async_get(call.data[ATTR_DEVICE_ID])
    for entry in call.hass.config_entries.async_loaded_entries(DOMAIN):
        if device and (DOMAIN, entry.entry_id) in device.identifiers:
            return entry.runtime_data
    raise ServiceValidationError(
        translation_domain=DOMAIN, translation_key="device_not_found"
    )


def _response(schedule: dict[str, Any]) -> ServiceResponse:
    return {
        "enabled": schedule["week"]["on"],
        "events": decode(schedule["items"]),
        "skip_days": mask_to_days(schedule["skip"]),
    }


async def _get_schedule(call: ServiceCall) -> ServiceResponse:
    return _response(await _coordinator(call).async_get_schedule())


async def _set_schedule(call: ServiceCall) -> ServiceResponse:
    values: dict[str, Any] = {}
    if "enabled" in call.data:
        values["on"] = int(call.data["enabled"])
    if "events" in call.data:
        values["items"] = encode(call.data["events"])
    if "skip_days" in call.data:
        values["skip"] = days_to_mask(call.data["skip_days"])
    return _response(await _coordinator(call).async_set_schedule(**values))


@callback
def async_setup_services(hass: HomeAssistant) -> None:
    """Register the actions."""
    hass.services.async_register(
        DOMAIN,
        "get_schedule",
        _get_schedule,
        schema=GET_SCHEMA,
        supports_response=SupportsResponse.ONLY,
    )
    hass.services.async_register(
        DOMAIN,
        "set_schedule",
        _set_schedule,
        schema=SET_SCHEMA,
        supports_response=SupportsResponse.OPTIONAL,
    )
