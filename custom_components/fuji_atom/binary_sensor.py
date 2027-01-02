"""Bus connection and notices of the unit."""

from homeassistant.components.binary_sensor import (
    BinarySensorDeviceClass,
    BinarySensorEntity,
)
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
    """Add the sensors."""
    coordinator = entry.runtime_data
    entities: list[FujiAtomEntity] = [
        BusSensor(coordinator, "bus"),
        ProblemSensor(coordinator, "problem"),
    ]
    # Read from the bus since firmware 3.3.0
    entities += [
        NoticeSensor(coordinator, key)
        for key in ("standby", "filter")
        if key in coordinator.data
    ]
    async_add_entities(entities)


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


class NoticeSensor(FujiAtomEntity, BinarySensorEntity):
    """Technical pause or filter to be cleaned, with the name used by the API."""

    _needs_bus = True
    _attr_entity_category = EntityCategory.DIAGNOSTIC

    def __init__(self, coordinator: FujiAtomCoordinator, key: str) -> None:
        """Set up the notice."""
        super().__init__(coordinator, key)
        self._key = key

    @property
    def is_on(self) -> bool | None:
        """Return whether the unit is giving the notice."""
        return self.coordinator.data.get(self._key)
