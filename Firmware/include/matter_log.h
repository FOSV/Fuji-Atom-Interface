#pragma once
// ------------------------------------------------------------------
// Event log of the Matter build, shown on the status page. It has the same
// WEBLOG and LOG0 macros that HomeSpan gives to the HomeKit build.
// WEBLOG can be called from any task.
// ------------------------------------------------------------------

#include <Arduino.h>
#include <esp_timer.h>
#include <time.h>

#define WEBLOG_ROWS  40
#define WEBLOG_LEN   96

struct WebLogRow { uint32_t up; time_t t; char text[WEBLOG_LEN]; };
static WebLogRow webLogBuf[WEBLOG_ROWS];
static uint32_t  webLogCount = 0;
static SemaphoreHandle_t webLogMtx = xSemaphoreCreateMutex();

static void webLogAdd(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void webLogAdd(const char *fmt, ...) {
  if (xSemaphoreTake(webLogMtx, pdMS_TO_TICKS(100)) != pdTRUE) return;
  WebLogRow &r = webLogBuf[webLogCount++ % WEBLOG_ROWS];
  r.up = esp_timer_get_time() / 1000000;
  r.t  = time(nullptr);
  va_list a;
  va_start(a, fmt);
  vsnprintf(r.text, sizeof(r.text), fmt, a);
  va_end(a);
  Serial.printf("[%lu] %s\n", (unsigned long)r.up, r.text);
  xSemaphoreGive(webLogMtx);
}

#define WEBLOG(format, ...) webLogAdd(format __VA_OPT__(,) __VA_ARGS__)
#define LOG0(format, ...)   Serial.printf(format __VA_OPT__(,) __VA_ARGS__)

// Table rows, newest first
static void webLogRows(String &out) {
  if (xSemaphoreTake(webLogMtx, pdMS_TO_TICKS(500)) != pdTRUE) return;
  uint32_t n = min(webLogCount, (uint32_t)WEBLOG_ROWS);
  for (uint32_t i = 1; i <= n; i++) {
    const WebLogRow &r = webLogBuf[(webLogCount - i) % WEBLOG_ROWS];
    char b[32];
    if (r.t > 1767225600) {                       // clock already set
      struct tm t;
      localtime_r(&r.t, &t);
      strftime(b, sizeof(b), "%d/%m %H:%M:%S", &t);
    } else {
      snprintf(b, sizeof(b), "+%lu s", (unsigned long)r.up);
    }
    out += "<tr><td>"; out += b; out += "</td><td>";
    for (const char *c = r.text; *c; c++) {
      if (*c == '<') out += "&lt;"; else if (*c == '&') out += "&amp;"; else out += *c;
    }
    out += "</td></tr>";
  }
  xSemaphoreGive(webLogMtx);
}

#define STATUS_HEAD \
  "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">" \
  "<title>Fuji-Atom</title><style>:root{color-scheme:light dark}body{font:15px -apple-system,system-ui,sans-serif;max-width:640px;margin:16px auto;padding:0 12px}" \
  "td{padding:5px 8px;border-bottom:1px solid #8884;vertical-align:top}table{width:100%;border-collapse:collapse}h2{font-size:17px}</style></head>" \
  "<body><p><a href=\"/settings\">&lsaquo; Fuji-Atom</a></p><table>"
