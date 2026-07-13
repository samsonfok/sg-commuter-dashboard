"""NEXT BUS widget: header, table, per-stop sections, footer. Mock data only."""

from datetime import datetime

from renderer.canvas import BLACK, WHITE
from renderer.fonts import (
    FONT_BADGE,
    FONT_DESTINATION,
    FONT_ETA,
    FONT_FOOTER,
    FONT_NO_SERVICE_NOTE,
    FONT_STOP_CODE,
    FONT_STOP_NAME,
    FONT_SUBTITLE,
    FONT_TABLE_HEADER,
    FONT_TABLE_HEADER_SUB,
    FONT_TITLE,
)
from renderer.icons import bus_icon, info_icon, pin_icon
from renderer.layout import HEADER_ICON_SIZE, Rect

MOCK_STOPS = [
    {
        "name": "Jalan Kayu Shophouse",
        "code": "68031",
        "services": [
            {"route": "85", "destination": "Yishun", "eta1": "3", "eta2": "12"},
            {"route": "86", "destination": "Sengkang", "eta1": "Arr", "eta2": "9"},
            {"route": "103", "destination": "Yishun", "eta1": "6", "eta2": "18"},
        ],
    },
    {
        "name": "After Abundant Grace Church",
        "code": "68039",
        "services": [
            {"route": "85", "destination": "Punggol", "eta1": "5", "eta2": "16"},
            {"route": "86", "destination": "Ang Mo Kio", "eta1": "8", "eta2": "20"},
            {"route": "103", "destination": "Serangoon", "eta1": "4", "eta2": "15"},
        ],
    },
    {
        "name": "Thanggam Stn Exit B",
        "code": "67741",
        "no_service": {"route": "679", "destination": None, "status": "Peak Hours Only"},
    },
    {
        "name": "Fernvale Primary School",
        "code": "67499",
        "no_service": {"route": "671", "destination": None, "status": "Peak Hours Only"},
    },
]

BADGE_WIDTH = 46
BADGE_HEIGHT = 21
BADGE_RADIUS = 6


def render(canvas, layout, stops=MOCK_STOPS, now=None, last_updated=None, using_cache=False):
    now = now or datetime.now()
    last_updated = last_updated or now

    _render_title(canvas, layout.title)
    _render_table_header(canvas, layout.table_header, layout.bus_columns)
    for stop_layout in layout.bus_stops:
        _render_stop(canvas, stop_layout, layout.bus_columns)
    _render_footer(canvas, layout.footer, last_updated, using_cache)


def _render_title(canvas, rect):
    icon_y = rect.y + (rect.h - HEADER_ICON_SIZE) / 2
    bus_icon(canvas, rect.x, icon_y, HEADER_ICON_SIZE)

    text_x = rect.x + HEADER_ICON_SIZE + 12
    canvas.text((text_x, rect.y + 2), "NEXT BUS", font=FONT_TITLE, bold=True)
    canvas.text((text_x, rect.bottom - 16), "From nearby bus stops", font=FONT_SUBTITLE)


def _render_table_header(canvas, rect, columns):
    canvas.rectangle((rect.x, rect.y, rect.right, rect.bottom), fill=BLACK)

    canvas.text(
        (rect.x + columns.route_x, rect.y + rect.h / 2), "ROUTE", font=FONT_TABLE_HEADER, fill=WHITE, anchor="lm", bold=True
    )
    canvas.text(
        (rect.x + columns.dest_x, rect.y + rect.h / 2),
        "DESTINATION",
        font=FONT_TABLE_HEADER,
        fill=WHITE,
        anchor="lm",
        bold=True,
    )

    arr_cx = rect.x + (columns.arr_boundary + columns.next_boundary) / 2
    next_cx = rect.x + (columns.next_boundary + rect.w) / 2

    for cx, label in ((arr_cx, "ARR"), (next_cx, "NEXT")):
        canvas.text((cx, rect.y + rect.h * 0.34), label, font=FONT_TABLE_HEADER, fill=WHITE, anchor="mm", bold=True)
        canvas.text((cx, rect.y + rect.h * 0.72), "(min)", font=FONT_TABLE_HEADER_SUB, fill=WHITE, anchor="mm")


def _render_stop(canvas, stop_layout, columns):
    name_rect = stop_layout.name
    box_rect = stop_layout.box
    stop = stop_layout.stop

    pin_h = name_rect.h * 0.6
    pin_w = pin_h * 0.62
    pin_y = name_rect.y + (name_rect.h - pin_h) / 2
    pin_icon(canvas, name_rect.x + 2, pin_y, pin_w, pin_h)

    name_x = name_rect.x + pin_w + 10
    name_cy = name_rect.y + name_rect.h / 2
    canvas.text((name_x, name_cy), stop["name"], font=FONT_STOP_NAME, anchor="lm", bold=True)

    name_w = canvas.text_width(stop["name"], font=FONT_STOP_NAME)
    canvas.text((name_x + name_w + 6, name_cy), f"({stop['code']})", font=FONT_STOP_CODE, anchor="lm")

    canvas.rectangle((box_rect.x, box_rect.y, box_rect.right, box_rect.bottom), outline=BLACK, width=1)
    arr_x = box_rect.x + columns.arr_boundary
    next_x = box_rect.x + columns.next_boundary
    canvas.line((arr_x, box_rect.y, arr_x, box_rect.bottom), fill=BLACK, width=1)
    canvas.line((next_x, box_rect.y, next_x, box_rect.bottom), fill=BLACK, width=1)

    if "no_service" in stop:
        _render_no_service_row(canvas, box_rect, columns, stop["no_service"])
        return

    row_h = box_rect.h / len(stop["services"])
    for i, service in enumerate(stop["services"]):
        row_rect = Rect(box_rect.x, box_rect.y + i * row_h, box_rect.w, row_h)
        _render_service_row(canvas, row_rect, columns, service)


def _render_service_row(canvas, row_rect, columns, service):
    row_cy = row_rect.y + row_rect.h / 2
    _render_badge(canvas, row_rect.x + columns.route_x, row_cy, service["route"])
    canvas.text((row_rect.x + columns.dest_x, row_cy), service["destination"], font=FONT_DESTINATION, anchor="lm", bold=True)

    arr_rect = Rect(row_rect.x + columns.arr_boundary, row_rect.y, columns.next_boundary - columns.arr_boundary, row_rect.h)
    next_rect = Rect(row_rect.x + columns.next_boundary, row_rect.y, row_rect.w - columns.next_boundary, row_rect.h)
    canvas.text_centered(arr_rect, service["eta1"], font=FONT_ETA, bold=True)
    canvas.text_centered(next_rect, service["eta2"], font=FONT_ETA, bold=True)


def _render_no_service_row(canvas, row_rect, columns, no_service):
    row_cy = row_rect.y + row_rect.h / 2
    _render_badge(canvas, row_rect.x + columns.route_x, row_cy, no_service["route"])

    destination = no_service["destination"]
    if destination is not None:
        # Outside-window-with-no-arrival-data case is unreachable here
        # (that's peak_only=false path or the eta1-is-not-None path
        # above); a route that should be running but has no reported
        # arrival still gets its real destination shown, same as a
        # normal service row would - "No Arrivals Reported" is the only
        # thing that's uncertain, not where the bus goes.
        canvas.text((row_rect.x + columns.dest_x, row_cy - 8), destination, font=FONT_DESTINATION, anchor="lm", bold=True)
        canvas.text((row_rect.x + columns.dest_x, row_cy + 9), no_service["status"], font=FONT_NO_SERVICE_NOTE, anchor="lm")
    else:
        # Outside the operating window: nothing meaningful to route
        # toward right now, so "Peak Hours Only" is the whole message -
        # no destination, no separate label above it.
        canvas.text(
            (row_rect.x + columns.dest_x, row_cy), no_service["status"], font=FONT_DESTINATION, anchor="lm", bold=True
        )

    arr_rect = Rect(row_rect.x + columns.arr_boundary, row_rect.y, columns.next_boundary - columns.arr_boundary, row_rect.h)
    next_rect = Rect(row_rect.x + columns.next_boundary, row_rect.y, row_rect.w - columns.next_boundary, row_rect.h)
    _render_dash(canvas, arr_rect)
    _render_dash(canvas, next_rect)


def _render_dash(canvas, rect):
    # Drawn as a vector, not the "–" character: the bundled default font
    # has no en-dash glyph.
    cx, cy = rect.x + rect.w / 2, rect.y + rect.h / 2
    half = 7
    canvas.line((cx - half, cy, cx + half, cy), fill=BLACK, width=3)


def _render_badge(canvas, x, cy, route):
    box = (x, cy - BADGE_HEIGHT / 2, x + BADGE_WIDTH, cy + BADGE_HEIGHT / 2)
    canvas.rounded_rectangle(box, radius=BADGE_RADIUS, fill=BLACK)
    canvas.text(((box[0] + box[2]) / 2, cy), route, font=FONT_BADGE, fill=WHITE, anchor="mm", bold=True)


def _render_footer(canvas, rect, last_updated, using_cache):
    canvas.rectangle((rect.x, rect.y, rect.right, rect.bottom), fill=BLACK)

    icon_size = rect.h * 0.5
    icon_x = rect.x + 14
    icon_y = rect.y + (rect.h - icon_size) / 2
    info_icon(canvas, icon_x, icon_y, icon_size)

    text_x = icon_x + icon_size + 10
    text = f"Information is provided by LTA DataMall   |   Data as at {last_updated.strftime('%H:%M')}"
    if using_cache:
        text += "   |   Using cached data"
    canvas.text((text_x, rect.y + rect.h / 2), text, font=FONT_FOOTER, fill=WHITE, anchor="lm")
