"""The air conditioner."""

from __future__ import annotations

from typing import Any

from homeassistant.components.climate import (
    ATTR_HVAC_MODE,
    FAN_AUTO,
    FAN_HIGH,
    FAN_LOW,
    FAN_MEDIUM,
    PRESET_ECO,
    PRESET_NONE,
    SWING_OFF,
    SWING_ON,
    ClimateEntity,
    ClimateEntityFeature,
    HVACMode,
)
from homeassistant.const import ATTR_TEMPERATURE, UnitOfTemperature
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddConfigEntryEntitiesCallback

from .const import TEMP_MAX, TEMP_MIN
from .coordinator import FujiAtomConfigEntry, FujiAtomCoordinator
from .entity import FujiAtomEntity

# Values of the Atom's API -> values of Home Assistant
HVAC_MODES = {
    "auto": HVACMode.HEAT_COOL,
    "cool": HVACMode.COOL,
    "heat": HVACMode.HEAT,
    "dry": HVACMode.DRY,
    "fan": HVACMode.FAN_ONLY,
}
FAN_MODES = {
    "auto": FAN_AUTO,
    "quiet": "quiet",
    "low": FAN_LOW,
    "med": FAN_MEDIUM,
    "high": FAN_HIGH,
}
API_HVAC_MODES = {ha: api for api, ha in HVAC_MODES.items()}
API_FAN_MODES = {ha: api for api, ha in FAN_MODES.items()}


async def async_setup_entry(
    hass: HomeAssistant,
    entry: FujiAtomConfigEntry,
    async_add_entities: AddConfigEntryEntitiesCallback,
) -> None:
    """Add the air conditioner."""
    async_add_entities([FujiAtomClimate(entry.runtime_data)])


class FujiAtomClimate(FujiAtomEntity, ClimateEntity):
    """The air conditioner."""

    _needs_bus = True
    _attr_name = None
    _attr_temperature_unit = UnitOfTemperature.CELSIUS
    _attr_target_temperature_step = 1
    _attr_min_temp = TEMP_MIN
    _attr_max_temp = TEMP_MAX
    _attr_hvac_modes = [HVACMode.OFF, *API_HVAC_MODES]
    _attr_fan_modes = list(API_FAN_MODES)
    _attr_preset_modes = [PRESET_NONE, PRESET_ECO]
    _attr_swing_modes = [SWING_OFF, SWING_ON]

    def __init__(self, coordinator: FujiAtomCoordinator) -> None:
        """Set up the entity."""
        super().__init__(coordinator, "climate")
        self._attr_supported_features = (
            ClimateEntityFeature.TARGET_TEMPERATURE
            | ClimateEntityFeature.FAN_MODE
            | ClimateEntityFeature.PRESET_MODE
            | ClimateEntityFeature.TURN_ON
            | ClimateEntityFeature.TURN_OFF
        )
        if "swing" in (coordinator.features or ()):
            self._attr_supported_features |= ClimateEntityFeature.SWING_MODE

    @property
    def hvac_mode(self) -> HVACMode | None:
        """Return the operating mode."""
        data = self.coordinator.data
        return HVAC_MODES.get(data["mode"]) if data["on"] else HVACMode.OFF

    @property
    def current_temperature(self) -> float:
        """Return the room temperature."""
        return self.coordinator.data["room"]

    @property
    def target_temperature(self) -> float:
        """Return the setpoint."""
        return self.coordinator.data["temp"]

    @property
    def fan_mode(self) -> str | None:
        """Return the fan speed."""
        return FAN_MODES.get(self.coordinator.data["fan"])

    @property
    def preset_mode(self) -> str:
        """Return whether Economy is on."""
        return PRESET_ECO if self.coordinator.data["eco"] else PRESET_NONE

    @property
    def swing_mode(self) -> str:
        """Return whether the louvers are swinging."""
        return SWING_ON if self.coordinator.data["swing"] else SWING_OFF

    async def async_set_hvac_mode(self, hvac_mode: HVACMode) -> None:
        """Change the operating mode. The firmware also turns the unit on."""
        if hvac_mode == HVACMode.OFF:
            await self.async_turn_off()
        else:
            await self.coordinator.async_command(mode=API_HVAC_MODES[hvac_mode])

    async def async_turn_on(self) -> None:
        """Turn on in the last mode."""
        await self.coordinator.async_command(power=1)

    async def async_turn_off(self) -> None:
        """Turn off."""
        await self.coordinator.async_command(power=0)

    async def async_set_temperature(self, **kwargs: Any) -> None:
        """Change the setpoint and, if asked, the mode."""
        values: dict[str, Any] = {}
        if (temperature := kwargs.get(ATTR_TEMPERATURE)) is not None:
            values["temp"] = round(temperature)
        if (hvac_mode := kwargs.get(ATTR_HVAC_MODE)) == HVACMode.OFF:
            values["power"] = 0
        elif hvac_mode is not None:
            values["mode"] = API_HVAC_MODES[hvac_mode]
        if values:
            await self.coordinator.async_command(**values)

    async def async_set_fan_mode(self, fan_mode: str) -> None:
        """Change the fan speed."""
        await self.coordinator.async_command(fan=API_FAN_MODES[fan_mode])

    async def async_set_preset_mode(self, preset_mode: str) -> None:
        """Turn Economy on or off."""
        await self.coordinator.async_command(eco=int(preset_mode == PRESET_ECO))

    async def async_set_swing_mode(self, swing_mode: str) -> None:
        """Turn the louver swing on or off."""
        await self.coordinator.async_command(swing=int(swing_mode == SWING_ON))
