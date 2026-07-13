"""MRT/LRT line status widget. Renders whatever lines it's given (live or
mock); the data-status tag tells the viewer which it is."""

from enum import Enum

from renderer.canvas import BLACK
from renderer.fonts import FONT_LINE_CODE, FONT_SECTION, FONT_SERVICE_STATUS
from renderer.icons import check_circle, train_icon, warning_icon
from renderer.layout import ADVISORY_ICON_SIZE, HEADER_ICON_SIZE


class MrtDataStatus(Enum):
    """Where the widget's data came from - drives the header tag
    ("Cached" / "Mock Data"; LIVE renders no tag)."""

    LIVE = "live"
    CACHED = "cached"
    MOCK = "mock"


# Must match config.yaml's mrt_lines display names, in order. The four LRT
# loops are separate rows, never merged.
MOCK_LINES = [
    {"code": "SK LRT (W)", "operational": True},
    {"code": "SK LRT (E)", "operational": True},
    {"code": "PG LRT (W)", "operational": True},
    {"code": "PG LRT (E)", "operational": True},
    {"code": "NEL", "operational": True},
    {"code": "NSL", "operational": True},
    {"code": "CCL", "operational": True},
    {"code": "TEL", "operational": True},
    {"code": "DTL", "operational": True},
    {"code": "EWL", "operational": True},
]

MARK_SIZE = 16

_STATUS_TAGS = {
    MrtDataStatus.LIVE: None,
    MrtDataStatus.CACHED: "Cached",
    MrtDataStatus.MOCK: "Mock Data",
}


def _render_advisory(canvas, rect, has_advisory):
    # Widget-level state, not a per-row one: fixed text, no count (a count
    # would imply the number itself matters, which it deliberately
    # doesn't). No filled background - just icon + text on the page
    # background. Message[] drives this and only this; it never touches
    # per-line status, which comes solely from AffectedSegments (see the
    # main render loop below). When there's no advisory, this space stays
    # blank - the caller reserves it unconditionally (see layout.py's
    # MRT_ADVISORY_HEIGHT) so the row grid never shifts position.
    if not has_advisory:
        return
    icon_y = rect.y + (rect.h - ADVISORY_ICON_SIZE) / 2
    warning_icon(canvas, rect.x, icon_y, ADVISORY_ICON_SIZE)
    canvas.text(
        (rect.x + ADVISORY_ICON_SIZE + 8, rect.y + rect.h / 2), "Advisory Active", font=FONT_SERVICE_STATUS, anchor="lm"
    )


def render(
    canvas,
    divider_y,
    header_rect,
    advisory_rect,
    row_rects,
    lines=MOCK_LINES,
    data_status=MrtDataStatus.MOCK,
    has_advisory=False,
):
    canvas.line((header_rect.x, divider_y, header_rect.right, divider_y), fill=BLACK, width=1)

    icon_y = header_rect.y + (header_rect.h - HEADER_ICON_SIZE) / 2
    train_icon(canvas, header_rect.x, icon_y, HEADER_ICON_SIZE)
    title_x = header_rect.x + HEADER_ICON_SIZE + 10
    header_cy = header_rect.y + header_rect.h / 2
    canvas.text((title_x, header_cy), "MRT / LRT", font=FONT_SECTION, anchor="lm", bold=True)

    tag = _STATUS_TAGS[data_status]
    if tag is not None:
        # Right-aligned like the per-row statuses below it, so nobody reads
        # placeholder/stale "Service Normal" rows as live line status.
        canvas.text((header_rect.right, header_cy), tag, font=FONT_SERVICE_STATUS, anchor="rm")

    _render_advisory(canvas, advisory_rect, has_advisory)

    for row_rect, line in zip(row_rects, lines):
        cy = row_rect.y + row_rect.h / 2
        if line["operational"]:
            check_circle(canvas, row_rect.x, cy - MARK_SIZE / 2, MARK_SIZE)
        canvas.text((row_rect.x + MARK_SIZE + 10, cy), line["code"], font=FONT_LINE_CODE, anchor="lm", bold=True)
        status = "Service Normal" if line["operational"] else "Disrupted"
        canvas.text((row_rect.right, cy), status, font=FONT_SERVICE_STATUS, anchor="rm")
