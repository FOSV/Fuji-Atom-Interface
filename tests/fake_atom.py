"""Simulated Atom: the HTTP API of Firmware/src/main.cpp, without hardware.

Also runs by itself, to try the integration by hand:
    python tests/fake_atom.py [port]
"""

from __future__ import annotations

import asyncio
import sys
import time

from aiohttp import web

TOKEN = "0123456789abcdef0123456789abcdef"


class FakeAtom:
    """State and handlers. Commands take effect after "delay" seconds, as on the unit."""

    def __init__(self, delay: float = 0) -> None:
        """Set the initial state."""
        self.delay = delay
        self.password = "fujiatom"
        self.token = TOKEN
        self.ignore_commands = False
        self.features = {"swing": False, "louver": False}
        self.ac = {
            "bound": True,
            "on": False,
            "mode": "cool",
            "temp": 24,
            "room": 27,
            "fan": "low",
            "eco": False,
            "swing": False,
            "error": 0,
        }
        self.timers = {"on": 0.0, "off": 0.0}
        self.schedule = {
            "on": False,
            "items": "1,31,420,1,1,25,2;0,96,1380,0,0,24,0",
            "skip": 0,
        }
        self.next_event = None
        self.identity: dict[str, str] = {}  # {"fw": ..., "id": ...} from firmware 3.0
        self.notices: dict = {}  # {"errcode", "standby", "filter"} from firmware 3.3
        self.settings = {"autodet": True, "diag": False}
        self.requests: list[tuple[str, dict[str, str]]] = []

    def app(self) -> web.Application:
        """Return the web application."""
        app = web.Application()
        app.router.add_post("/login", self._login)
        app.router.add_get("/api/state", self._state)
        app.router.add_post("/api/set", self._set)
        app.router.add_post("/api/timer", self._timer)
        app.router.add_get("/api/schedule", self._get_schedule)
        app.router.add_post("/api/schedule", self._post_schedule)
        app.router.add_post("/api/settings", self._post_settings)
        return app

    def _check(self, request: web.Request) -> None:
        if f"fa_s={self.token}" not in request.headers.get("Cookie", ""):
            raise web.HTTPUnauthorized(text="E_AUTH")

    async def _form(self, request: web.Request) -> dict[str, str]:
        self._check(request)
        form = {k: str(v) for k, v in (await request.post()).items()}
        self.requests.append((request.path, form))
        return form

    async def _login(self, request: web.Request) -> web.Response:
        form = await request.post()
        if form.get("p") != self.password:
            return web.Response(status=302, headers={"Location": "/login?e=1&r=/"})
        return web.Response(
            status=302,
            headers={
                "Location": "/",
                "Set-Cookie": f"fa_s={self.token}; Max-Age=31536000; Path=/; HttpOnly; SameSite=Lax",
            },
        )

    def _common(self) -> dict:
        now = time.monotonic()
        items = self.schedule["items"]
        return {
            "clock": {"ok": True, "wd": 0, "min": 0},
            "timer": {k: max(0, int(t - now)) for k, t in self.timers.items()},
            "week": {
                "on": self.schedule["on"],
                "n": len(items.split(";")) if items else 0,
                "next": self.next_event if self.schedule["on"] else None,
            },
        }

    async def _state(self, request: web.Request) -> web.Response:
        self._check(request)
        return web.json_response(
            self.ac
            | self.identity
            | self.notices
            | self._common()
            | {"tz": "CET-1CEST,M3.5.0,M10.5.0/3"}
            | self.settings
            | {
                "feat": {
                    k: {"name": k, "on": on, "det": False, "dis": False}
                    for k, on in self.features.items()
                }
            }
        )

    async def _set(self, request: web.Request) -> web.Response:
        form = await self._form(request)
        new: dict = {}
        if "power" in form:
            new["on"] = form["power"] == "1"
        if form.get("mode") in ("auto", "cool", "heat", "dry", "fan"):
            new |= {"on": True, "mode": form["mode"]}
        if "temp" in form:
            new["temp"] = min(30, max(16, int(form["temp"])))
        if form.get("fan") in ("auto", "quiet", "low", "med", "high"):
            new["fan"] = form["fan"]
        if "eco" in form:
            new["eco"] = form["eco"] == "1"
        if "swing" in form and self.features["swing"]:
            new["swing"] = form["swing"] == "1"
        if not self.ignore_commands:
            if self.delay:
                asyncio.get_running_loop().call_later(self.delay, self.ac.update, new)
            else:
                self.ac.update(new)
        return web.json_response({"ok": True})

    async def _timer(self, request: web.Request) -> web.Response:
        form = await self._form(request)
        for key in ("on", "off"):
            if key in form:
                minutes = min(1440, max(0, int(form[key])))
                self.timers[key] = time.monotonic() + minutes * 60 if minutes else 0
        return web.json_response({"ok": True})

    async def _get_schedule(self, request: web.Request) -> web.Response:
        self._check(request)
        return web.json_response(
            {"items": self.schedule["items"], "max": 28, "skip": self.schedule["skip"]}
            | self._common()
        )

    async def _post_schedule(self, request: web.Request) -> web.Response:
        form = await self._form(request)
        for item in filter(None, form.get("items", "").split(";")):
            values = [int(v) for v in item.split(",")]
            limits = ((0, 1), (1, 127), (0, 1439), (0, 2), (0, 4), (16, 30), (0, 5))
            if len(values) != 7 or any(
                not low <= v <= high
                for v, (low, high) in zip(values, limits, strict=True)
            ):
                return web.Response(status=400, text="E_ITEMS")
        if "items" in form:
            self.schedule["items"] = form["items"]
        if "skip" in form:
            self.schedule["skip"] = int(form["skip"]) & 127
        if "on" in form:
            self.schedule["on"] = form["on"] == "1"
        return await self._get_schedule(request)

    async def _post_settings(self, request: web.Request) -> web.Response:
        form = await self._form(request)
        for key in ("autodet", "diag"):
            if key in form:
                self.settings[key] = form[key] == "1"
        return web.json_response({"ok": True})


if __name__ == "__main__":
    atom = FakeAtom(delay=4)
    atom.identity = {"fw": "3.4.0", "id": "a1b2c3d4e5f6"}
    atom.notices = {"errcode": "", "standby": False, "filter": False}
    atom.next_event = {
        "in": 36000,
        "wd": 0,
        "min": 420,
        "act": 1,
        "mode": 1,
        "temp": 25,
    }
    web.run_app(atom.app(), port=int(sys.argv[1]) if len(sys.argv) > 1 else 8080)
