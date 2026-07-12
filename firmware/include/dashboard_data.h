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

struct Weather {
  const char *condition;
  int tempC;
  int feelsLikeC;
};

// Demo content ported from each Python widget's own MOCK_* fallback data
// (renderer/widgets/buses.py, mrt.py, weather.py) - the same values the
// approved mockup (assets/ui-spec-v1.png) was rendered from. Firmware has
// no network stack yet (a later sprint), so this is static, not fetched.
extern const BusStop MOCK_STOPS[];
extern const uint8_t MOCK_STOPS_COUNT;

extern const MrtLine MOCK_LINES[];
extern const uint8_t MOCK_LINES_COUNT;

extern const Weather MOCK_WEATHER;
