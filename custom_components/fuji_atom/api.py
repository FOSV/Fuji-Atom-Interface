"""Client of the JSON API served by the Fuji-Atom firmware on port 8080."""

from __future__ import annotations

import asyncio
from typing import Any

import aiohttp
from yarl import URL

from .const import WEB_PORT

COOKIE = "fa_s"
TIMEOUT = aiohttp.ClientTimeout(total=10)


class FujiAtomError(Exception):
    """The Atom cannot be reached or gave an unexpected answer."""


class FujiAtomAuthError(FujiAtomError):
    """The web password is wrong."""


class FujiAtomRejected(FujiAtomError):
    """The Atom refused the values of a command."""


def board_id(state: dict[str, Any]) -> str | None:
    """Return the MAC address of the board, None with firmware older than 3.0."""
    value = str(state.get("id", ""))
    return value if value.strip("0") else None


class FujiAtomClient:
    """One Atom. Its web server handles one request at a time."""

    def __init__(
        self, session: aiohttp.ClientSession, host: str, password: str
    ) -> None:
        """Set up the client."""
        self._session = session
        self.url = URL.build(scheme="http", host=host, port=WEB_PORT)
        self._password = password
        self._token: str | None = None
        self._lock = asyncio.Lock()

    async def _send(
        self, method: str, path: str, data: dict[str, Any] | None = None
    ) -> tuple[int, Any]:
        """Send one request, return the HTTP status and the decoded body."""
        # The connection is closed every time, to leave the Atom's few sockets free
        headers = {"Connection": "close"}
        if self._token:
            headers["Cookie"] = f"{COOKIE}={self._token}"
        try:
            async with self._session.request(
                method,
                self.url.with_path(path),
                data=data,
                headers=headers,
                allow_redirects=False,
                timeout=TIMEOUT,
            ) as resp:
                if path == "/login":
                    cookie = resp.cookies.get(COOKIE)
                    return resp.status, cookie.value if cookie else None
                if resp.status == 200:
                    return 200, await resp.json(content_type=None)
                return resp.status, await resp.text()
        except (aiohttp.ClientError, TimeoutError, ValueError) as err:
            raise FujiAtomError(
                f"{method} {path}: {err or type(err).__name__}"
            ) from err

    async def _login(self) -> None:
        """Get the session cookie, valid until the password is changed."""
        self._token = None
        status, token = await self._send("POST", "/login", {"p": self._password})
        if status != 302:
            raise FujiAtomError(f"POST /login: HTTP {status}")
        if not token:
            raise FujiAtomAuthError("Wrong web password")
        self._token = token

    async def _call(
        self, method: str, path: str, data: dict[str, Any] | None = None
    ) -> dict[str, Any]:
        async with self._lock:
            if not self._token:
                await self._login()
            status, body = await self._send(method, path, data)
            if status == 401:
                await self._login()
                status, body = await self._send(method, path, data)
        if status in (400, 409):
            raise FujiAtomRejected(str(body))
        if status != 200 or not isinstance(body, dict):
            raise FujiAtomError(f"{method} {path}: HTTP {status}")
        return body

    async def state(self) -> dict[str, Any]:
        """Return the whole state."""
        state = await self._call("GET", "/api/state")
        if "bound" not in state or "mode" not in state:
            raise FujiAtomError("GET /api/state: not a Fuji-Atom")
        return state

    async def set(self, **values: Any) -> None:
        """Send a command to the air conditioner."""
        await self._call("POST", "/api/set", values)

    async def set_timer(self, **minutes: int) -> None:
        """Start (or cancel, with 0) the "on" and "off" timers."""
        await self._call("POST", "/api/timer", minutes)

    async def schedule(self) -> dict[str, Any]:
        """Return the weekly schedule."""
        return await self._call("GET", "/api/schedule")

    async def set_schedule(self, **values: Any) -> dict[str, Any]:
        """Change the weekly schedule and return the new one."""
        return await self._call("POST", "/api/schedule", values)

    async def set_settings(self, **values: Any) -> None:
        """Change the firmware settings."""
        await self._call("POST", "/api/settings", values)
