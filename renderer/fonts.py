"""Named font sizes for the dashboard, backed by Pillow's bundled scalable font.

Using Pillow's own bundled font avoids shipping/loading external font assets
and guarantees availability on any machine that has Pillow installed,
including the target device. It has no separate bold weight, so "bold"
elements use Canvas.text(..., bold=True), which fakes weight with a stroke.

Sizes below were derived from pixel measurements of the approved mockup
(assets/ui-spec-v1.png), scaled from its 1619x971 export down to the
800x480 canvas.
"""

from PIL import ImageFont


def _font(size: int) -> ImageFont.FreeTypeFont:
    return ImageFont.load_default(size=size)


# Left panel: title
FONT_TITLE = _font(30)  # "NEXT BUS"
FONT_SUBTITLE = _font(14)  # "From nearby bus stops"

# Left panel: table
FONT_TABLE_HEADER = _font(14)  # ROUTE / DESTINATION / ARR / NEXT
FONT_TABLE_HEADER_SUB = _font(10)  # "(min)"
FONT_STOP_NAME = _font(16)  # bus stop name
FONT_STOP_CODE = _font(14)  # "(68031)"
FONT_BADGE = _font(15)  # route number inside the pill badge
FONT_DESTINATION = _font(15)
FONT_ETA = _font(20)  # ARR / NEXT values
FONT_NO_SERVICE_NOTE = _font(11)  # "No Arrivals Reported" (under a destination)

# Left panel: footer
FONT_FOOTER = _font(12)

# Right panel: clock
FONT_CLOCK = _font(56)
FONT_DAY_BADGE = _font(13)  # "WED"
FONT_DATE = _font(16)

# Right panel: MRT/LRT
FONT_SECTION = _font(18)  # "MRT / LRT", "WEATHER"
FONT_LINE_CODE = _font(14)
FONT_SERVICE_STATUS = _font(12)  # "Service Normal"

# Right panel: weather
FONT_WEATHER_LABEL = _font(13)  # "WEATHER"
FONT_WEATHER_CONDITION = _font(14)
FONT_TEMP = _font(28)
FONT_FEELS_LIKE = _font(13)
