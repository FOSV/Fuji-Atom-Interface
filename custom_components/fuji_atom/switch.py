"""Weekly schedule and firmware options."""

from __future__ import annotations

from typing import Any

from homeassistant.components.switch import SwitchEntity
from homeassistant.const import EntityCategory
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddConfigEntryEntitiesCallback

from .coordinator import FujiAtomConfigEntry, FujiAtomCoordinator
from .entity import FujiAtomEntity


async def async_setup_entry(
    hass: HomeAssistant,
    entry: FujiAtomConfigEntry,
    async_add_entities: AddConfigEntryEntitiesCallback,
) -> None:
    """Add the switches."""
    coordinator = entry.runtime_data
    async_add_entities(
        [
            ScheduleSwitch(coordinator, "schedule"),
            SettingSwitch(coordinator, "autodet"),
            SettingSwitch(coordinator, "diag"),
        ]
    )


class ScheduleSwitch(FujiAtomEntity, SwitchEntity):
    """Weekly schedule of the Atom, on or off as a whole."""

    @property
    def is_on(self) -> bool:
        """Return whether the schedule is running."""
        return self.coordinator.data["week"]["on"]

    async def async_turn_on(self, **kwargs: Any) -> None:
        """Enable the schedule."""
        await self.coordinator.async_set_schedule(on=1)

    async def async_turn_off(self, **kwargs: Any) -> None:
        """Pause the schedule, its events are kept."""
        await self.coordinator.async_set_schedule(on=0)


class SettingSwitch(FujiAtomEntity, SwitchEntity):
    """Option of the Settings page, hidden until the user enables it."""

    _attr_entity_category = EntityCategory.CONFIG
    _attr_entity_registry_enabled_default = False

    def __init__(self, coordinator: FujiAtomCoordinator, key: str) -> None:
        """Set up the option, with its name in the API."""
        super().__init__(coordinator, key)
        self._key = key

    @property
    def is_on(self) -> bool:
        """Return the option."""
        return self.coordinator.data[self._key]

    async def async_turn_on(self, **kwargs: Any) -> None:
        """Enable the option."""
        await self.coordinator.async_set_settings(**{self._key: 1})

    async def async_turn_off(self, **kwargs: Any) -> None:
        """Disable the option."""
        await self.coordinator.async_set_settings(**{self._key: 0})
