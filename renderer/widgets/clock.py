"""Large digital clock + day badge + date widget. Local system time, no API calls."""

from datetime import datetime

from renderer.canvas import BLACK, WHITE
from renderer.fonts import FONT_CLOCK, FONT_DATE, FONT_DAY_BADGE

DAY_BADGE_WIDTH = 50
DAY_BADGE_HEIGHT = 26
DAY_BADGE_RADIUS = 6


def render(canvas, clock_rect, date_rect, now=None):
    now = now or datetime.now()

    canvas.text(
        (clock_rect.x, clock_rect.y + clock_rect.h / 2),
        now.strftime("%H:%M"),
        font=FONT_CLOCK,
        anchor="lm",
        bold=True,
        stroke_width=2,
    )

    badge_x = clock_rect.right - DAY_BADGE_WIDTH
    badge_y = clock_rect.y + 6
    badge = (badge_x, badge_y, badge_x + DAY_BADGE_WIDTH, badge_y + DAY_BADGE_HEIGHT)
    canvas.rounded_rectangle(badge, radius=DAY_BADGE_RADIUS, fill=BLACK)
    canvas.text(
        ((badge[0] + badge[2]) / 2, (badge[1] + badge[3]) / 2),
        now.strftime("%a").upper(),
        font=FONT_DAY_BADGE,
        fill=WHITE,
        anchor="mm",
        bold=True,
    )

    canvas.text(
        (date_rect.x, date_rect.y + date_rect.h / 2),
        now.strftime("%A, %d %B %Y"),
        font=FONT_DATE,
        anchor="lm",
        bold=True,
    )
