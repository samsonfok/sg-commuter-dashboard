"""Large digital clock + date widget. Uses local system time, not an API call."""

from datetime import datetime

from renderer.fonts import FONT_CLOCK, FONT_DATE


def render(canvas, rect, now=None):
    now = now or datetime.now()
    time_str = now.strftime("%H:%M")
    date_str = now.strftime("%A, %d %B %Y")

    canvas.text((rect.x, rect.y), time_str, font=FONT_CLOCK)
    canvas.text((rect.x, rect.y + 84), date_str, font=FONT_DATE)
