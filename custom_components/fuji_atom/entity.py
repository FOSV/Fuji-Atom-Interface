"""Base entity."""

from homeassistant.helpers.device_registry import DeviceInfo
from homeassistant.helpers.update_coordinator import CoordinatorEntity

from .const import DOMAIN
from .coordinator import FujiAtomCoordinator


class FujiAtomEntity(CoordinatorEntity[FujiAtomCoordinator]):
    """Entity of one Atom."""

    _attr_has_entity_name = True
    _needs_bus = False  # True: meaningless while the Atom is not connected to the unit

    def __init__(self, coordinator: FujiAtomCoordinator, key: str) -> None:
        """Set up the entity."""
        super().__init__(coordinator)
        entry = coordinator.config_entry
        self._attr_unique_id = f"{entry.entry_id}_{key}"
        self._attr_translation_key = key
        self._attr_device_info = DeviceInfo(
            identifiers={(DOMAIN, entry.entry_id)},
            name=entry.title,
            manufacturer="Fuji Electric",
            model="Fuji-Atom Interface",
            sw_version=coordinator.firmware,
            configuration_url=str(coordinator.client.url),
        )

    @property
    def available(self) -> bool:
        """Return whether the state can be trusted."""
        return super().available and (
            not self._needs_bus or self.coordinator.data["bound"]
        )
