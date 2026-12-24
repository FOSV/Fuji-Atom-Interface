"""Bus connection and errors of the unit."""

from homeassistant.components.binary_sensor import (
    BinarySensorDeviceClass,
    BinarySensorEntity,
)
from homeassistant.const import EntityCategory
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddConfigEntryEntitiesCallback

from .coordinator import FujiAtomConfigEntry
from .entity import FujiAtomEntity


async def async_setup_entry(
    hass: HomeAssistant,
    entry: FujiAtomConfigEntry,
    async_add_entities: AddConfigEntryEntitiesCallback,
) -> None:
    """Add the sensors."""
    coordinator = entry.runtime_data
    async_add_entities(
        [BusSensor(coordinator, "bus"), ProblemSensor(coordinator, "problem")]
    )


class BusSensor(FujiAtomEntity, BinarySensorEntity):
    """The Atom is talking to the unit on the 3-wire bus."""

    _attr_device_class = BinarySensorDeviceClass.CONNECTIVITY
    _attr_entity_category = EntityCategory.DIAGNOSTIC

    @property
    def is_on(self) -> bool:
        """Return whether the bus is connected."""
        return self.coordinator.data["bound"]


class ProblemSensor(FujiAtomEntity, BinarySensorEntity):
    """The unit reports an error."""

    _needs_bus = True
    _attr_device_class = BinarySensorDeviceClass.PROBLEM
    _attr_entity_category = EntityCategory.DIAGNOSTIC

    @property
    def is_on(self) -> bool:
        """Return whether there is an error."""
        return self.coordinator.data["error"] != 0
