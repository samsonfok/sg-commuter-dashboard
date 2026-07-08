"""Named font sizes for the dashboard, backed by Pillow's bundled scalable font.

Using Pillow's own bundled font avoids shipping/loading external font assets
and guarantees availability on any machine that has Pillow installed,
including the target device.
"""

from PIL import ImageFont


def _font(size: int) -> ImageFont.FreeTypeFont:
    return ImageFont.load_default(size=size)


FONT_CLOCK = _font(72)
FONT_DATE = _font(20)
FONT_SECTION = _font(18)
FONT_STOP_NAME = _font(15)
FONT_BODY = _font(15)
FONT_SMALL = _font(13)
