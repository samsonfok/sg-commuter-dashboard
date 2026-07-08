"""NEXT BUS widget: bus stops and arrival times. Mock data only, no API calls."""

from renderer.fonts import FONT_BODY, FONT_SECTION, FONT_SMALL, FONT_STOP_NAME

MOCK_STOPS = [
    {
        "name": "Jalan Kayu Shophouse",
        "code": "68031",
        "services": [
            {"route": "85", "destination": "Yishun", "eta1": "3", "eta2": "12"},
            {"route": "86", "destination": "Sengkang", "eta1": "Arr", "eta2": "9"},
            {"route": "103", "destination": "Serangoon", "eta1": "6", "eta2": "18"},
        ],
    },
    {
        "name": "After Abundant Grace Church",
        "code": "68039",
        "services": [
            {"route": "85", "destination": "Punggol", "eta1": "5", "eta2": "16"},
            {"route": "86", "destination": "Ang Mo Kio", "eta1": "8", "eta2": "20"},
            {"route": "103", "destination": "Yishun", "eta1": "4", "eta2": "15"},
        ],
    },
    {
        "name": "Thanggam Stn Exit B",
        "code": "67741",
        "no_service": {"route": "671", "note": "(AM Peak Only)"},
    },
    {
        "name": "Fernvale Primary School",
        "code": "67499",
        "no_service": {"route": "679", "note": "(AM Peak Only)"},
    },
]


def render(canvas, header_rect, stop_rects, columns, stops=MOCK_STOPS):
    canvas.text((header_rect.x, header_rect.y), "NEXT BUS", font=FONT_SECTION)

    for rect, stop in zip(stop_rects, stops):
        _render_stop(canvas, rect, columns, stop)


def _render_stop(canvas, rect, columns, stop):
    name_line = f"{stop['name']} ({stop['code']})"
    canvas.text((rect.x, rect.y), name_line, font=FONT_STOP_NAME)

    row_y = rect.y + 22
    row_h = 20

    if "no_service" in stop:
        ns = stop["no_service"]
        canvas.text((rect.x + columns.route_x, row_y), ns["route"], font=FONT_BODY)
        canvas.text((rect.x + columns.destination_x, row_y), "No Service", font=FONT_BODY)
        canvas.text((rect.x + columns.destination_x, row_y + row_h), ns["note"], font=FONT_SMALL)
        return

    for service in stop["services"]:
        x = rect.x
        canvas.text((x + columns.route_x, row_y), service["route"], font=FONT_BODY)
        canvas.text((x + columns.destination_x, row_y), service["destination"], font=FONT_BODY)
        canvas.text((x + columns.eta1_x, row_y), service["eta1"], font=FONT_BODY, anchor="ra")
        canvas.text((x + columns.separator_x, row_y), "|", font=FONT_BODY)
        canvas.text((x + columns.eta2_x, row_y), service["eta2"], font=FONT_BODY)
        row_y += row_h
