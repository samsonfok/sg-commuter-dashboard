#include "widgets/weather.h"

#include <cstdio>
#include <cstring>

#include "fonts.h"
#include "icons.h"

namespace {

constexpr int kIconSize = 46;

// Draws "<value>°C" right-aligned at (rightX, cy) in the given font. The
// bundled GFXFF fonts only cover ASCII 0x20-0x7E, so the degree sign is
// drawn as a small vector ring (two concentric 1px circles) sitting at
// the digits' cap line, sized relative to the font.
void drawDegreesC(EPaper &gfx, const char *value, const GFXfont *font, int rightX, int cy) {
  gfx.setFreeFont(font);
  gfx.setTextDatum(ML_DATUM);

  int degreeR = gfx.fontHeight() >= 26 ? 3 : 2;
  int degreeW = degreeR * 2 + 3;  // ring plus 1px gap before, 2px after
  int valueW = gfx.textWidth(value);
  int x = rightX - (valueW + degreeW + gfx.textWidth("C"));

  gfx.drawString(value, x, cy);

  // Ring center: up from the row centerline to the cap area. 0.275 *
  // fontHeight approximates half the cap height for the FreeSans faces.
  int degreeCx = x + valueW + 1 + degreeR;
  int degreeCy = cy - (int)(gfx.fontHeight() * 0.275f) + degreeR;
  gfx.drawCircle(degreeCx, degreeCy, degreeR, TFT_BLACK);
  gfx.drawCircle(degreeCx, degreeCy, degreeR - 1, TFT_BLACK);

  gfx.drawString("C", x + valueW + degreeW, cy);
}

}  // namespace

void renderWeather(EPaper &gfx, int dividerY, const Rect &rect, const Weather &weather, bool usingCache) {
  gfx.drawLine(rect.x, dividerY, rect.right(), dividerY, TFT_BLACK);

  int iconY = rect.y + (rect.h - kIconSize) / 2;
  sunIcon(gfx, rect.x, iconY, kIconSize);

  // Three rows instead of Python's two-row grid: the GFX fonts run ~40%
  // wider than the Python renderer's, so live NEA conditions ("Partly
  // Cloudy", "Thundery Showers") overlapped the temperature block sharing
  // their row. Row 1: label + temperature (right-aligned); row 2: the
  // condition alone with the full width (ellipsis-truncated as a last
  // resort); row 3: cache notice + feels-like (right-aligned).
  int textX = rect.x + kIconSize + 14;
  int row1Y = rect.y + (int)(rect.h * 0.18f);
  int row2Y = rect.y + (int)(rect.h * 0.52f);
  int row3Y = rect.y + (int)(rect.h * 0.84f);

  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  gfx.setFreeFont(FONT_WEATHER_LABEL);
  gfx.drawString("WEATHER", textX, row1Y);

  drawDegreesC(gfx, weather.tempC, FONT_TEMP, rect.right(), row1Y);

  char condBuf[64];
  snprintf(condBuf, sizeof(condBuf), "%.48s", weather.condition);
  gfx.setFreeFont(FONT_WEATHER_CONDITION);
  int condMaxWidth = rect.right() - textX;
  size_t len = strlen(condBuf);
  while (gfx.textWidth(condBuf) > condMaxWidth && len > 0) {
    len--;
    snprintf(condBuf + len, 4, "...");
  }
  gfx.setTextDatum(ML_DATUM);
  gfx.drawString(condBuf, textX, row2Y);

  char feelsBuf[24];
  snprintf(feelsBuf, sizeof(feelsBuf), "Feels %s", weather.feelsLikeC);
  drawDegreesC(gfx, feelsBuf, FONT_FEELS_LIKE, rect.right(), row3Y);

  if (usingCache) {
    // "Cached", not Python's "Using cached data": row 3's left half is
    // the only slot that can never collide, and it fits 62px, not 149.
    gfx.setFreeFont(FONT_FEELS_LIKE);
    gfx.setTextDatum(ML_DATUM);
    gfx.drawString("Cached", textX, row3Y);
  }
}
