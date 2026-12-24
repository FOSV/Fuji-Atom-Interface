"""State polling and commands."""

from __future__ import annotations

from collections.abc import Awaitable
import logging
from time import monotonic
from typing import Any

from homeassistant.config_entries import ConfigEntry
from homeassistant.core import HomeAssistant
from homeassistant.exceptions import (
    ConfigEntryAuthFailed,
    HomeAssistantError,
    ServiceValidationError,
)
from homeassistant.helpers.update_coordinator import DataUpdateCoordinator, UpdateFailed

from .api import (
    FujiAtomAuthError,
    FujiAtomClient,
    FujiAtomError,
    FujiAtomRejected,
    board_id,
)
from .const import CONF_HAP_ID, DOMAIN, HOLD_SECONDS, SCAN_INTERVAL

_LOGGER = logging.getLogger(__name__)

type FujiAtomConfigEntry = ConfigEntry[FujiAtomCoordinator]


class FujiAtomCoordinator(DataUpdateCoordinator[dict[str, Any]]):
    """Read the state of one Atom and send its commands."""

    config_entry: FujiAtomConfigEntry

    def __init__(
        self, hass: HomeAssistant, entry: FujiAtomConfigEntry, client: FujiAtomClient
    ) -> None:
        """Set up the coordinator."""
        super().__init__(
            hass,
            _LOGGER,
            config_entry=entry,
            name=f"{DOMAIN} {client.url.host}",
            update_interval=SCAN_INTERVAL,
        )
        self.client = client
        self.features: frozenset[str] | None = None
        self.firmware: str | None = None
        self._held: dict[str, tuple[Any, float]] = {}

    async def _async_update_data(self) -> dict[str, Any]:
        try:
            state = await self.client.state()
        except FujiAtomAuthError as err:
            raise ConfigEntryAuthFailed(str(err)) from err
        except FujiAtomError as err:
            raise UpdateFailed(str(err)) from err

        self._check_identity(state)
        firmware = state.get("fw")
        features = frozenset(k for k, f in state.get("feat", {}).items() if f["on"])
        if self.features is None:
            self.features, self.firmware = features, firmware
        elif (features, firmware) != (self.features, self.firmware):
            # Swing or louver step switched on or off in the Atom's web page,
            # or firmware updated
            self.hass.config_entries.async_schedule_reload(self.config_entry.entry_id)
        return self._with_held(state)

    def _check_identity(self, state: dict[str, Any]) -> None:
        """Recognize the Atom by its board, never control another one by mistake."""
        entry = self.config_entry
        if (board := board_id(state)) is None or board == entry.unique_id:
            return
        if entry.unique_id not in (None, entry.data.get(CONF_HAP_ID)):
            raise UpdateFailed(f"Another Atom ({board}) answers at this address")
        entries = self.hass.config_entries
        if entries.async_entry_for_domain_unique_id(DOMAIN, board) is None:
            entries.async_update_entry(entry, unique_id=board)

    def _with_held(self, state: dict[str, Any]) -> dict[str, Any]:
        """Show the values just sent until the unit has applied them."""
        now = monotonic()
        self._held = {
            key: (value, until)
            for key, (value, until) in self._held.items()
            if now < until and state.get(key) != value
        }
        return state | {key: value for key, (value, _) in self._held.items()}

    async def _run[T](self, call: Awaitable[T]) -> T:
        try:
            return await call
        except FujiAtomRejected as err:
            raise ServiceValidationError(
                translation_domain=DOMAIN,
                translation_key="rejected",
                translation_placeholders={"error": str(err)},
            ) from err
        except FujiAtomError as err:
            raise HomeAssistantError(
                translation_domain=DOMAIN,
                translation_key="command_failed",
                translation_placeholders={"error": str(err)},
            ) from err

    async def async_command(self, **values: Any) -> None:
        """Send a command to the unit. Keys and values are those of /api/set."""
        await self._run(self.client.set(**values))
        shown: dict[str, Any] = {}
        for key, value in values.items():
            if key == "power":
                shown["on"] = value == 1
            elif key == "mode":
                shown |= {"mode": value, "on": True}
            elif key in ("eco", "swing"):
                shown[key] = value == 1
            elif key in ("temp", "fan"):
                shown[key] = value
        until = monotonic() + HOLD_SECONDS
        self._held |= {key: (value, until) for key, value in shown.items()}
        self.async_set_updated_data(self.data | shown)

    async def async_set_timer(self, **minutes: int) -> None:
        """Set the "on" or "off" timer."""
        await self._run(self.client.set_timer(**minutes))
        await self.async_refresh()

    async def async_get_schedule(self) -> dict[str, Any]:
        """Read the weekly schedule."""
        return await self._run(self.client.schedule())

    async def async_set_schedule(self, **values: Any) -> dict[str, Any]:
        """Change the weekly schedule."""
        result = await self._run(self.client.set_schedule(**values))
        await self.async_refresh()
        return result

    async def async_set_settings(self, **values: Any) -> None:
        """Change the firmware settings."""
        await self._run(self.client.set_settings(**values))
        await self.async_refresh()
