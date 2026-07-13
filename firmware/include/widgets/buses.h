#pragma once

#include <TFT_eSPI.h>

#include "layout.h"

// lastUpdated is the footer's "Data as at" text, already formatted as
// SGT "HH:MM"; usingCache appends the stale-data notice (both mirror
// renderer/widgets/buses.py's last_updated/using_cache parameters).
void renderBuses(EPaper &gfx, const Layout &layout, const char *lastUpdated, bool usingCache);
