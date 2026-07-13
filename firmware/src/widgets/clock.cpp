#include "widgets/clock.h"

#include <cctype>
#include <cstring>
#include <ctime>

#include "fonts.h"

namespace {

constexpr int kDayBadgeWidth = 50;
constexpr int kDayBadgeHeight = 26;
constexpr int kDayBadgeRadius = 6;

}  // namespace

void renderClock(EPaper &gfx, const Rect &clockRect, const Rect &dateRect, const struct tm &now) {
  // Before the first NTP sync the system clock reads as 1970; render
  // dashes rather than a bogus epoch date (mirrors the "-" no-data
  // convention used elsewhere on the dashboard).
  bool timeValid = now.tm_year + 1900 >= 2020;

  char timeBuf[8] = "--:--";
  char dayBuf[8] = "---";
  char dateBuf[40] = "";
  if (timeValid) {
    strftime(timeBuf, sizeof(timeBuf), "%H:%M", &now);
    // %a then uppercased: matches Python's now.strftime("%a").upper().
    strftime(dayBuf, sizeof(dayBuf), "%a", &now);
    for (char *p = dayBuf; *p != '\0'; p++) {
      *p = toupper(*p);
    }
    strftime(dateBuf, sizeof(dateBuf), "%A, %d %B %Y", &now);
  }

  gfx.setFreeFont(FONT_CLOCK);
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  gfx.drawString(timeBuf, clockRect.x, clockRect.y + clockRect.h / 2);

  int badgeX = clockRect.right() - kDayBadgeWidth;
  int badgeY = clockRect.y + 6;
  gfx.fillRoundRect(badgeX, badgeY, kDayBadgeWidth, kDayBadgeHeight, kDayBadgeRadius, TFT_BLACK);

  gfx.setFreeFont(FONT_DAY_BADGE);
  gfx.setTextColor(TFT_WHITE);
  gfx.setTextDatum(MC_DATUM);
  gfx.drawString(dayBuf, badgeX + kDayBadgeWidth / 2, badgeY + kDayBadgeHeight / 2);

  gfx.setFreeFont(FONT_DATE);
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  gfx.drawString(dateBuf, dateRect.x, dateRect.y + dateRect.h / 2);
}
