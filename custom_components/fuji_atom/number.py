"""One-shot on and off timers."""

from math import ceil

from homeassistant.components.number import NumberDeviceClass, NumberEntity, NumberMode
from homeassistant.const import UnitOfTime
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddConfigEntryEntitiesCallback

from .const import TIMER_MAX
from .coordinator import FujiAtomConfigEntry, FujiAtomCoordinator
from .entity import FujiAtomEntity


async def async_setup_entry(
    hass: HomeAssistant,
    entry: FujiAtomConfigEntry,
    async_add_entities: AddConfigEntryEntitiesCallback,
) -> None:
    """Add the timers."""
    async_add_entities(
        TimerNumber(entry.runtime_data, which) for which in ("on", "off")
    )


class TimerNumber(FujiAtomEntity, NumberEntity):
    """Minutes left before the unit turns on or off, 0 = timer not set."""

    _attr_device_class = NumberDeviceClass.DURATION
    _attr_native_unit_of_measurement = UnitOfTime.MINUTES
    _attr_native_min_value = 0
    _attr_native_max_value = TIMER_MAX
    _attr_native_step = 1
    _attr_mode = NumberMode.BOX

    def __init__(self, coordinator: FujiAtomCoordinator, which: str) -> None:
        """Set up the timer, "on" or "off"."""
        super().__init__(coordinator, f"timer_{which}")
        self._which = which

    @property
    def native_value(self) -> int:
        """Return the minutes left."""
        return ceil(self.coordinator.data["timer"][self._which] / 60)

    async def async_set_native_value(self, value: float) -> None:
        """Start the timer, or cancel it with 0."""
        await self.coordinator.async_set_timer(**{self._which: int(value)})
