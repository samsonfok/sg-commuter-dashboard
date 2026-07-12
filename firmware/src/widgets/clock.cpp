#include "widgets/clock.h"

#include "fonts.h"

namespace {

// Firmware has no time source yet (NTP/RTC sync is a later networking
// sprint), so the clock renders this fixed placeholder instead of Python's
// live datetime.now(). Values match the approved mockup
// (assets/ui-spec-v1.png) for visual-fidelity purposes only.
constexpr const char *kPlaceholderTime = "23:29";
constexpr const char *kPlaceholderDay = "WED";
constexpr const char *kPlaceholderDate = "Wednesday, 08 July 2026";

constexpr int kDayBadgeWidth = 50;
constexpr int kDayBadgeHeight = 26;
constexpr int kDayBadgeRadius = 6;

}  // namespace

void renderClock(EPaper &gfx, const Rect &clockRect, const Rect &dateRect) {
  gfx.setFreeFont(FONT_CLOCK);
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  gfx.drawString(kPlaceholderTime, clockRect.x, clockRect.y + clockRect.h / 2);

  int badgeX = clockRect.right() - kDayBadgeWidth;
  int badgeY = clockRect.y + 6;
  gfx.fillRoundRect(badgeX, badgeY, kDayBadgeWidth, kDayBadgeHeight, kDayBadgeRadius, TFT_BLACK);

  gfx.setFreeFont(FONT_DAY_BADGE);
  gfx.setTextColor(TFT_WHITE);
  gfx.setTextDatum(MC_DATUM);
  gfx.drawString(kPlaceholderDay, badgeX + kDayBadgeWidth / 2, badgeY + kDayBadgeHeight / 2);

  gfx.setFreeFont(FONT_DATE);
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  gfx.drawString(kPlaceholderDate, dateRect.x, dateRect.y + dateRect.h / 2);
}
