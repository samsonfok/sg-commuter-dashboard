#pragma once

#include <TFT_eSPI.h>

#include "layout.h"

void renderClock(EPaper &gfx, const Rect &clockRect, const Rect &dateRect);
