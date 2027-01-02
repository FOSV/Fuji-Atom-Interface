"""Room temperature, error code and next event of the schedule."""

from __future__ import annotations

from datetime import datetime, timedelta
from typing import Any

from homeassistant.components.sensor import (
    SensorDeviceClass,
    SensorEntity,
    SensorStateClass,
)
from homeassistant.const import EntityCategory, UnitOfTemperature
from homeassistant.core import HomeAssistant, callback
from homeassistant.helpers.entity_platform import AddConfigEntryEntitiesCallback
from homeassistant.util import dt as dt_util

from .coordinator import FujiAtomConfigEntry, FujiAtomCoordinator
from .entity import FujiAtomEntity
from .schedule import ACTIONS, MODES


async def async_setup_entry(
    hass: HomeAssistant,
    entry: FujiAtomConfigEntry,
    async_add_entities: AddConfigEntryEntitiesCallback,
) -> None:
    """Add the sensors."""
    coordinator = entry.runtime_data
    async_add_entities(
        [
            RoomTemperature(coordinator, "room_temperature"),
            ErrorCode(coordinator, "error_code"),
            NextEvent(coordinator, "next_event"),
        ]
    )


class RoomTemperature(FujiAtomEntity, SensorEntity):
    """Room temperature, for history and statistics."""

    _needs_bus = True
    _attr_device_class = SensorDeviceClass.TEMPERATURE
    _attr_state_class = SensorStateClass.MEASUREMENT
    _attr_native_unit_of_measurement = UnitOfTemperature.CELSIUS

    @property
    def native_value(self) -> float:
        """Return the temperature, in half degrees since firmware 3.3.0."""
        return self.coordinator.data["room"]


class ErrorCode(FujiAtomEntity, SensorEntity):
    """Error code, as on the display of the wired remote."""

    _needs_bus = True
    _attr_entity_category = EntityCategory.DIAGNOSTIC

    @property
    def native_value(self) -> str | None:
        """Return the code, None while there is an error but its code is unknown."""
        data = self.coordinator.data
        if not data["error"]:
            return "none"
        return data.get("errcode") or None


class NextEvent(FujiAtomEntity, SensorEntity):
    """When the weekly schedule will act next."""

    _attr_device_class = SensorDeviceClass.TIMESTAMP

    def __init__(self, coordinator: FujiAtomCoordinator, key: str) -> None:
        """Set up the sensor."""
        super().__init__(coordinator, key)
        self._update()

    @callback
    def _handle_coordinator_update(self) -> None:
        self._update()
        super()._handle_coordinator_update()

    def _update(self) -> None:
        event: dict[str, Any] | None = self.coordinator.data["week"]["next"]
        if event is None:
            self._attr_native_value = None
            self._attr_extra_state_attributes = {}
            return
        # The API gives the seconds left: events start on a whole minute, so
        # rounding keeps the value still between one reading and the next
        at = dt_util.utcnow() + timedelta(seconds=event["in"] + 30)
        self._attr_native_value: datetime | None = at.replace(second=0, microsecond=0)
        action = ACTIONS[event["act"]]
        attributes: dict[str, Any] = {"action": action}
        if action == "turn_on":
            attributes["mode"] = MODES[event["mode"]]
        if action != "turn_off":
            attributes["temperature"] = event["temp"]
        self._attr_extra_state_attributes = attributes
