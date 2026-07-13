#pragma once

#include <TFT_eSPI.h>

#include <vector>

#include "dashboard_data.h"
#include "layout.h"

// mockData draws a "Mock Data" tag in the header - set it whenever lines
// isn't live (there is no live MRT status API integration yet, matching
// api/mrt_provider.py upstream).
void renderMrt(EPaper &gfx, int dividerY, const Rect &headerRect, const std::vector<Rect> &rowRects,
               const MrtLine *lines, uint8_t lineCount, bool mockData);
