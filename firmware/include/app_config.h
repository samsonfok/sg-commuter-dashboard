#pragma once

// Static stop/route metadata paired with live arrival times from LTA
// DataMall, ported 1:1 from the Python reference config (config/config.yaml,
// "bus_stops" section). The arrival API only reports *when* a bus is
// coming, not stop names or destinations, so that display metadata lives
// here. Keep the two files in sync.

#include <cstdint>

constexpr const char *LTA_BASE_URL = "https://datamall2.mytransport.sg/ltaodataservice";
constexpr uint32_t LTA_TIMEOUT_MS = 5000;

// NEA real-time weather (data.gov.sg v2) - public, no API key. Mirrors
// config.yaml's "api.nea" section; see there for why this station/area.
constexpr const char *NEA_BASE_URL = "https://api-open.data.gov.sg/v2/real-time/api";
constexpr const char *NEA_STATION_ID = "S109";
constexpr const char *NEA_FORECAST_AREA = "Punggol";
constexpr uint32_t NEA_TIMEOUT_MS = 5000;

// Per-source refresh intervals (config.yaml display.refresh). Bus is
// deliberately slower than config.yaml's bus_seconds (30s): the ePaper
// panel refresh is the constraint here, not the data source.
constexpr uint32_t BUS_REFRESH_INTERVAL_MS = 60000;
constexpr uint32_t WEATHER_REFRESH_INTERVAL_MS = 300000;
constexpr uint32_t MRT_REFRESH_INTERVAL_MS = 60000;

// How often the scheduler loop checks what's due (and detects the
// clock's minute changing); not a source's own refresh interval.
constexpr uint32_t SCHEDULER_TICK_MS = 1000;

// Partial refreshes slowly build up gray shadows around static black
// regions (observed beside the MRT status icons): the UC8179 partial
// mode never re-syncs the controller's old-frame plane and uses a
// different border/VCOM setting. Every Nth render does a full update to
// restore the panel; renders in between stay flash-free.
//
// This is the single tuning knob for that tradeoff (lower = less
// ghosting, more visible flashing) - not changed as part of the ghosting
// investigation that flagged this. See docs/ghosting-evaluation.md for
// the procedure to evaluate ghosting on hardware before retuning it.
constexpr uint8_t DISPLAY_FULL_REFRESH_EVERY = 10;

constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t NTP_SYNC_TIMEOUT_MS = 10000;
constexpr const char *NTP_SERVER = "pool.ntp.org";

struct ServiceConfig {
  const char *route;
  const char *destination;
  bool peakOnly;
  // Approximate operating window, minutes since midnight SGT - only
  // meaningful when peakOnly is true. Mirrors config.yaml's
  // peak_start/peak_end (not sourced from an official LTA timetable;
  // verify and adjust if it turns out to differ from the actual service).
  uint16_t peakStartMin;
  uint16_t peakEndMin;
};

struct StopConfig {
  const char *code;
  const char *name;
  const ServiceConfig *services;
  uint8_t serviceCount;
};

extern const StopConfig STOP_CONFIGS[];
extern const uint8_t STOP_CONFIGS_COUNT;
