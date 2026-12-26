"""Configuration from the user interface."""

from __future__ import annotations

from collections.abc import Mapping
import logging
from typing import Any

from aiohttp import DummyCookieJar
import voluptuous as vol

from homeassistant.config_entries import ConfigEntry, ConfigFlow, ConfigFlowResult
from homeassistant.const import CONF_HOST, CONF_PASSWORD
from homeassistant.helpers.aiohttp_client import async_create_clientsession
from homeassistant.helpers.selector import (
    TextSelector,
    TextSelectorConfig,
    TextSelectorType,
)
from homeassistant.helpers.service_info.zeroconf import ZeroconfServiceInfo

from .api import FujiAtomAuthError, FujiAtomClient, FujiAtomError, board_id
from .const import CONF_HAP_ID, DOMAIN

_LOGGER = logging.getLogger(__name__)

PASSWORD = TextSelector(TextSelectorConfig(type=TextSelectorType.PASSWORD))
PASSWORD_SCHEMA = vol.Schema({vol.Required(CONF_PASSWORD): PASSWORD})
USER_SCHEMA = vol.Schema(
    {vol.Required(CONF_HOST): str, vol.Required(CONF_PASSWORD): PASSWORD}
)


def _clean_host(host: str) -> str:
    """Accept an address copied from the browser: http://192.168.1.50:8080/."""
    return host.strip().split("://")[-1].split("/")[0].split(":")[0]


class FujiAtomConfigFlow(ConfigFlow, domain=DOMAIN):
    """Add an Atom, found on the network or typed by hand."""

    VERSION = 1

    def __init__(self) -> None:
        """Set up the flow."""
        self._host = ""
        self._name = "Fuji-Atom"
        self._hap_id: str | None = None
        self._board_id: str | None = None  # read by _check

    async def _check(self, host: str, password: str) -> dict[str, str]:
        """Try to read the state. Return the errors for the form."""
        session = async_create_clientsession(
            self.hass, cookie_jar=DummyCookieJar(), auto_cleanup=False
        )
        try:
            state = await FujiAtomClient(session, host, password).state()
            self._board_id = board_id(state)
        except FujiAtomAuthError:
            return {"base": "invalid_auth"}
        except FujiAtomError as err:
            _LOGGER.debug("Cannot connect to %s: %s", host, err)
            return {"base": "cannot_connect"}
        finally:
            session.detach()
        return {}

    async def async_step_user(
        self, user_input: dict[str, Any] | None = None
    ) -> ConfigFlowResult:
        """Ask address and password."""
        errors: dict[str, str] = {}
        if user_input is not None:
            data = user_input | {CONF_HOST: _clean_host(user_input[CONF_HOST])}
            self._async_abort_entries_match({CONF_HOST: data[CONF_HOST]})
            if not (errors := await self._check(**data)):
                return await self._create(data)
        return self.async_show_form(
            step_id="user",
            data_schema=self.add_suggested_values_to_schema(USER_SCHEMA, user_input),
            errors=errors,
        )

    async def _create(self, data: dict[str, Any]) -> ConfigFlowResult:
        """Add the Atom, recognized by its board when the firmware tells it."""
        if self._board_id:
            await self.async_set_unique_id(self._board_id)
            self._abort_if_unique_id_configured(updates={CONF_HOST: data[CONF_HOST]})
        if self._hap_id:
            data[CONF_HAP_ID] = self._hap_id
        return self.async_create_entry(title=self._name, data=data)

    async def async_step_homekit(
        self, discovery_info: ZeroconfServiceInfo
    ) -> ConfigFlowResult:
        """Handle an Atom found through the announcement of firmware 2.x (HomeKit)."""
        self._hap_id = (discovery_info.properties.get("id") or "").lower()
        return await self._discovered(discovery_info, self._hap_id)

    async def async_step_zeroconf(
        self, discovery_info: ZeroconfServiceInfo
    ) -> ConfigFlowResult:
        """Handle an Atom found through the announcement of firmware 3.0 (Matter)."""
        return await self._discovered(
            discovery_info, board_id(discovery_info.properties)
        )

    def _known(self, found_id: str) -> ConfigEntry | None:
        """Return the entry of the Atom found, if it was already added."""
        entries = self._async_current_entries()
        for entry in entries:
            if found_id in (entry.unique_id, entry.data.get(CONF_HAP_ID)):
                return entry
        for entry in entries:
            # Added by hand, or found when it had the other firmware
            if entry.data[CONF_HOST] == self._host and entry.unique_id in (
                None,
                entry.data.get(CONF_HAP_ID),
            ):
                return entry
        return None

    async def _discovered(
        self, discovery_info: ZeroconfServiceInfo, found_id: str | None
    ) -> ConfigFlowResult:
        """Follow the address of a known Atom, or propose a new one."""
        if not found_id:
            return self.async_abort(reason="cannot_connect")
        self._host = discovery_info.host
        self._name = discovery_info.name.split("._")[0]
        await self.async_set_unique_id(found_id)

        if entry := self._known(found_id):
            data = entry.data | {CONF_HOST: self._host}
            unique_id = entry.unique_id
            if self._hap_id:
                data[CONF_HAP_ID] = self._hap_id
                unique_id = unique_id or found_id
            else:
                unique_id = found_id
            moved = self._host != entry.data[CONF_HOST]
            self.hass.config_entries.async_update_entry(
                entry, data=data, unique_id=unique_id
            )
            if moved:
                self.hass.config_entries.async_schedule_reload(entry.entry_id)
            return self.async_abort(reason="already_configured")

        self.context["title_placeholders"] = {"name": self._name}
        return await self.async_step_confirm()

    async def async_step_confirm(
        self, user_input: dict[str, Any] | None = None
    ) -> ConfigFlowResult:
        """Ask the password of the Atom found."""
        errors: dict[str, str] = {}
        if user_input is not None:
            data = {CONF_HOST: self._host, CONF_PASSWORD: user_input[CONF_PASSWORD]}
            if not (errors := await self._check(**data)):
                return await self._create(data)
        return self.async_show_form(
            step_id="confirm",
            data_schema=PASSWORD_SCHEMA,
            description_placeholders={"name": self._name, "host": self._host},
            errors=errors,
        )

    async def async_step_reauth(
        self, entry_data: Mapping[str, Any]
    ) -> ConfigFlowResult:
        """The web password was changed."""
        return await self.async_step_reauth_confirm()

    async def async_step_reauth_confirm(
        self, user_input: dict[str, Any] | None = None
    ) -> ConfigFlowResult:
        """Ask the new password."""
        entry = self._get_reauth_entry()
        errors: dict[str, str] = {}
        if user_input is not None:
            password = user_input[CONF_PASSWORD]
            if not (errors := await self._check(entry.data[CONF_HOST], password)):
                return self.async_update_reload_and_abort(
                    entry, data_updates={CONF_PASSWORD: password}
                )
        return self.async_show_form(
            step_id="reauth_confirm",
            data_schema=PASSWORD_SCHEMA,
            description_placeholders={"name": entry.title},
            errors=errors,
        )

    async def async_step_reconfigure(
        self, user_input: dict[str, Any] | None = None
    ) -> ConfigFlowResult:
        """Change address or password."""
        entry = self._get_reconfigure_entry()
        errors: dict[str, str] = {}
        if user_input is not None:
            data = user_input | {CONF_HOST: _clean_host(user_input[CONF_HOST])}
            if not (errors := await self._check(**data)):
                return self.async_update_reload_and_abort(
                    entry,
                    unique_id=self._board_id or entry.unique_id,
                    data_updates=data,
                )
        return self.async_show_form(
            step_id="reconfigure",
            data_schema=self.add_suggested_values_to_schema(
                USER_SCHEMA, {CONF_HOST: entry.data[CONF_HOST]}
            ),
            errors=errors,
        )
