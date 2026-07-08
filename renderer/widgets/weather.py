"""Weather widget. Mock data only, no API calls."""

from renderer.fonts import FONT_BODY, FONT_SECTION

MOCK_WEATHER = {
    "condition": "Sunny",
    "temp_c": 30,
    "feels_like_c": 34,
}


def render(canvas, rect, weather=MOCK_WEATHER):
    canvas.text((rect.x, rect.y), "Weather", font=FONT_SECTION)

    row_y = rect.y + 28
    canvas.text((rect.x, row_y), weather["condition"], font=FONT_BODY)
    row_y += 22
    canvas.text((rect.x, row_y), f"{weather['temp_c']}°C", font=FONT_BODY)
    row_y += 22
    canvas.text((rect.x, row_y), f"Feels {weather['feels_like_c']}°C", font=FONT_BODY)
