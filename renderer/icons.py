"""Small reusable vector icons, since the bundled font has no icon glyphs.

Every icon is drawn from primitives (ellipse/polygon/line) so it renders
identically regardless of platform font availability.
"""

import math

from renderer.canvas import BLACK, WHITE


def vehicle_badge(canvas, rect, radius=8):
    """Black rounded-square badge with a simplified white vehicle silhouette.

    Used for both the NEXT BUS and MRT/LRT section header icons.
    """
    canvas.rounded_rectangle((rect.x, rect.y, rect.right, rect.bottom), radius=radius, fill=BLACK)

    pad_x = rect.w * 0.22
    pad_top = rect.h * 0.22
    pad_bottom = rect.h * 0.30
    body = (rect.x + pad_x, rect.y + pad_top, rect.right - pad_x, rect.bottom - pad_bottom)
    canvas.rounded_rectangle(body, radius=rect.w * 0.12, fill=WHITE)

    div_x = body[0] + (body[2] - body[0]) * 0.32
    canvas.line((div_x, body[1] + 2, div_x, body[3] - 2), fill=BLACK, width=2)

    wheel_r = rect.w * 0.09
    wheel_y = body[3]
    for frac in (0.28, 0.72):
        wx = body[0] + (body[2] - body[0]) * frac
        canvas.ellipse((wx - wheel_r, wheel_y - wheel_r, wx + wheel_r, wheel_y + wheel_r), fill=BLACK)


def pin_icon(canvas, x, y, w, h):
    """Filled map-pin/teardrop marker, used before each bus stop name."""
    circle_d = w
    cx = x + w / 2
    canvas.ellipse((x, y, x + circle_d, y + circle_d), fill=BLACK)

    neck_y = y + circle_d * 0.55
    canvas.polygon([(x, neck_y), (x + w, neck_y), (cx, y + h)], fill=BLACK)

    hole_r = w * 0.22
    hole_cy = y + circle_d * 0.42
    canvas.ellipse((cx - hole_r, hole_cy - hole_r, cx + hole_r, hole_cy + hole_r), fill=WHITE)


def check_circle(canvas, x, y, size):
    """Black filled circle with a white checkmark, for MRT/LRT line status."""
    canvas.ellipse((x, y, x + size, y + size), fill=BLACK)
    stroke = max(2, round(size * 0.13))
    canvas.line(
        [
            (x + size * 0.22, y + size * 0.52),
            (x + size * 0.42, y + size * 0.72),
            (x + size * 0.80, y + size * 0.28),
        ],
        fill=WHITE,
        width=stroke,
    )


def info_icon(canvas, x, y, size):
    """White filled circle with a black 'i', for use on the dark footer bar."""
    canvas.ellipse((x, y, x + size, y + size), fill=WHITE)
    cx = x + size / 2
    dot_r = max(1, size * 0.09)
    canvas.ellipse((cx - dot_r, y + size * 0.22 - dot_r, cx + dot_r, y + size * 0.22 + dot_r), fill=BLACK)
    stem_w = size * 0.16
    canvas.rounded_rectangle(
        (cx - stem_w / 2, y + size * 0.40, cx + stem_w / 2, y + size * 0.78), radius=stem_w / 2, fill=BLACK
    )


def sun_icon(canvas, x, y, size):
    """Circle with 8 radiating rays, for the weather widget."""
    cx, cy = x + size / 2, y + size / 2
    r = size * 0.28
    ring_width = max(2, round(size * 0.08))
    canvas.ellipse((cx - r, cy - r, cx + r, cy + r), outline=BLACK, width=ring_width)

    ray_inner = r + size * 0.08
    ray_outer = ray_inner + size * 0.16
    for angle_deg in range(0, 360, 45):
        angle = math.radians(angle_deg)
        x1 = cx + math.cos(angle) * ray_inner
        y1 = cy + math.sin(angle) * ray_inner
        x2 = cx + math.cos(angle) * ray_outer
        y2 = cy + math.sin(angle) * ray_outer
        canvas.line((x1, y1, x2, y2), fill=BLACK, width=ring_width)
