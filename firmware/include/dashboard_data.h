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
  const char *note;
};

struct BusStop {
  const char *name;
  const char *code;
  bool noService;
  NoServiceInfo noServiceInfo;
  const BusService *services;
  uint8_t serviceCount;
};

struct MrtLine {
  const char *code;
  bool operational;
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

extern const MrtLine MOCK_LINES[];
extern const uint8_t MOCK_LINES_COUNT;

extern const Weather MOCK_WEATHER;
