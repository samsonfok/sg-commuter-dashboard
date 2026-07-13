#pragma once

// Service layer for NEA real-time weather (data.gov.sg v2), ported from
// the Python reference implementation (api/nea_client.py +
// api/weather_provider.py): air temperature + relative humidity from the
// configured station, condition from the 2-hour forecast for the
// configured area, and a NOAA heat-index "feels like" derived from
// temperature + humidity (NEA publishes no such figure directly).

#include <ctime>

#include "dashboard_data.h"

// Fetches current weather. On success returns live data (and remembers it
// as the cache); on any fetch/parse failure returns the last successful
// reading with usingCache=true, or NO_DATA placeholders ("Unavailable",
// "-") if nothing has ever succeeded. Never fails outright - always
// returns something renderable.
//
// lastUpdated is the UTC epoch of the last *successful* fetch (0 if none
// yet). Returned string storage is owned by this module and valid until
// the next call.
Weather getWeather(bool &usingCache, time_t &lastUpdated);
