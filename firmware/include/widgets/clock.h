#pragma once

#include <TFT_eSPI.h>

#include <ctime>

#include "layout.h"

// now is SGT wall time (the caller converts from the UTC system clock).
// A pre-2020 tm (clock not yet NTP-synced) renders as dashes.
void renderClock(EPaper &gfx, const Rect &clockRect, const Rect &dateRect, const struct tm &now);
