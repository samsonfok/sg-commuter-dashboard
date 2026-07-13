#pragma once

#include <TFT_eSPI.h>

#include "layout.h"

// Small reusable vector icons, ported 1:1 from renderer/icons.py. Every
// icon is drawn from EPaper/TFT_eSPI primitives (fillCircle, fillTriangle,
// fillRoundRect) rather than bitmap assets, same as the Python original.
// The NEXT BUS / MRT header icons are the exception - see icon_bitmaps.h,
// drawn directly via EPaper::drawXBitmap at their call sites.

void pinIcon(EPaper &gfx, int x, int y, int w, int h);
void checkCircle(EPaper &gfx, int x, int y, int size);
void infoIcon(EPaper &gfx, int x, int y, int size);
void sunIcon(EPaper &gfx, int x, int y, int size);
