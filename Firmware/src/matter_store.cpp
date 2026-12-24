#ifdef USE_MATTER
// ------------------------------------------------------------------
// Where Matter keeps its data
//
// The "nvs" partition is only 20 KB and already holds WiFi, settings and, for
// who comes from the HomeKit firmware, the HomeKit pairing. Matter needs more
// than what is left, so its namespaces go to the "spiffs" partition (128 KB),
// which no version of this firmware uses. The partition table does not change:
// it is possible to go from one firmware to the other from the web page, and
// each one finds its own pairing again.
//
// The Matter libraries are precompiled with the partition name "nvs", so the
// call is redirected by the linker (--wrap in platformio.ini).
// ------------------------------------------------------------------

#include <nvs.h>
#include <nvs_flash.h>
#include <esp_partition.h>
#include <string.h>

static bool ready = false;

static bool matterNamespace(const char *ns) {
  return !strncmp(ns, "chip-", 5) || !strcmp(ns, "CHIP_KVS") || !strcmp(ns, "esp_matter_kvs") ||
         !strcmp(ns, "node") || !strncmp(ns, "endpoint_", 9);
}

extern "C" esp_err_t __real_nvs_open_from_partition(const char *, const char *, nvs_open_mode_t, nvs_handle_t *);
extern "C" esp_err_t __wrap_nvs_open_from_partition(const char *part, const char *ns, nvs_open_mode_t mode, nvs_handle_t *h) {
  return __real_nvs_open_from_partition(ready && matterNamespace(ns) ? "spiffs" : part, ns, mode, h);
}

// To call before Matter starts. If it fails, Matter must not be started.
esp_err_t matterStoreInit() {
  const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
  if (!p) return ESP_ERR_NOT_FOUND;
  esp_err_t e = nvs_flash_init_partition_ptr(p);
  if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {     // not our data
    e = esp_partition_erase_range(p, 0, p->size);
    if (e == ESP_OK) e = nvs_flash_init_partition_ptr(p);
  }
  ready = e == ESP_OK;
  return e;
}
#endif
