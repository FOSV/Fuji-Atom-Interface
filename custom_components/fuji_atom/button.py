"""Louver step, only when the feature is enabled on the Atom."""

from homeassistant.components.button import ButtonEntity
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddConfigEntryEntitiesCallback

from .coordinator import FujiAtomConfigEntry
from .entity import FujiAtomEntity


async def async_setup_entry(
    hass: HomeAssistant,
    entry: FujiAtomConfigEntry,
    async_add_entities: AddConfigEntryEntitiesCallback,
) -> None:
    """Add the button."""
    coordinator = entry.runtime_data
    if "louver" in (coordinator.features or ()):
        async_add_entities([LouverStepButton(coordinator, "louver_step")])


class LouverStepButton(FujiAtomEntity, ButtonEntity):
    """Move the louvers by one position."""

    _needs_bus = True

    async def async_press(self) -> None:
        """Move the louvers."""
        await self.coordinator.async_command(step=1)
