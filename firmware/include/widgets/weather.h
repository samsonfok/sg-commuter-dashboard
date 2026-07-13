#pragma once

#include <TFT_eSPI.h>

#include "dashboard_data.h"
#include "layout.h"

void renderWeather(EPaper &gfx, int dividerY, const Rect &rect, const Weather &weather, bool usingCache);
