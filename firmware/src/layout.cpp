#include "layout.h"

#include "dashboard_data.h"
#include "mrt_config_gen.h"

namespace {

int stopBoxHeight(const BusStop &stop) {
  if (stop.noService) return NO_SERVICE_ROW_HEIGHT;
  return stop.serviceCount * BUS_ROW_HEIGHT;
}

}  // namespace

Layout buildLayout(const BusStop *stops, uint8_t stopCount) {
  Layout layout{};

  layout.leftPanel = {0, 0, DIVIDER_X, CANVAS_HEIGHT};
  layout.rightPanel = {DIVIDER_X, 0, CANVAS_WIDTH - DIVIDER_X, CANVAS_HEIGHT};
  layout.divider = {DIVIDER_X, 0, DIVIDER_X, CANVAS_HEIGHT};

  int tableWidth = TABLE_RIGHT - TABLE_LEFT;
  layout.title = {MARGIN, MARGIN, tableWidth, TABLE_TOP - MARGIN};
  layout.tableHeader = {TABLE_LEFT, TABLE_TOP, tableWidth, HEADER_BAR_HEIGHT};

  int y = layout.tableHeader.bottom();
  for (uint8_t i = 0; i < stopCount; i++) {
    const BusStop &stop = stops[i];
    Rect nameRect = {TABLE_LEFT, y, tableWidth, NAME_ROW_HEIGHT};
    int boxH = stopBoxHeight(stop);
    Rect boxRect = {TABLE_LEFT, nameRect.bottom(), tableWidth, boxH};
    layout.busStops.push_back({nameRect, boxRect, &stop});
    y = boxRect.bottom();
  }

  layout.busTable = {TABLE_LEFT, layout.tableHeader.y, tableWidth, y - layout.tableHeader.y};
  layout.footer = {0, CANVAS_HEIGHT - FOOTER_HEIGHT, DIVIDER_X, FOOTER_HEIGHT};

  layout.busColumns = {COL_ROUTE_X, COL_DEST_X, COL_ARR_BOUNDARY, COL_NEXT_BOUNDARY};

  int rightWidth = RIGHT_RIGHT - RIGHT_LEFT;
  layout.clock = {RIGHT_LEFT, CLOCK_TOP, rightWidth, CLOCK_HEIGHT};
  layout.date = {RIGHT_LEFT, layout.clock.bottom(), rightWidth, DATE_HEIGHT};

  layout.mrtDividerY = layout.date.bottom() + SECTION_DIVIDER_GAP;
  layout.mrtHeader = {RIGHT_LEFT, layout.mrtDividerY + MRT_HEADER_GAP, rightWidth, MRT_HEADER_HEIGHT};
  layout.mrtAdvisory = {RIGHT_LEFT, layout.mrtHeader.bottom(), rightWidth, MRT_ADVISORY_HEIGHT};

  int rowY = layout.mrtAdvisory.bottom();
  for (int i = 0; i < MRT_LINE_CONFIGS_COUNT; i++) {
    layout.mrtRows.push_back({RIGHT_LEFT, rowY, rightWidth, MRT_ROW_HEIGHT});
    rowY += MRT_ROW_HEIGHT;
  }

  layout.weatherDividerY = rowY + SECTION_DIVIDER_GAP;
  int weatherTop = layout.weatherDividerY + WEATHER_GAP;
  layout.weather = {RIGHT_LEFT, weatherTop, rightWidth, CANVAS_HEIGHT - MARGIN - weatherTop};

  return layout;
}
