#pragma once

#include <cstdint>

struct BusService {
  const char *route;
  const char *destination;
  const char *eta1;
  const char *eta2;
};

struct NoServiceInfo {
  const char *route;
  // nullptr outside the operating window (nothing meaningful to route
  // toward right now, so "status" - "Peak Hours Only" - is the whole
  // message); the real destination when inside it (a route that should
  // be running but isn't showing an arrival still gets its destination
  // shown, same as a normal service row would).
  const char *destination;
  const char *status;
};

struct BusStop {
  const char *name;
  const char *code;
  bool noService;
  NoServiceInfo noServiceInfo;
  const BusService *services;
  uint8_t serviceCount;
};

enum class MrtLineState : uint8_t { Operational, Disrupted };

// Where a widget's data came from - drives the header tag ("Cached" /
// "Mock Data"; Live renders no tag).
enum class MrtDataStatus : uint8_t { Live, Cached, Mock };

struct MrtLine {
  const char *code;  // display label (mrt_config_gen.h "display")
  MrtLineState state;
};

// Temperatures are strings, not ints, so the "-" no-data convention used
// elsewhere on the dashboard is representable (weather_provider.py's
// NO_DATA_WEATHER does the same).
struct Weather {
  const char *condition;
  const char *tempC;
  const char *feelsLikeC;
};

// Demo content ported from each Python widget's own MOCK_* fallback data
// (renderer/widgets/buses.py, mrt.py, weather.py) - the same values the
// approved mockup (assets/ui-spec-v1.png) was rendered from. Used as the
// fallback whenever a source has no live data (yet).
extern const BusStop MOCK_STOPS[];
extern const uint8_t MOCK_STOPS_COUNT;

// MRT/LRT no longer has a mock table here: services/mrt_service derives
// its all-operational mock rows from the generated config table
// (mrt_config_gen.h), so the fallback can never drift from the config.

extern const Weather MOCK_WEATHER;
