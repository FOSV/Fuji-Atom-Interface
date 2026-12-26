// ------------------------------------------------------------------
// WiFi driver for the emulator
//
// QEMU does not emulate the radio. Here the functions of the WiFi driver are
// replaced (linker option --wrap, see wraps.txt) by a fake one with a single network
// in range, whose frames go through the Ethernet card that QEMU does emulate (OpenCores).
// Everything above, from the WiFi library of Arduino to Matter, is the real code.
// ------------------------------------------------------------------
#ifdef QEMU_TEST
#include <string.h>
#include <esp_event.h>
#include <esp_heap_caps.h>
#include <esp_mac.h>
#include <esp_rom_sys.h>
#include <esp_private/wifi.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <soc/soc.h>

#define REG(o)    (*(volatile uint32_t *)(DR_REG_EMAC_BASE + (o)))
#define DESC(i)   ((volatile uint32_t *)(DR_REG_EMAC_BASE + 0x400 + 8 * (i)))
#define NRX 16
#define BUF 1600

static wifi_mode_t mode = WIFI_MODE_NULL;
static wifi_config_t cfg[2];
static bool started, up;
static volatile bool router = true;       // see router_frame()
static wifi_rxcb_t rxcb;
static uint8_t *txbuf, *rxbuf[NRX];
static SemaphoreHandle_t txm;
static const uint8_t BSSID[6] = {2, 0, 0, 0, 0, 1};

static void post(int32_t id, const void *d, size_t n) { esp_event_post(WIFI_EVENT, id, d, n, portMAX_DELAY); }

// The host turns the router off and on with an Ethernet frame of type 0x88B5: the first
// byte is 1 for on, 0 for off; the second is the reason of the disconnection
static bool router_frame(const uint8_t *b, uint32_t len) {
  if (len < 16 || b[12] != 0x88 || b[13] != 0xB5) return false;
  router = b[14];
  esp_rom_printf("[wifi] router %s\n", router ? "on" : "off");
  if (!router && up) {
    up = false;
    wifi_event_sta_disconnected_t d = {.reason = b[15]};
    post(WIFI_EVENT_STA_DISCONNECTED, &d, sizeof(d));
  }
  return true;
}

static void rx_task(void *arg) {
  int i = 0;
  for (;;) {
    volatile uint32_t *d = DESC(1 + i);
    uint32_t v = d[0];
    if (v & 0x8000) { vTaskDelay(1); continue; }
    uint32_t len = v >> 16;
    uint8_t *b = malloc(len ? len : 1);
    if (router_frame(rxbuf[i], len)) free(b);
    else if (b && up && rxcb) { memcpy(b, rxbuf[i], len); rxcb(b, len, b); }
    else free(b);
    d[0] = 0x8000 | (i == NRX - 1 ? 0x2000 : 0);
    i = (i + 1) % NRX;
  }
}

static void mac_begin(void) {
  if (txbuf) return;
  txm = xSemaphoreCreateMutex();
  REG(0x00) |= 1 << 11; REG(0x00) &= ~(1 << 11);
  txbuf = heap_caps_calloc(1, BUF, MALLOC_CAP_DMA);
  REG(0x20) = 1;
  DESC(0)[1] = (uint32_t)txbuf;
  DESC(0)[0] = 0x2000;
  for (int i = 0; i < NRX; i++) {
    rxbuf[i] = heap_caps_calloc(1, BUF, MALLOC_CAP_DMA);
    DESC(1 + i)[1] = (uint32_t)rxbuf[i];
    DESC(1 + i)[0] = 0x8000 | (i == NRX - 1 ? 0x2000 : 0);
  }
  REG(0x18) = 64 << 16 | 1536;
  REG(0x00) |= 0xa000 | 1 << 5 | 3;
  xTaskCreatePinnedToCore(rx_task, "fakewifi", 4096, NULL, 23, NULL, 0);
}

static void connect_task(void *arg) {
  vTaskDelay(pdMS_TO_TICKS(300));
  if (!router || strcmp((char *)cfg[0].sta.ssid, QEMU_SSID)) {
    wifi_event_sta_disconnected_t d = {.reason = WIFI_REASON_NO_AP_FOUND};
    post(WIFI_EVENT_STA_DISCONNECTED, &d, sizeof(d));
  } else {
    up = true;
    wifi_event_sta_connected_t c = {.channel = 1, .authmode = WIFI_AUTH_WPA2_PSK};
    c.ssid_len = strlen(QEMU_SSID);
    memcpy(c.ssid, QEMU_SSID, c.ssid_len);
    memcpy(c.bssid, BSSID, 6);
    post(WIFI_EVENT_STA_CONNECTED, &c, sizeof(c));
  }
  vTaskDelete(NULL);
}

static void scan_task(void *arg) {
  vTaskDelay(pdMS_TO_TICKS(500));
  wifi_event_sta_scan_done_t d = {.number = router};
  post(WIFI_EVENT_SCAN_DONE, &d, sizeof(d));
  vTaskDelete(NULL);
}

static void fill_ap(wifi_ap_record_t *r) {
  memset(r, 0, sizeof(*r));
  strcpy((char *)r->ssid, QEMU_SSID);
  memcpy(r->bssid, BSSID, 6);
  r->primary = 1; r->rssi = -50; r->authmode = WIFI_AUTH_WPA2_PSK; r->phy_11n = 1;
}

// one line for each call, to follow the start of the WiFi on the serial port
#define TRACE() esp_rom_printf("[wifi] %s\n", __func__ + 7)
#define W(name) __wrap_##name
esp_err_t W(esp_wifi_init)(const wifi_init_config_t *c) { TRACE(); mac_begin(); return ESP_OK; }
esp_err_t W(esp_wifi_deinit)(void) { return ESP_OK; }
esp_err_t W(esp_wifi_set_mode)(wifi_mode_t m) { TRACE();
  wifi_mode_t old = mode; mode = m;
  if (started) {
    if ((m & 1) && !(old & 1)) post(WIFI_EVENT_STA_START, NULL, 0);
    if (!(m & 1) && (old & 1)) { up = false; post(WIFI_EVENT_STA_STOP, NULL, 0); }
    if ((m & 2) && !(old & 2)) post(WIFI_EVENT_AP_START, NULL, 0);
    if (!(m & 2) && (old & 2)) post(WIFI_EVENT_AP_STOP, NULL, 0);
  }
  return ESP_OK;
}
esp_err_t W(esp_wifi_get_mode)(wifi_mode_t *m) { *m = mode; return ESP_OK; }
esp_err_t W(esp_wifi_start)(void) { TRACE();
  if (started) return ESP_OK;
  started = true;
  if (mode & 1) post(WIFI_EVENT_STA_START, NULL, 0);
  if (mode & 2) post(WIFI_EVENT_AP_START, NULL, 0);
  return ESP_OK;
}
esp_err_t W(esp_wifi_stop)(void) { TRACE(); started = up = false; return ESP_OK; }
esp_err_t W(esp_wifi_restore)(void) { memset(cfg, 0, sizeof(cfg)); return ESP_OK; }
esp_err_t W(esp_wifi_connect)(void) { TRACE(); if (!up) xTaskCreate(connect_task, "conn", 3072, NULL, 5, NULL); return ESP_OK; }
esp_err_t W(esp_wifi_disconnect)(void) { TRACE();
  if (up) {
    up = false;
    wifi_event_sta_disconnected_t d = {.reason = WIFI_REASON_ASSOC_LEAVE};
    post(WIFI_EVENT_STA_DISCONNECTED, &d, sizeof(d));
  }
  return ESP_OK;
}
esp_err_t W(esp_wifi_set_config)(wifi_interface_t i, wifi_config_t *c) { TRACE(); cfg[i & 1] = *c; return ESP_OK; }
esp_err_t W(esp_wifi_get_config)(wifi_interface_t i, wifi_config_t *c) { *c = cfg[i & 1]; return ESP_OK; }
esp_err_t W(esp_wifi_scan_start)(const wifi_scan_config_t *c, bool block) { TRACE(); xTaskCreate(scan_task, "scan", 3072, NULL, 5, NULL); return ESP_OK; }
esp_err_t W(esp_wifi_scan_get_ap_num)(uint16_t *n) { *n = router; return ESP_OK; }
esp_err_t W(esp_wifi_scan_get_ap_records)(uint16_t *n, wifi_ap_record_t *r) { if (*n && router) { fill_ap(r); *n = 1; } else *n = 0; return ESP_OK; }
esp_err_t W(esp_wifi_sta_get_ap_info)(wifi_ap_record_t *r) { if (!up) return ESP_ERR_WIFI_NOT_CONNECT; fill_ap(r); return ESP_OK; }
esp_err_t W(esp_wifi_ap_get_sta_list)(wifi_sta_list_t *l) { memset(l, 0, sizeof(*l)); return ESP_OK; }
esp_err_t W(esp_wifi_get_mac)(wifi_interface_t i, uint8_t *m) { return esp_read_mac(m, i == WIFI_IF_AP ? ESP_MAC_WIFI_SOFTAP : ESP_MAC_WIFI_STA); }
esp_err_t W(esp_wifi_set_mac)(wifi_interface_t i, const uint8_t *m) { return ESP_OK; }
esp_err_t W(esp_wifi_set_storage)(wifi_storage_t s) { return ESP_OK; }
esp_err_t W(esp_wifi_set_ps)(wifi_ps_type_t t) { return ESP_OK; }
esp_err_t W(esp_wifi_get_ps)(wifi_ps_type_t *t) { *t = WIFI_PS_NONE; return ESP_OK; }
esp_err_t W(esp_wifi_set_protocol)(wifi_interface_t i, uint8_t p) { return ESP_OK; }
esp_err_t W(esp_wifi_get_protocol)(wifi_interface_t i, uint8_t *p) { *p = 7; return ESP_OK; }
esp_err_t W(esp_wifi_get_max_tx_power)(int8_t *p) { *p = 78; return ESP_OK; }
esp_err_t W(esp_wifi_set_max_tx_power)(int8_t p) { return ESP_OK; }
esp_err_t W(esp_wifi_get_channel)(uint8_t *p, wifi_second_chan_t *s) { *p = 1; *s = 0; return ESP_OK; }
esp_err_t W(esp_wifi_get_country)(wifi_country_t *c) { memset(c, 0, sizeof(*c)); return ESP_OK; }
esp_err_t W(esp_wifi_set_bandwidth)(wifi_interface_t i, wifi_bandwidth_t b) { return ESP_OK; }
esp_err_t W(esp_wifi_statis_dump)(uint32_t m) { return ESP_OK; }
esp_err_t W(esp_wifi_internal_reg_rxcb)(wifi_interface_t i, wifi_rxcb_t fn) { if (i == WIFI_IF_STA) rxcb = fn; return ESP_OK; }
void W(esp_wifi_internal_free_rx_buffer)(void *b) { free(b); }
esp_err_t W(esp_wifi_internal_reg_netstack_buf_cb)(wifi_netstack_buf_ref_cb_t r, wifi_netstack_buf_free_cb_t f) { return ESP_OK; }
esp_err_t W(esp_wifi_internal_set_sta_ip)(void) { return ESP_OK; }
// After a software reset QEMU keeps a timer interrupt pending and the IDF crashes at
// the start: wait here for the emulator to be started again by the host
void W(esp_restart)(void) {
  vTaskDelay(pdMS_TO_TICKS(500));
  esp_rom_printf("[restart]\n");
  for (;;) vTaskDelay(1000);
}
// The peripheral that drives the RGB LED is not emulated either
void W(rgbLedWrite)(uint8_t pin, uint8_t r, uint8_t g, uint8_t b) {}
int W(esp_wifi_internal_tx)(wifi_interface_t i, void *b, uint16_t len) {
  if (i != WIFI_IF_STA || !up || len > BUF) return ESP_ERR_WIFI_NOT_CONNECT;
  xSemaphoreTake(txm, portMAX_DELAY);
  memcpy(txbuf, b, len);
  if (len < 60) { memset(txbuf + len, 0, 60 - len); len = 60; }
  DESC(0)[0] = (uint32_t)len << 16 | 0xa000;     // sent at once
  xSemaphoreGive(txm);
  return ESP_OK;
}
#endif
