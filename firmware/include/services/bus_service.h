#pragma once

// Service layer for LTA DataMall Bus Arrival (v2), ported from the Python
// reference implementation (api/bus_provider.py + api/lta_client.py):
// one request per configured stop, live ETAs merged with the static
// stop/route metadata in app_config.h.

#include <cstdint>

#include "dashboard_data.h"

// Fetches live arrivals for every stop in STOP_CONFIGS. On success returns
// true and points stops/stopCount at storage owned by this module (double-
// buffered: valid until the *next successful* call - a failed call never
// disturbs previously returned data). Returns false if any stop's fetch or
// parse fails - the caller is expected to keep rendering its previous data
// (or MOCK_STOPS before any success) so the panel is never a mix of live
// and mock rows.
//
// Requires WiFi to be connected and the system clock to be NTP-synced
// (ETAs are computed as EstimatedArrival minus now).
bool fetchLiveBusStops(const BusStop *&stops, uint8_t &stopCount);
