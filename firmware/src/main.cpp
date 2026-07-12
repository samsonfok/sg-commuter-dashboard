#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>

#include <ctime>

#include "app_config.h"
#include "app_secrets.h"
#include "dashboard_data.h"
#include "layout.h"
#include "services/bus_service.h"
#include "widgets/buses.h"
#include "widgets/clock.h"
#include "widgets/mrt.h"
#include "widgets/weather.h"

EPaper epaper;

namespace {

bool connectWifi() {
  if (WIFI_SSID[0] == '\0') {
    Serial.println("[net] no WiFi credentials configured");
    return false;
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > WIFI_CONNECT_TIMEOUT_MS) {
      Serial.println("[net] WiFi connect timed out");
      return false;
    }
    delay(250);
  }
  return true;
}

// ETAs are computed as EstimatedArrival minus now, so the system clock
// must be set before fetching. Kept in UTC - the arrival timestamps carry
// their own +08:00 offset.
bool syncClock() {
  configTime(0, 0, NTP_SERVER);
  uint32_t start = millis();
  while (time(nullptr) < 1000000000) {  // pre-2001 epoch = not yet synced
    if (millis() - start > NTP_SYNC_TIMEOUT_MS) {
      Serial.println("[net] NTP sync timed out");
      return false;
    }
    delay(250);
  }
  return true;
}

// 2px outer border and panel divider: two concentric 1px rects, matching
// Python's BORDER_WIDTH=2 (TFT_eSPI's drawRect has no stroke-width
// parameter). Drawn outside the widgets, so both the boot render and the
// partial bus refresh need it.
void drawFrame() {
  epaper.drawRect(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, TFT_BLACK);
  epaper.drawRect(1, 1, CANVAS_WIDTH - 2, CANVAS_HEIGHT - 2, TFT_BLACK);
  epaper.drawLine(DIVIDER_X, 0, DIVIDER_X, CANVAS_HEIGHT, TFT_BLACK);
}

}  // namespace

void setup() {
  Serial.begin(115200);

  // fetchLiveBusStops leaves these untouched on failure, so the mock
  // defaults are the automatic fallback for any network/API problem.
  const BusStop *stops = MOCK_STOPS;
  uint8_t stopCount = MOCK_STOPS_COUNT;
  bool live = connectWifi() && syncClock() && fetchLiveBusStops(stops, stopCount);
  Serial.printf("[bus] rendering %s data\n", live ? "live" : "mock");

  Layout layout = buildLayout(stops, stopCount);

  epaper.begin();
  epaper.fillScreen(TFT_WHITE);
  drawFrame();

  renderBuses(epaper, layout);
  renderClock(epaper, layout.clock, layout.date);
  renderMrt(epaper, layout.mrtDividerY, layout.mrtHeader, layout.mrtRows, MOCK_LINES, MOCK_LINES_COUNT);
  renderWeather(epaper, layout.weatherDividerY, layout.weather, MOCK_WEATHER);

  epaper.update();
}

// Refetches bus arrivals every BUS_REFRESH_INTERVAL_MS and redraws only
// the left panel via ePaper partial refresh - the right panel's pixels
// stay untouched in the frame buffer and outside the update window
// (which spans x 0..DIVIDER_X-1, already 8px-aligned). On a failed fetch
// the last rendered data simply stays on screen until the next attempt.
void loop() {
  static uint32_t lastRefreshMs = millis();
  delay(250);
  if (millis() - lastRefreshMs < BUS_REFRESH_INTERVAL_MS) {
    return;
  }
  lastRefreshMs = millis();

  const BusStop *stops = nullptr;
  uint8_t stopCount = 0;
  if (!fetchLiveBusStops(stops, stopCount)) {
    Serial.println("[bus] refresh fetch failed, keeping last data");
    return;
  }

  // Stop row counts can change between fetches (e.g. a peak-only route
  // collapsing to its "no service" block), so the layout is rebuilt.
  Layout layout = buildLayout(stops, stopCount);

  epaper.fillRect(0, 0, DIVIDER_X, CANVAS_HEIGHT, TFT_WHITE);
  drawFrame();
  renderBuses(epaper, layout);
  epaper.updataPartial(0, 0, DIVIDER_X, CANVAS_HEIGHT);
  Serial.println("[bus] partial refresh rendered");
}
