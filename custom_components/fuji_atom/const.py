"""Constants of the Fuji-Atom integration."""

from datetime import timedelta

DOMAIN = "fuji_atom"
WEB_PORT = 8080

CONF_HAP_ID = "hap_id"  # identifier in the HomeKit announcement

SCAN_INTERVAL = timedelta(seconds=10)

# The unit applies a command a few seconds later and until then the Atom still
# reports the old state: a value just sent is shown for this long (seconds),
# unless the Atom confirms it before.
HOLD_SECONDS = 9

TEMP_MIN = 16
TEMP_MAX = 30
TIMER_MAX = 1440
