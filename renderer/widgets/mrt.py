"""MRT/LRT line status widget. Mock data only, no API calls."""

from renderer.canvas import BLACK
from renderer.fonts import FONT_LINE_CODE, FONT_SECTION, FONT_SERVICE_STATUS
from renderer.icons import check_circle, vehicle_badge
from renderer.layout import Rect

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

MARK_SIZE = 16


def render(canvas, divider_y, header_rect, row_rects, lines=MOCK_LINES):
    canvas.line((header_rect.x, divider_y, header_rect.right, divider_y), fill=BLACK, width=1)

    icon_size = header_rect.h * 0.8
    icon_rect = Rect(header_rect.x, header_rect.y + (header_rect.h - icon_size) / 2, icon_size, icon_size)
    vehicle_badge(canvas, icon_rect)
    canvas.text(
        (icon_rect.right + 10, header_rect.y + header_rect.h / 2), "MRT / LRT", font=FONT_SECTION, anchor="lm", bold=True
    )

    for row_rect, line in zip(row_rects, lines):
        cy = row_rect.y + row_rect.h / 2
        if line["operational"]:
            check_circle(canvas, row_rect.x, cy - MARK_SIZE / 2, MARK_SIZE)
        canvas.text((row_rect.x + MARK_SIZE + 10, cy), line["code"], font=FONT_LINE_CODE, anchor="lm", bold=True)
        status = "Service Normal" if line["operational"] else "Disrupted"
        canvas.text((row_rect.right, cy), status, font=FONT_SERVICE_STATUS, anchor="rm")
