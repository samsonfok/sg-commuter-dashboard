#pragma once

// Static stop/route metadata paired with live arrival times from LTA
// DataMall, ported 1:1 from the Python reference config (config/config.yaml,
// "bus_stops" section). The arrival API only reports *when* a bus is
// coming, not stop names or destinations, so that display metadata lives
// here. Keep the two files in sync.

#include <cstdint>

constexpr const char *LTA_BASE_URL = "https://datamall2.mytransport.sg/ltaodataservice";
constexpr uint32_t LTA_TIMEOUT_MS = 5000;

// Mirrors config.yaml display.refresh.bus_seconds.
constexpr uint32_t BUS_REFRESH_INTERVAL_MS = 30000;

constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t NTP_SYNC_TIMEOUT_MS = 10000;
constexpr const char *NTP_SERVER = "pool.ntp.org";

struct ServiceConfig {
  const char *route;
  const char *destination;
  bool peakOnly;
};

struct StopConfig {
  const char *code;
  const char *name;
  const ServiceConfig *services;
  uint8_t serviceCount;
};

extern const StopConfig STOP_CONFIGS[];
extern const uint8_t STOP_CONFIGS_COUNT;
