#include "widgets/buses.h"

#include <cstdio>

#include "dashboard_data.h"
#include "fonts.h"
#include "icon_bitmaps.h"
#include "icons.h"

namespace {

constexpr int kBadgeWidth = 46;
constexpr int kBadgeHeight = 21;
constexpr int kBadgeRadius = 6;

void renderBadge(EPaper &gfx, int x, int cy, const char *route) {
  int y0 = cy - kBadgeHeight / 2;
  gfx.fillRoundRect(x, y0, kBadgeWidth, kBadgeHeight, kBadgeRadius, TFT_BLACK);
  gfx.setFreeFont(FONT_BADGE);
  gfx.setTextColor(TFT_WHITE);
  gfx.setTextDatum(MC_DATUM);
  gfx.drawString(route, x + kBadgeWidth / 2, cy);
}

void renderDash(EPaper &gfx, const Rect &rect) {
  int cx = rect.x + rect.w / 2, cy = rect.y + rect.h / 2;
  int half = 7;
  gfx.fillRect(cx - half, cy - 1, half * 2, 3, TFT_BLACK);
}

void renderTitle(EPaper &gfx, const Rect &rect) {
  int iconY = rect.y + (rect.h - ICON_BUS_SIZE) / 2;
  gfx.drawXBitmap(rect.x, iconY, ICON_BUS_BITMAP, ICON_BUS_SIZE, ICON_BUS_SIZE, TFT_BLACK);

  int textX = rect.x + ICON_BUS_SIZE + 12;
  gfx.setFreeFont(FONT_TITLE);
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(TL_DATUM);
  gfx.drawString("NEXT BUS", textX, rect.y + 2);

  gfx.setFreeFont(FONT_SUBTITLE);
  gfx.drawString("From nearby bus stops", textX, rect.bottom() - 16);
}

void renderTableHeader(EPaper &gfx, const Rect &rect, const BusColumns &columns) {
  gfx.fillRect(rect.x, rect.y, rect.w, rect.h, TFT_BLACK);

  gfx.setTextColor(TFT_WHITE);
  gfx.setTextDatum(ML_DATUM);
  gfx.setFreeFont(FONT_TABLE_HEADER);
  gfx.drawString("ROUTE", rect.x + columns.routeX, rect.y + rect.h / 2);
  gfx.drawString("DESTINATION", rect.x + columns.destX, rect.y + rect.h / 2);

  int arrCx = rect.x + (columns.arrBoundary + columns.nextBoundary) / 2;
  int nextCx = rect.x + (columns.nextBoundary + rect.w) / 2;

  gfx.setTextDatum(MC_DATUM);
  gfx.setFreeFont(FONT_TABLE_HEADER);
  gfx.drawString("ARR", arrCx, rect.y + (int)(rect.h * 0.34f));
  gfx.drawString("NEXT", nextCx, rect.y + (int)(rect.h * 0.34f));
  gfx.setFreeFont(FONT_TABLE_HEADER_SUB);
  gfx.drawString("(min)", arrCx, rect.y + (int)(rect.h * 0.72f));
  gfx.drawString("(min)", nextCx, rect.y + (int)(rect.h * 0.72f));
}

void renderServiceRow(EPaper &gfx, const Rect &rowRect, const BusColumns &columns, const BusService &service) {
  int rowCy = rowRect.y + rowRect.h / 2;
  renderBadge(gfx, rowRect.x + columns.routeX, rowCy, service.route);

  gfx.setFreeFont(FONT_DESTINATION);
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  gfx.drawString(service.destination, rowRect.x + columns.destX, rowCy);

  int arrCx = rowRect.x + columns.arrBoundary + (columns.nextBoundary - columns.arrBoundary) / 2;
  int nextCx = rowRect.x + columns.nextBoundary + (rowRect.w - columns.nextBoundary) / 2;

  gfx.setFreeFont(FONT_ETA);
  gfx.setTextDatum(MC_DATUM);
  gfx.drawString(service.eta1, arrCx, rowCy);
  gfx.drawString(service.eta2, nextCx, rowCy);
}

void renderNoServiceRow(EPaper &gfx, const Rect &rowRect, const BusColumns &columns, const NoServiceInfo &info) {
  int rowCy = rowRect.y + rowRect.h / 2;
  renderBadge(gfx, rowRect.x + columns.routeX, rowCy, info.route);

  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  if (info.destination != nullptr) {
    // A route that should be running but isn't showing an arrival still
    // gets its real destination shown, same as a normal service row
    // would - "No Arrivals Reported" is the only thing that's uncertain.
    gfx.setFreeFont(FONT_DESTINATION);
    gfx.drawString(info.destination, rowRect.x + columns.destX, rowCy - 8);
    gfx.setFreeFont(FONT_NO_SERVICE_NOTE);
    gfx.drawString(info.status, rowRect.x + columns.destX, rowCy + 9);
  } else {
    // Outside the operating window: nothing meaningful to route toward
    // right now, so "Peak Hours Only" is the whole message.
    gfx.setFreeFont(FONT_DESTINATION);
    gfx.drawString(info.status, rowRect.x + columns.destX, rowCy);
  }

  Rect arrRect = {rowRect.x + columns.arrBoundary, rowRect.y, columns.nextBoundary - columns.arrBoundary, rowRect.h};
  Rect nextRect = {rowRect.x + columns.nextBoundary, rowRect.y, rowRect.w - columns.nextBoundary, rowRect.h};
  renderDash(gfx, arrRect);
  renderDash(gfx, nextRect);
}

void renderStop(EPaper &gfx, const BusStopLayout &stopLayout, const BusColumns &columns) {
  const Rect &nameRect = stopLayout.name;
  const Rect &boxRect = stopLayout.box;
  const BusStop &stop = *stopLayout.stop;

  float pinH = nameRect.h * 0.6f;
  float pinW = pinH * 0.62f;
  float pinY = nameRect.y + (nameRect.h - pinH) / 2;
  pinIcon(gfx, nameRect.x + 2, (int)pinY, (int)pinW, (int)pinH);

  int nameX = nameRect.x + (int)pinW + 10;
  int nameCy = nameRect.y + nameRect.h / 2;
  gfx.setFreeFont(FONT_STOP_NAME);
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  gfx.drawString(stop.name, nameX, nameCy);

  int nameW = gfx.textWidth(stop.name);
  char codeBuf[24];
  snprintf(codeBuf, sizeof(codeBuf), "(%s)", stop.code);
  gfx.setFreeFont(FONT_STOP_CODE);
  gfx.drawString(codeBuf, nameX + nameW + 6, nameCy);

  gfx.drawRect(boxRect.x, boxRect.y, boxRect.w, boxRect.h, TFT_BLACK);
  int arrX = boxRect.x + columns.arrBoundary;
  int nextX = boxRect.x + columns.nextBoundary;
  // bottom() - 1: drawLine endpoints are inclusive while drawRect spans
  // y..y+h-1, so drawing to bottom() would leave a 1px tick below the box.
  gfx.drawLine(arrX, boxRect.y, arrX, boxRect.bottom() - 1, TFT_BLACK);
  gfx.drawLine(nextX, boxRect.y, nextX, boxRect.bottom() - 1, TFT_BLACK);

  if (stop.noService) {
    renderNoServiceRow(gfx, boxRect, columns, stop.noServiceInfo);
    return;
  }

  int rowH = boxRect.h / stop.serviceCount;
  for (uint8_t i = 0; i < stop.serviceCount; i++) {
    Rect rowRect = {boxRect.x, boxRect.y + i * rowH, boxRect.w, rowH};
    renderServiceRow(gfx, rowRect, columns, stop.services[i]);
  }
}

void renderFooter(EPaper &gfx, const Rect &rect, const char *lastUpdated, bool usingCache) {
  gfx.fillRect(rect.x, rect.y, rect.w, rect.h, TFT_BLACK);

  int iconSize = (int)(rect.h * 0.5f);
  int iconX = rect.x + 14;
  int iconY = rect.y + (rect.h - iconSize) / 2;
  infoIcon(gfx, iconX, iconY, iconSize);

  int textX = iconX + iconSize + 10;
  char buf[128];
  snprintf(buf, sizeof(buf), "Information is provided by LTA DataMall   |   Data as at %s%s", lastUpdated,
           usingCache ? "   |   Using cached data" : "");
  gfx.setFreeFont(FONT_FOOTER);
  gfx.setTextColor(TFT_WHITE);
  gfx.setTextDatum(ML_DATUM);
  gfx.drawString(buf, textX, rect.y + rect.h / 2);
}

}  // namespace

void renderBuses(EPaper &gfx, const Layout &layout, const char *lastUpdated, bool usingCache) {
  renderTitle(gfx, layout.title);
  renderTableHeader(gfx, layout.tableHeader, layout.busColumns);
  for (const auto &stopLayout : layout.busStops) {
    renderStop(gfx, stopLayout, layout.busColumns);
  }
  renderFooter(gfx, layout.footer, lastUpdated, usingCache);
}
