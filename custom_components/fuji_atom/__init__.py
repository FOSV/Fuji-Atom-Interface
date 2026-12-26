"""Fuji-Atom: Fuji Electric air conditioners through the Atom's local API."""

from __future__ import annotations

from aiohttp import DummyCookieJar

from homeassistant.const import CONF_HOST, CONF_PASSWORD, Platform
from homeassistant.core import HomeAssistant
from homeassistant.helpers import config_validation as cv
from homeassistant.helpers.aiohttp_client import async_create_clientsession
from homeassistant.helpers.typing import ConfigType

from .api import FujiAtomClient
from .const import DOMAIN
from .coordinator import FujiAtomConfigEntry, FujiAtomCoordinator
from .services import async_setup_services

CONFIG_SCHEMA = cv.config_entry_only_config_schema(DOMAIN)

PLATFORMS = [
    Platform.BINARY_SENSOR,
    Platform.BUTTON,
    Platform.CLIMATE,
    Platform.NUMBER,
    Platform.SENSOR,
    Platform.SWITCH,
]


async def async_setup(hass: HomeAssistant, config: ConfigType) -> bool:
    """Register the actions."""
    async_setup_services(hass)
    return True


async def async_setup_entry(hass: HomeAssistant, entry: FujiAtomConfigEntry) -> bool:
    """Set up one Atom."""
    client = FujiAtomClient(
        async_create_clientsession(hass, cookie_jar=DummyCookieJar()),
        entry.data[CONF_HOST],
        entry.data[CONF_PASSWORD],
    )
    coordinator = FujiAtomCoordinator(hass, entry, client)
    await coordinator.async_config_entry_first_refresh()
    entry.runtime_data = coordinator
    await hass.config_entries.async_forward_entry_setups(entry, PLATFORMS)
    return True


async def async_unload_entry(hass: HomeAssistant, entry: FujiAtomConfigEntry) -> bool:
    """Unload one Atom."""
    return await hass.config_entries.async_unload_platforms(entry, PLATFORMS)
