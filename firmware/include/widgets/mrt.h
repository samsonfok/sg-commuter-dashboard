#pragma once

#include <TFT_eSPI.h>

#include <vector>

#include "dashboard_data.h"
#include "layout.h"

// dataStatus drives the header tag: Live renders none, Cached renders
// "Cached", Mock renders "Mock Data" - so nobody reads placeholder or
// stale "Service Normal" rows as live line status.
//
// hasAdvisory drives the advisoryRect banner ("Advisory Active", fixed
// text - no count, see services/mrt_service.h) whenever LTA has published
// a Message[] advisory. This is a widget-level state only: Message[] can
// never change a line's Operational/Disrupted status below, which is
// derived solely from AffectedSegments. advisoryRect is drawn into
// (icon + text, no fill) when hasAdvisory is true, and left blank
// otherwise - the caller reserves this space unconditionally (see
// layout.cpp's MRT_ADVISORY_HEIGHT) so the row grid never shifts.
void renderMrt(EPaper &gfx, int dividerY, const Rect &headerRect, const Rect &advisoryRect,
               const std::vector<Rect> &rowRects, const MrtLine *lines, uint8_t lineCount, MrtDataStatus dataStatus,
               bool hasAdvisory);
