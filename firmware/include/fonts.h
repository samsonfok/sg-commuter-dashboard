#pragma once

// Role names mirror renderer/fonts.py 1:1. Pillow (Python side) draws an
// arbitrary point size per role (10-56px); Seeed_GFX only ships GFX Free
// Fonts at four discrete sizes (9/12/18/24pt, see Setup520's LOAD_GFXFF).
// Each role below is bucketed to the closest of those four sizes, biased
// to preserve the *relative* hierarchy of the approved mockup (e.g. the
// title stays visually larger than body text even where 12pt is a closer
// numeric match) rather than pure nearest-size rounding. See firmware
// README "Deviations from the Python dashboard" for the full rationale.

// Seeed_GFX's gfxfont.h (pulled in by TFT_eSPI.h) already #includes all 48
// bundled Free Fonts unconditionally whenever LOAD_GFXFF is defined (which
// Setup520 does) - re-including the individual font headers here would
// redefine their glyph tables. Just reference the symbols directly.
#include <TFT_eSPI.h>

// Left panel: title
#define FONT_TITLE (&FreeSansBold18pt7b)     // "NEXT BUS"
#define FONT_SUBTITLE (&FreeSans9pt7b)       // "From nearby bus stops"

// Left panel: table
#define FONT_TABLE_HEADER (&FreeSansBold9pt7b)      // ROUTE / DESTINATION / ARR / NEXT
#define FONT_TABLE_HEADER_SUB (&FreeSans9pt7b)       // "(min)"
#define FONT_STOP_NAME (&FreeSansBold12pt7b)         // bus stop name
#define FONT_STOP_CODE (&FreeSans9pt7b)              // "(68031)"
#define FONT_BADGE (&FreeSansBold12pt7b)             // route number inside the pill badge
#define FONT_DESTINATION (&FreeSansBold12pt7b)
#define FONT_ETA (&FreeSansBold12pt7b)               // ARR / NEXT values
#define FONT_NO_SERVICE_NOTE (&FreeSans9pt7b)        // "No Arrivals Reported" (under a destination)

// Left panel: footer
#define FONT_FOOTER (&FreeSans9pt7b)

// Right panel: clock
#define FONT_CLOCK (&FreeSansBold24pt7b)
#define FONT_DAY_BADGE (&FreeSansBold9pt7b)  // "WED"
#define FONT_DATE (&FreeSansBold12pt7b)

// Right panel: MRT/LRT
#define FONT_SECTION (&FreeSansBold12pt7b)  // "MRT / LRT", "WEATHER"
#define FONT_LINE_CODE (&FreeSansBold9pt7b)
#define FONT_SERVICE_STATUS (&FreeSans9pt7b)  // "Service Normal"

// Right panel: weather
#define FONT_WEATHER_LABEL (&FreeSansBold9pt7b)
#define FONT_WEATHER_CONDITION (&FreeSans9pt7b)
#define FONT_TEMP (&FreeSansBold12pt7b)
#define FONT_FEELS_LIKE (&FreeSans9pt7b)
