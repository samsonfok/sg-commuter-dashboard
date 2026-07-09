"""Weather widget. Renders whatever weather dict it's given (live or mock)."""

from renderer.canvas import BLACK
from renderer.fonts import FONT_FEELS_LIKE, FONT_TEMP, FONT_WEATHER_CONDITION, FONT_WEATHER_LABEL
from renderer.icons import sun_icon

MOCK_WEATHER = {
    "condition": "Sunny",
    "temp_c": 30,
    "feels_like_c": 34,
}

ICON_SIZE = 46


def render(canvas, divider_y, rect, weather=MOCK_WEATHER, using_cache=False):
    canvas.line((rect.x, divider_y, rect.right, divider_y), fill=BLACK, width=1)

    icon_y = rect.y + (rect.h - ICON_SIZE) / 2
    sun_icon(canvas, rect.x, icon_y, ICON_SIZE)

    text_x = rect.x + ICON_SIZE + 14
    canvas.text((text_x, rect.y + rect.h * 0.34), "WEATHER", font=FONT_WEATHER_LABEL, anchor="lm", bold=True)
    canvas.text((text_x, rect.y + rect.h * 0.70), weather["condition"], font=FONT_WEATHER_CONDITION, anchor="lm")

    temp_x = rect.x + rect.w * 0.62
    canvas.text((temp_x, rect.y + rect.h * 0.36), f"{weather['temp_c']}°C", font=FONT_TEMP, anchor="lm", bold=True)
    canvas.text(
        (temp_x, rect.y + rect.h * 0.76), f"Feels {weather['feels_like_c']}°C", font=FONT_FEELS_LIKE, anchor="lm"
    )

    if using_cache:
        # Sits in the gap above the temperature block, left of nothing and
        # right of the icon - the one part of this rect nothing else draws
        # into, so this doesn't require any layout.py geometry change.
        canvas.text((rect.right, rect.y + rect.h * 0.12), "Using cached data", font=FONT_FEELS_LIKE, anchor="rm")
