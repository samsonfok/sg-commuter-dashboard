"""Geometry for the 800x480 dashboard canvas, matching the approved UI
spec (assets/ui-spec-v1.png). No drawing happens here - widgets receive
Rects and draw inside them.

The constants below were measured from the mockup (scaled down from its
1619x971 export to this 800x480 canvas), not eyeballed, so proportions,
row heights and column boundaries track the reference closely. This is
the only file that should need editing to change panel proportions,
row heights, or column positions.
"""

from dataclasses import dataclass

CANVAS_WIDTH = 800
CANVAS_HEIGHT = 480

MARGIN = 13
DIVIDER_X = 528
BORDER_WIDTH = 2

# NEXT BUS / MRT/LRT header icon size - shared so both read as the same
# visual weight. Must match tools/gen_icons.py's ICONS["bus"/"train"] size
# and firmware's generated icon_bitmaps.h (both draw the bitmap at native
# resolution, no runtime scaling on the firmware side).
HEADER_ICON_SIZE = 28

# MRT advisory banner icon - smaller than the header icons (banner-row
# icon, not a section header); must match tools/gen_icons.py's size for
# "warning" and firmware's generated ICON_WARNING_SIZE.
ADVISORY_ICON_SIZE = 14

# --- Left panel: bus table ---
TABLE_LEFT = MARGIN
TABLE_RIGHT = DIVIDER_X - MARGIN
TABLE_TOP = 64
HEADER_BAR_HEIGHT = 32
NAME_ROW_HEIGHT = 27
BUS_ROW_HEIGHT = 27
NO_SERVICE_ROW_HEIGHT = 33
FOOTER_HEIGHT = 34

# --- Left panel: table columns, relative to TABLE_LEFT ---
COL_ROUTE_X = 12
COL_DEST_X = 70
COL_ARR_BOUNDARY = 344
COL_NEXT_BOUNDARY = 422

# --- Right panel ---
RIGHT_LEFT = DIVIDER_X + MARGIN
RIGHT_RIGHT = CANVAS_WIDTH - MARGIN
CLOCK_TOP = MARGIN
CLOCK_HEIGHT = 60
DATE_HEIGHT = 28
SECTION_DIVIDER_GAP = 8
MRT_HEADER_GAP = 20
MRT_HEADER_HEIGHT = 34
# Permanently reserved, whether or not an advisory is currently active -
# left blank when there isn't one, so the row grid below never shifts
# position as advisories come and go.
MRT_ADVISORY_HEIGHT = 20
# 21 (was 27) since the four LRT loops became separate rows: 10 rows x 21
# = 210px keeps the weather block where 8 x 27 = 216px had it.
MRT_ROW_HEIGHT = 21
WEATHER_GAP = 19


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
    route_x: int
    dest_x: int
    arr_boundary: int
    next_boundary: int


@dataclass(frozen=True)
class BusStopLayout:
    name: Rect
    box: Rect
    stop: dict


@dataclass(frozen=True)
class Layout:
    left_panel: Rect
    right_panel: Rect
    divider: tuple

    title: Rect
    table_header: Rect
    bus_table: Rect
    bus_stops: list
    footer: Rect
    bus_columns: BusColumns

    clock: Rect
    date: Rect
    mrt_divider_y: int
    mrt_header: Rect
    mrt_advisory: Rect
    mrt_rows: list
    weather_divider_y: int
    weather: Rect


def _stop_box_height(stop: dict) -> int:
    if "no_service" in stop:
        return NO_SERVICE_ROW_HEIGHT
    return len(stop["services"]) * BUS_ROW_HEIGHT


def build_layout(stops: list, mrt_line_count: int = 10) -> Layout:
    """mrt_line_count defaults to the config.yaml mrt_lines count; callers
    with live data should pass len(lines)."""
    left_panel = Rect(0, 0, DIVIDER_X, CANVAS_HEIGHT)
    right_panel = Rect(DIVIDER_X, 0, CANVAS_WIDTH - DIVIDER_X, CANVAS_HEIGHT)
    divider = (DIVIDER_X, 0, DIVIDER_X, CANVAS_HEIGHT)

    table_width = TABLE_RIGHT - TABLE_LEFT
    title = Rect(MARGIN, MARGIN, table_width, TABLE_TOP - MARGIN)
    table_header = Rect(TABLE_LEFT, TABLE_TOP, table_width, HEADER_BAR_HEIGHT)

    bus_stops = []
    y = table_header.bottom
    for stop in stops:
        name_rect = Rect(TABLE_LEFT, y, table_width, NAME_ROW_HEIGHT)
        box_h = _stop_box_height(stop)
        box_rect = Rect(TABLE_LEFT, name_rect.bottom, table_width, box_h)
        bus_stops.append(BusStopLayout(name=name_rect, box=box_rect, stop=stop))
        y = box_rect.bottom

    bus_table = Rect(TABLE_LEFT, table_header.y, table_width, y - table_header.y)
    footer = Rect(0, CANVAS_HEIGHT - FOOTER_HEIGHT, DIVIDER_X, FOOTER_HEIGHT)

    bus_columns = BusColumns(
        route_x=COL_ROUTE_X,
        dest_x=COL_DEST_X,
        arr_boundary=COL_ARR_BOUNDARY,
        next_boundary=COL_NEXT_BOUNDARY,
    )

    right_width = RIGHT_RIGHT - RIGHT_LEFT
    clock = Rect(RIGHT_LEFT, CLOCK_TOP, right_width, CLOCK_HEIGHT)
    date = Rect(RIGHT_LEFT, clock.bottom, right_width, DATE_HEIGHT)

    mrt_divider_y = date.bottom + SECTION_DIVIDER_GAP
    mrt_header = Rect(RIGHT_LEFT, mrt_divider_y + MRT_HEADER_GAP, right_width, MRT_HEADER_HEIGHT)
    mrt_advisory = Rect(RIGHT_LEFT, mrt_header.bottom, right_width, MRT_ADVISORY_HEIGHT)

    mrt_rows = []
    row_y = mrt_advisory.bottom
    for _ in range(mrt_line_count):
        mrt_rows.append(Rect(RIGHT_LEFT, row_y, right_width, MRT_ROW_HEIGHT))
        row_y += MRT_ROW_HEIGHT

    weather_divider_y = row_y + SECTION_DIVIDER_GAP
    weather_top = weather_divider_y + WEATHER_GAP
    weather = Rect(RIGHT_LEFT, weather_top, right_width, CANVAS_HEIGHT - MARGIN - weather_top)

    return Layout(
        left_panel=left_panel,
        right_panel=right_panel,
        divider=divider,
        title=title,
        table_header=table_header,
        bus_table=bus_table,
        bus_stops=bus_stops,
        footer=footer,
        bus_columns=bus_columns,
        clock=clock,
        date=date,
        mrt_divider_y=mrt_divider_y,
        mrt_header=mrt_header,
        mrt_advisory=mrt_advisory,
        mrt_rows=mrt_rows,
        weather_divider_y=weather_divider_y,
        weather=weather,
    )
