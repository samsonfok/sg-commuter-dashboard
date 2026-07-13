#include "widgets/mrt.h"

#include "fonts.h"
#include "icons.h"

namespace {
constexpr int kMarkSize = 16;
}

void renderMrt(EPaper &gfx, int dividerY, const Rect &headerRect, const std::vector<Rect> &rowRects,
               const MrtLine *lines, uint8_t lineCount, bool mockData) {
  gfx.drawLine(headerRect.x, dividerY, headerRect.right(), dividerY, TFT_BLACK);

  int iconSize = (int)(headerRect.h * 0.8f);
  Rect iconRect = {headerRect.x, headerRect.y + (headerRect.h - iconSize) / 2, iconSize, iconSize};
  vehicleBadge(gfx, iconRect);

  gfx.setFreeFont(FONT_SECTION);
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  gfx.drawString("MRT / LRT", iconRect.right() + 10, headerRect.y + headerRect.h / 2);

  if (mockData) {
    // Right-aligned like the per-row statuses below it, so nobody reads
    // the placeholder "Service Normal" rows as live line status.
    gfx.setFreeFont(FONT_SERVICE_STATUS);
    gfx.setTextDatum(MR_DATUM);
    gfx.drawString("Mock Data", headerRect.right(), headerRect.y + headerRect.h / 2);
  }

  uint8_t count = lineCount < rowRects.size() ? lineCount : (uint8_t)rowRects.size();
  for (uint8_t i = 0; i < count; i++) {
    const Rect &rowRect = rowRects[i];
    const MrtLine &line = lines[i];
    int cy = rowRect.y + rowRect.h / 2;
    if (line.operational) {
      checkCircle(gfx, rowRect.x, cy - kMarkSize / 2, kMarkSize);
    }
    gfx.setFreeFont(FONT_LINE_CODE);
    gfx.setTextColor(TFT_BLACK);
    gfx.setTextDatum(ML_DATUM);
    gfx.drawString(line.code, rowRect.x + kMarkSize + 10, cy);

    gfx.setFreeFont(FONT_SERVICE_STATUS);
    gfx.setTextDatum(MR_DATUM);
    gfx.drawString(line.operational ? "Service Normal" : "Disrupted", rowRect.right(), cy);
  }
}
