#pragma once

// Geometry for the 800x480 dashboard canvas, ported 1:1 from the Python
// reference implementation (renderer/layout.py), which matches the
// approved UI spec (assets/ui-spec-v1.png). Keep the two files in sync;
// this is the only file that should need editing to change panel
// proportions, row heights, or column positions on the firmware side.

#include <cstdint>
#include <vector>

constexpr int CANVAS_WIDTH = 800;
constexpr int CANVAS_HEIGHT = 480;

constexpr int MARGIN = 13;
constexpr int DIVIDER_X = 528;
constexpr int BORDER_WIDTH = 2;

// --- Left panel: bus table ---
constexpr int TABLE_LEFT = MARGIN;
constexpr int TABLE_RIGHT = DIVIDER_X - MARGIN;
constexpr int TABLE_TOP = 64;
constexpr int HEADER_BAR_HEIGHT = 32;
constexpr int NAME_ROW_HEIGHT = 27;
constexpr int BUS_ROW_HEIGHT = 27;
constexpr int NO_SERVICE_ROW_HEIGHT = 33;
constexpr int FOOTER_HEIGHT = 34;

// --- Left panel: table columns, relative to TABLE_LEFT ---
constexpr int COL_ROUTE_X = 12;
// Deviates from renderer/layout.py's 70: the firmware header font
// (FreeSansBold9pt) renders "ROUTE" 64px wide from x=12, which overlapped
// a DESTINATION column starting at 70. 84 = 12 + 64 + 8px gap.
constexpr int COL_DEST_X = 84;
constexpr int COL_ARR_BOUNDARY = 344;
constexpr int COL_NEXT_BOUNDARY = 422;

// --- Right panel ---
constexpr int RIGHT_LEFT = DIVIDER_X + MARGIN;
constexpr int RIGHT_RIGHT = CANVAS_WIDTH - MARGIN;
constexpr int CLOCK_TOP = MARGIN;
constexpr int CLOCK_HEIGHT = 60;
constexpr int DATE_HEIGHT = 28;
constexpr int SECTION_DIVIDER_GAP = 8;
constexpr int MRT_HEADER_GAP = 20;
constexpr int MRT_HEADER_HEIGHT = 34;
// Permanently reserved, whether or not an advisory is currently active -
// left blank when there isn't one, so the row grid below never shifts
// position as advisories come and go (avoids extra partial-refresh
// redraw/ghosting risk on the ePaper panel from moving content).
constexpr int MRT_ADVISORY_HEIGHT = 20;
// 21 (was 27) since the four LRT loops became separate rows: 10 rows x 21
// = 210px keeps the weather block where 8 x 27 = 216px had it. Vertical
// budget caps out around 11 rows before the weather block gets squeezed.
constexpr int MRT_ROW_HEIGHT = 21;
constexpr int WEATHER_GAP = 19;

struct Rect {
  int x, y, w, h;
  int right() const { return x + w; }
  int bottom() const { return y + h; }
};

struct Line {
  int x1, y1, x2, y2;
};

struct BusColumns {
  int routeX, destX, arrBoundary, nextBoundary;
};

struct BusStop;  // defined in dashboard_data.h

struct BusStopLayout {
  Rect name;
  Rect box;
  const BusStop *stop;
};

struct Layout {
  Rect leftPanel, rightPanel;
  Line divider;

  Rect title, tableHeader, busTable;
  std::vector<BusStopLayout> busStops;
  Rect footer;
  BusColumns busColumns;

  Rect clock, date;
  int mrtDividerY;
  Rect mrtHeader;
  Rect mrtAdvisory;
  std::vector<Rect> mrtRows;
  int weatherDividerY;
  Rect weather;
};

Layout buildLayout(const BusStop *stops, uint8_t stopCount);
