"""Fixtures: a simulated Atom and the integration connected to it."""

from ipaddress import ip_address

from aiohttp.test_utils import TestServer
from fake_atom import FakeAtom
import pytest
from pytest_homeassistant_custom_component.common import MockConfigEntry

from custom_components.fuji_atom import api
from homeassistant.helpers.service_info.zeroconf import ZeroconfServiceInfo

HOST = "127.0.0.1"
DATA = {"host": HOST, "password": "fujiatom"}
DISCOVERY = ZeroconfServiceInfo(
    ip_address=ip_address(HOST),
    ip_addresses=[ip_address(HOST)],
    port=80,
    hostname="FujiAtom-112233445566.local.",
    type="_hap._tcp.local.",
    name="Condizionatore._hap._tcp.local.",
    properties={"md": "Fuji-Atom HK", "id": "11:22:33:44:55:66", "sf": "0"},
)

BOARD_ID = "a1b2c3d4e5f6"
MATTER_DISCOVERY = ZeroconfServiceInfo(
    ip_address=ip_address(HOST),
    ip_addresses=[ip_address(HOST)],
    port=8080,
    hostname="FujiAtom-E5F6.local.",
    type="_fujiatom._tcp.local.",
    name="Fuji-Atom E5F6._fujiatom._tcp.local.",
    properties={"id": BOARD_ID, "fw": "3.0.0"},
)


@pytest.fixture(autouse=True)
def _custom_integrations(enable_custom_integrations):
    """Load custom_components."""


@pytest.fixture
async def atom(socket_enabled, monkeypatch):
    """Start a simulated Atom."""
    fake = FakeAtom()
    server = TestServer(fake.app(), host=HOST)
    await server.start_server()
    monkeypatch.setattr(api, "WEB_PORT", server.port)
    yield fake
    await server.close()


@pytest.fixture
async def entry(hass, atom):
    """Set up the integration."""
    config_entry = MockConfigEntry(domain="fuji_atom", title="Clima", data=DATA)
    config_entry.add_to_hass(hass)
    assert await hass.config_entries.async_setup(config_entry.entry_id)
    await hass.async_block_till_done()
    yield config_entry
    await hass.config_entries.async_unload(config_entry.entry_id)
