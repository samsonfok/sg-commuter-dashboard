#include "widgets/weather.h"

#include <cstdio>

#include "fonts.h"
#include "icons.h"

namespace {
constexpr int kIconSize = 46;
}

void renderWeather(EPaper &gfx, int dividerY, const Rect &rect, const Weather &weather) {
  gfx.drawLine(rect.x, dividerY, rect.right(), dividerY, TFT_BLACK);

  int iconY = rect.y + (rect.h - kIconSize) / 2;
  sunIcon(gfx, rect.x, iconY, kIconSize);

  int textX = rect.x + kIconSize + 14;
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);

  gfx.setFreeFont(FONT_WEATHER_LABEL);
  gfx.drawString("WEATHER", textX, rect.y + (int)(rect.h * 0.34f));

  gfx.setFreeFont(FONT_WEATHER_CONDITION);
  gfx.drawString(weather.condition, textX, rect.y + (int)(rect.h * 0.70f));

  int tempX = rect.x + (int)(rect.w * 0.62f);

  // The bundled GFXFF fonts only cover ASCII 0x20-0x7E, so the "%c" degree
  // glyph Python uses isn't available - rendered as a bare "C" instead of
  // "°C" (see firmware README "Deviations from the Python dashboard").
  char tempBuf[8];
  snprintf(tempBuf, sizeof(tempBuf), "%dC", weather.tempC);
  gfx.setFreeFont(FONT_TEMP);
  gfx.drawString(tempBuf, tempX, rect.y + (int)(rect.h * 0.36f));

  char feelsBuf[24];
  snprintf(feelsBuf, sizeof(feelsBuf), "Feels %dC", weather.feelsLikeC);
  gfx.setFreeFont(FONT_FEELS_LIKE);
  gfx.drawString(feelsBuf, tempX, rect.y + (int)(rect.h * 0.76f));
}
