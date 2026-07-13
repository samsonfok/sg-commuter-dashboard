#pragma once

// Service layer for LTA DataMall Train Service Alerts, mirroring the
// weather service's commit-on-success cache (see docs/sprint-8-mrt-live.md
// and the Python reference api/mrt_provider.py). Per-line status derives
// from value.Status + AffectedSegments[].Line, mapped onto the display
// rows via the generated config table (mrt_config_gen.h) - this module
// contains no line codes. value.Message[] advisories are parsed, cached,
// and logged to serial when they change, but not rendered (v1).

#include <cstdint>
#include <ctime>

#include "dashboard_data.h"

// Fetches current line status. On success returns Live rows (cache
// updated); on any fetch/parse failure returns the last successful rows
// as Cached, or all-operational mock rows (derived from the config table)
// as Mock if nothing has ever succeeded. Always points lines/lineCount at
// storage owned by this module, valid until the next call. lastUpdated is
// the UTC epoch of the last successful fetch (0 if none yet) - kept for
// future diagnostics (distinguishing a stale source from a live one),
// mirroring weather_service's getWeather() out-param; not currently
// rendered anywhere.
MrtDataStatus getMrtLines(const MrtLine *&lines, uint8_t &lineCount, time_t &lastUpdated);

// True whenever the last successful fetch's Message[] was non-empty - LTA
// publishes some disruptions (e.g. planned partial-line closures) only as
// free text there, never in AffectedSegments, so this drives a header
// badge rather than fabricating a per-line status the data doesn't
// support. The message text itself stays internal (cached, logged to
// serial on change) for future use, not rendered.
bool getMrtHasAdvisory();
