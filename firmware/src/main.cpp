#include <Arduino.h>
#include <TFT_eSPI.h>
#include <WiFi.h>

#include <ctime>

#include "app_config.h"
#include "app_secrets.h"
#include "dashboard_data.h"
#include "layout.h"
#include "services/bus_service.h"
#include "services/mrt_service.h"
#include "services/weather_service.h"
#include "widgets/buses.h"
#include "widgets/clock.h"
#include "widgets/mrt.h"
#include "widgets/weather.h"

EPaper epaper;

namespace {

// Port of app.py's RefreshSchedule: gates a data source behind its own
// refresh interval, independently of every other source. millis()-based
// with wrap-safe subtraction.
struct RefreshSchedule {
  uint32_t intervalMs;
  uint32_t lastFetchedAtMs = 0;
  bool everFetched = false;

  // Slack of two ticks: render cycles are minute-aligned (see loop), so a
  // 60s interval checked ~60s apart would otherwise skip a whole minute
  // whenever jitter lands the check a hair early.
  bool due(uint32_t nowMs) const {
    return !everFetched || (nowMs - lastFetchedAtMs) >= intervalMs - 2 * SCHEDULER_TICK_MS;
  }
  void markFetched(uint32_t nowMs) {
    everFetched = true;
    lastFetchedAtMs = nowMs;
  }
};

RefreshSchedule busSchedule{BUS_REFRESH_INTERVAL_MS};
RefreshSchedule weatherSchedule{WEATHER_REFRESH_INTERVAL_MS};
RefreshSchedule mrtSchedule{MRT_REFRESH_INTERVAL_MS};

// Last result per source, rendered on every cycle whether or not that
// source was due (the firmware equivalent of RefreshSchedule._result).
// Bus pointers stay valid across failed refetches because bus_service
// double-buffers its storage.
const BusStop *gBusStops = MOCK_STOPS;
uint8_t gBusStopCount = MOCK_STOPS_COUNT;
bool gBusLive = false;        // gBusStops points at live (possibly stale) data
bool gBusUsingCache = false;  // last refetch failed, still showing older live data
time_t gBusLastUpdated = 0;   // UTC epoch of last successful bus fetch

Weather gWeather = MOCK_WEATHER;
bool gWeatherUsingCache = false;
time_t gWeatherLastUpdated = 0;  // UTC epoch of last successful weather fetch

const MrtLine *gMrtLines = nullptr;
uint8_t gMrtLineCount = 0;
MrtDataStatus gMrtDataStatus = MrtDataStatus::Mock;
time_t gMrtLastUpdated = 0;  // UTC epoch of last successful MRT fetch

// gBusLastUpdated/gWeatherLastUpdated/gMrtLastUpdated are tracked
// independently per source (not just one dashboard-wide timestamp) so a
// future diagnostics view can tell which specific source has gone stale,
// rather than only knowing "something" is out of date. Not rendered
// anywhere yet.

const char *mrtStatusName(MrtDataStatus status) {
  switch (status) {
    case MrtDataStatus::Live:
      return "live";
    case MrtDataStatus::Cached:
      return "cached";
    default:
      return "mock";
  }
}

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
// their own +08:00 offset. configTime starts the SNTP service, which
// keeps retrying/re-syncing in the background, so it must run at boot
// even when WiFi is down: a device that boots offline then syncs the
// moment the network appears, without a reboot.
void startSntp() {
  configTime(0, 0, NTP_SERVER);
  Serial.println("[net] SNTP started");
}

// Blocks until the first SNTP sync lands (or times out). Only worth
// calling when WiFi is connected - without a network the wait would
// always burn the full timeout.
bool waitForClockSync() {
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

bool clockSynced() { return time(nullptr) >= 1000000000; }

// SGT wall time for display. Singapore is UTC+8 with no DST, so shifting
// the UTC epoch is safe; the system clock itself stays UTC because the
// bus ETA math depends on it.
struct tm sgtFromEpoch(time_t utc) {
  time_t shifted = utc + 8 * 3600;
  struct tm out;
  gmtime_r(&shifted, &out);
  return out;
}

// 2px outer border and panel divider: two concentric 1px rects, matching
// Python's BORDER_WIDTH=2 (TFT_eSPI's drawRect has no stroke-width
// parameter). Drawn outside the widgets.
void drawFrame() {
  epaper.drawRect(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, TFT_BLACK);
  epaper.drawRect(1, 1, CANVAS_WIDTH - 2, CANVAS_HEIGHT - 2, TFT_BLACK);
  epaper.drawLine(DIVIDER_X, 0, DIVIDER_X, CANVAS_HEIGHT, TFT_BLACK);
}

// Fetches every source whose own schedule is due; sources not due keep
// serving their previous result with no network request (app.py's
// per-source RefreshSchedule.get()). A schedule is marked fetched even on
// failure so a broken source retries on its interval, not every tick.
void fetchDueSources(uint32_t nowMs) {
  if (busSchedule.due(nowMs)) {
    busSchedule.markFetched(nowMs);
    const BusStop *stops = nullptr;
    uint8_t stopCount = 0;
    if (fetchLiveBusStops(stops, stopCount)) {
      gBusStops = stops;
      gBusStopCount = stopCount;
      gBusLive = true;
      gBusUsingCache = false;
      gBusLastUpdated = time(nullptr);
    } else {
      // Before any live success this stays mock (not "cached"); after,
      // the last live fetch keeps rendering with the stale-data notice.
      gBusUsingCache = gBusLive;
      Serial.println("[bus] fetch failed, keeping last data");
    }
  }

  if (weatherSchedule.due(nowMs)) {
    weatherSchedule.markFetched(nowMs);
    gWeather = getWeather(gWeatherUsingCache, gWeatherLastUpdated);
  }

  if (mrtSchedule.due(nowMs)) {
    mrtSchedule.markFetched(nowMs);
    gMrtDataStatus = getMrtLines(gMrtLines, gMrtLineCount, gMrtLastUpdated);
  }
}

// Redraws the entire canvas from the current per-source state. Stop row
// counts can change between fetches (e.g. a peak-only route collapsing to
// its "no service" block), so the layout is rebuilt every time.
void renderDashboard() {
  struct tm nowSgt = sgtFromEpoch(time(nullptr));

  // Footer "Data as at": last successful bus fetch, falling back to the
  // current time like Python's `last_updated or now` - or dashes if the
  // clock itself isn't synced yet.
  char updatedBuf[8] = "--:--";
  if (gBusLastUpdated != 0) {
    struct tm updatedSgt = sgtFromEpoch(gBusLastUpdated);
    strftime(updatedBuf, sizeof(updatedBuf), "%H:%M", &updatedSgt);
  } else if (clockSynced()) {
    strftime(updatedBuf, sizeof(updatedBuf), "%H:%M", &nowSgt);
  }

  Serial.printf("[display] render: clock %02d:%02d SGT, bus data as at %s%s, weather %sC %s, mrt %s\n", nowSgt.tm_hour,
                nowSgt.tm_min, updatedBuf, gBusUsingCache ? " (cached)" : "", gWeather.tempC, gWeather.condition,
                mrtStatusName(gMrtDataStatus));

  Layout layout = buildLayout(gBusStops, gBusStopCount);

  epaper.fillScreen(TFT_WHITE);
  drawFrame();
  renderBuses(epaper, layout, updatedBuf, gBusUsingCache);
  renderClock(epaper, layout.clock, layout.date, nowSgt);
  renderMrt(epaper, layout.mrtDividerY, layout.mrtHeader, layout.mrtAdvisory, layout.mrtRows, gMrtLines,
            gMrtLineCount, gMrtDataStatus, getMrtHasAdvisory());
  renderWeather(epaper, layout.weatherDividerY, layout.weather, gWeather, gWeatherUsingCache);
}

}  // namespace

void setup() {
  Serial.begin(115200);

  bool wifiOk = connectWifi();
  startSntp();
  if (wifiOk) {
    waitForClockSync();
  }

  fetchDueSources(millis());
  Serial.printf("[main] boot render: bus=%s weather=%s\n", gBusLive ? "live" : "mock",
                gWeatherUsingCache ? "cached" : "fetched");

  epaper.begin();
  renderDashboard();
  epaper.update();
}

// Scheduler tick, ported from app.py's run_forever with one ePaper
// adaptation: app.py renders whenever any source is due *or* the minute
// changes, but those two triggers are phase-offset here (schedules are
// anchored to boot millis(), minutes to the wall clock), which was
// observed doubling the panel refresh rate. Once the clock is synced,
// renders are gated to minute changes only - due sources are fetched at
// that moment, so the panel updates exactly once a minute with data
// fetched right before display. Until NTP syncs there is no meaningful
// minute to track (the clock renders dashes), so due sources drive
// renders directly.
void loop() {
  delay(SCHEDULER_TICK_MS);
  uint32_t nowMs = millis();

  bool anyDue = busSchedule.due(nowMs) || weatherSchedule.due(nowMs) || mrtSchedule.due(nowMs);

  static int lastRenderedMinute = -1;
  int currentMinute = -1;
  if (clockSynced()) {
    struct tm nowSgt = sgtFromEpoch(time(nullptr));
    currentMinute = nowSgt.tm_hour * 60 + nowSgt.tm_min;
  }
  bool minuteChanged = currentMinute != lastRenderedMinute;

  bool shouldRender = clockSynced() ? minuteChanged : anyDue;
  if (!shouldRender) {
    return;
  }
  lastRenderedMinute = currentMinute;

  fetchDueSources(nowMs);
  renderDashboard();

  // The full canvas is redrawn each cycle, so the update window is the
  // whole panel; every Nth render is a full (flashing) update to clear
  // accumulated partial-mode ghosting (see DISPLAY_FULL_REFRESH_EVERY).
  static uint8_t partialsSinceFull = 0;
  if (++partialsSinceFull >= DISPLAY_FULL_REFRESH_EVERY) {
    partialsSinceFull = 0;
    epaper.update();
    Serial.println("[display] full refresh rendered (panel restore)");
  } else {
    epaper.updataPartial(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT);
    Serial.println("[display] partial refresh rendered");
  }
}
