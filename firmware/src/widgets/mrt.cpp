#include "widgets/mrt.h"

#include "fonts.h"
#include "icon_bitmaps.h"
#include "icons.h"

namespace {
constexpr int kMarkSize = 16;

// Widget-level advisory banner: fixed text, no count (a count would imply
// the number itself matters, which it deliberately doesn't - see the
// design discussion this was built from). No filled background, unlike
// the old title-adjacent pill - just icon + text on the page background.
// Message[] drives this and only this; it never touches per-line status
// below, which comes solely from AffectedSegments.
void renderMrtAdvisory(EPaper &gfx, const Rect &rect, bool hasAdvisory) {
  if (!hasAdvisory) {
    return;  // Reserved space stays blank - see MRT_ADVISORY_HEIGHT.
  }
  int iconY = rect.y + (rect.h - ICON_WARNING_SIZE) / 2;
  gfx.drawXBitmap(rect.x, iconY, ICON_WARNING_BITMAP, ICON_WARNING_SIZE, ICON_WARNING_SIZE, TFT_BLACK);

  gfx.setFreeFont(FONT_SERVICE_STATUS);
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  gfx.drawString("Advisory Active", rect.x + ICON_WARNING_SIZE + 8, rect.y + rect.h / 2);
}
}  // namespace

void renderMrt(EPaper &gfx, int dividerY, const Rect &headerRect, const Rect &advisoryRect,
               const std::vector<Rect> &rowRects, const MrtLine *lines, uint8_t lineCount, MrtDataStatus dataStatus,
               bool hasAdvisory) {
  gfx.drawLine(headerRect.x, dividerY, headerRect.right(), dividerY, TFT_BLACK);

  int iconY = headerRect.y + (headerRect.h - ICON_TRAIN_SIZE) / 2;
  gfx.drawXBitmap(headerRect.x, iconY, ICON_TRAIN_BITMAP, ICON_TRAIN_SIZE, ICON_TRAIN_SIZE, TFT_BLACK);

  gfx.setFreeFont(FONT_SECTION);
  gfx.setTextColor(TFT_BLACK);
  gfx.setTextDatum(ML_DATUM);
  int titleX = headerRect.x + ICON_TRAIN_SIZE + 10;
  int headerCy = headerRect.y + headerRect.h / 2;
  gfx.drawString("MRT / LRT", titleX, headerCy);

  // Right-aligned like the per-row statuses below it, so nobody reads
  // placeholder ("Mock Data") or stale ("Cached") rows as live status;
  // live data gets no tag.
  const char *tag = dataStatus == MrtDataStatus::Cached ? "Cached"
                    : dataStatus == MrtDataStatus::Mock ? "Mock Data"
                                                        : nullptr;
  if (tag != nullptr) {
    gfx.setFreeFont(FONT_SERVICE_STATUS);
    gfx.setTextColor(TFT_BLACK);
    gfx.setTextDatum(MR_DATUM);
    gfx.drawString(tag, headerRect.right(), headerCy);
  }

  renderMrtAdvisory(gfx, advisoryRect, hasAdvisory);

  uint8_t count = lineCount < rowRects.size() ? lineCount : (uint8_t)rowRects.size();
  for (uint8_t i = 0; i < count; i++) {
    const Rect &rowRect = rowRects[i];
    const MrtLine &line = lines[i];
    int cy = rowRect.y + rowRect.h / 2;
    if (line.state == MrtLineState::Operational) {
      checkCircle(gfx, rowRect.x, cy - kMarkSize / 2, kMarkSize);
    }
    gfx.setFreeFont(FONT_LINE_CODE);
    gfx.setTextColor(TFT_BLACK);
    gfx.setTextDatum(ML_DATUM);
    gfx.drawString(line.code, rowRect.x + kMarkSize + 10, cy);

    gfx.setFreeFont(FONT_SERVICE_STATUS);
    gfx.setTextDatum(MR_DATUM);
    gfx.drawString(line.state == MrtLineState::Operational ? "Service Normal" : "Disrupted", rowRect.right(), cy);
  }
}
