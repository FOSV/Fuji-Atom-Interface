"""Adding an Atom from the user interface."""

from conftest import DATA, DISCOVERY, HOST
from pytest_homeassistant_custom_component.common import MockConfigEntry

from homeassistant.config_entries import SOURCE_HOMEKIT, SOURCE_USER


async def start(hass, source, data=None):
    return await hass.config_entries.flow.async_init(
        "fuji_atom", context={"source": source}, data=data
    )


async def test_user(hass, atom):
    result = await start(hass, SOURCE_USER)
    wrong = {"host": f"http://{HOST}:8080/", "password": "wrong1"}
    result = await hass.config_entries.flow.async_configure(result["flow_id"], wrong)
    assert result["errors"] == {"base": "invalid_auth"}

    result = await hass.config_entries.flow.async_configure(
        result["flow_id"], wrong | {"password": "fujiatom"}
    )
    assert result["type"] == "create_entry"
    assert result["data"] == DATA

    result = await start(hass, SOURCE_USER)
    result = await hass.config_entries.flow.async_configure(result["flow_id"], DATA)
    assert result["reason"] == "already_configured"


async def test_cannot_connect(hass, socket_enabled, monkeypatch):
    monkeypatch.setattr("custom_components.fuji_atom.api.WEB_PORT", 1)
    result = await start(hass, SOURCE_USER)
    result = await hass.config_entries.flow.async_configure(result["flow_id"], DATA)
    assert result["errors"] == {"base": "cannot_connect"}


async def test_discovery(hass, atom):
    result = await start(hass, SOURCE_HOMEKIT, DISCOVERY)
    assert result["step_id"] == "confirm"
    result = await hass.config_entries.flow.async_configure(
        result["flow_id"], {"password": "fujiatom"}
    )
    assert result["type"] == "create_entry"
    assert result["title"] == "Condizionatore"
    assert result["result"].unique_id == "11:22:33:44:55:66"


async def test_discovery_follows_address(hass, atom):
    entry = MockConfigEntry(
        domain="fuji_atom",
        unique_id="11:22:33:44:55:66",
        data=DATA | {"host": "192.0.2.1"},
    )
    entry.add_to_hass(hass)
    result = await start(hass, SOURCE_HOMEKIT, DISCOVERY)
    assert result["reason"] == "already_configured"
    assert entry.data["host"] == HOST


async def test_discovery_of_manual_entry(hass, entry):
    result = await start(hass, SOURCE_HOMEKIT, DISCOVERY)
    assert result["reason"] == "already_configured"
    assert entry.unique_id == "11:22:33:44:55:66"


async def test_reconfigure(hass, atom, entry):
    result = await entry.start_reconfigure_flow(hass)
    result = await hass.config_entries.flow.async_configure(result["flow_id"], DATA)
    assert result["reason"] == "reconfigure_successful"
    await hass.async_block_till_done()


async def test_password_changed(hass, atom, entry):
    atom.password, atom.token = "newpassword", "f" * 32
    await entry.runtime_data.async_refresh()
    await hass.async_block_till_done()
    (flow,) = hass.config_entries.flow.async_progress()
    assert flow["step_id"] == "reauth_confirm"
    result = await hass.config_entries.flow.async_configure(
        flow["flow_id"], {"password": "newpassword"}
    )
    assert result["reason"] == "reauth_successful"
    await hass.async_block_till_done()
    assert entry.state.value == "loaded"
    assert entry.data["password"] == "newpassword"
