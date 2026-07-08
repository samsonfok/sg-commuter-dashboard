"""MRT/LRT line status widget. Mock data only, no API calls."""

from renderer.fonts import FONT_BODY, FONT_SECTION

MOCK_LINES = [
    {"code": "SK-LRT", "operational": True},
    {"code": "PG-LRT", "operational": True},
    {"code": "NEL", "operational": True},
    {"code": "NSL", "operational": True},
    {"code": "CCL", "operational": True},
    {"code": "TEL", "operational": True},
    {"code": "DTL", "operational": True},
    {"code": "EWL", "operational": True},
]


MARK_SIZE = 12
LABEL_X_OFFSET = MARK_SIZE + 8


def render(canvas, rect, lines=MOCK_LINES):
    canvas.text((rect.x, rect.y), "MRT/LRT", font=FONT_SECTION)

    row_y = rect.y + 26
    row_h = 20
    for line in lines:
        _render_mark(canvas, rect.x, row_y, line["operational"])
        canvas.text((rect.x + LABEL_X_OFFSET, row_y), line["code"], font=FONT_BODY)
        row_y += row_h


def _render_mark(canvas, x, y, operational):
    # Drawn as vectors rather than a font glyph: the bundled default font
    # has no check/cross glyph, and vectors render reliably at any size.
    top = y + 3
    if operational:
        canvas.line([(x, top + 6), (x + 4, top + 10), (x + 11, top)], width=2)
    else:
        canvas.line([(x, top), (x + 11, top + 11)], width=2)
        canvas.line([(x + 11, top), (x, top + 11)], width=2)
