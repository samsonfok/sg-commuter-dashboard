"""Geometry for the 800x480 dashboard canvas. No drawing happens here.

Widgets receive a Rect and draw inside it; this is the only file that
should need editing to change panel proportions or column positions.
"""

from dataclasses import dataclass, field

CANVAS_WIDTH = 800
CANVAS_HEIGHT = 480

MARGIN = 16
DIVIDER_X = 500
GAP = 8


@dataclass(frozen=True)
class Rect:
    x: int
    y: int
    w: int
    h: int

    @property
    def right(self) -> int:
        return self.x + self.w

    @property
    def bottom(self) -> int:
        return self.y + self.h


@dataclass(frozen=True)
class BusColumns:
    """x-offsets (relative to a stop block's left edge) for table columns.

    Alignment is a layout concern, not a font concern: columns are fixed
    pixel offsets rather than relying on the font being monospace.
    """

    route_x: int = 0
    destination_x: int = 40
    eta1_x: int = 300
    separator_x: int = 325
    eta2_x: int = 335


@dataclass(frozen=True)
class Layout:
    left_panel: Rect
    right_panel: Rect
    divider: tuple

    bus_header: Rect
    bus_stops: list

    clock: Rect
    mrt: Rect
    weather: Rect

    bus_columns: BusColumns = field(default_factory=BusColumns)


def build_layout() -> Layout:
    left_panel = Rect(MARGIN, MARGIN, DIVIDER_X - MARGIN - GAP, CANVAS_HEIGHT - 2 * MARGIN)
    right_panel = Rect(
        DIVIDER_X + GAP, MARGIN, CANVAS_WIDTH - DIVIDER_X - GAP - MARGIN, CANVAS_HEIGHT - 2 * MARGIN
    )
    divider = (DIVIDER_X, MARGIN, DIVIDER_X, CANVAS_HEIGHT - MARGIN)

    bus_header = Rect(left_panel.x, left_panel.y, left_panel.w, 26)

    # Stop blocks are sized by content: 3-service stops need more vertical
    # room than the two "No Service" stops.
    stop_heights = [104, 104, 62, 62]
    block_gap = 14
    bus_stops = []
    y = bus_header.bottom + block_gap
    for height in stop_heights:
        bus_stops.append(Rect(left_panel.x, y, left_panel.w, height))
        y += height + block_gap

    clock = Rect(right_panel.x, right_panel.y, right_panel.w, 130)
    mrt = Rect(right_panel.x, clock.bottom + 24, right_panel.w, 190)
    weather = Rect(right_panel.x, mrt.bottom + 24, right_panel.w, right_panel.bottom - (mrt.bottom + 24))

    return Layout(
        left_panel=left_panel,
        right_panel=right_panel,
        divider=divider,
        bus_header=bus_header,
        bus_stops=bus_stops,
        clock=clock,
        mrt=mrt,
        weather=weather,
    )
