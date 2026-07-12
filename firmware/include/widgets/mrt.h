#pragma once

#include <TFT_eSPI.h>

#include <vector>

#include "dashboard_data.h"
#include "layout.h"

void renderMrt(EPaper &gfx, int dividerY, const Rect &headerRect, const std::vector<Rect> &rowRects,
               const MrtLine *lines, uint8_t lineCount);
