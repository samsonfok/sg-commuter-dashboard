import logging
from datetime import datetime

from api.bus_provider import get_bus_stops
from config.loader import load_config
from renderer.canvas import Canvas
from renderer.layout import BORDER_WIDTH, CANVAS_HEIGHT, CANVAS_WIDTH, build_layout
from renderer.widgets import buses, clock, mrt, weather

OUTPUT_PATH = "dashboard.png"


def render_dashboard(config, now=None) -> Canvas:
    now = now or datetime.now()
    stops = get_bus_stops(config)
    layout = build_layout(stops)
    canvas = Canvas(CANVAS_WIDTH, CANVAS_HEIGHT)

    canvas.rectangle((0, 0, CANVAS_WIDTH - 1, CANVAS_HEIGHT - 1), width=BORDER_WIDTH)
    canvas.line(layout.divider, width=1)

    buses.render(canvas, layout, stops=stops, now=now)
    clock.render(canvas, layout.clock, layout.date, now=now)
    mrt.render(canvas, layout.mrt_divider_y, layout.mrt_header, layout.mrt_rows)
    weather.render(canvas, layout.weather_divider_y, layout.weather)

    return canvas


def main() -> None:
    print("SG Commuter Dashboard starting...")

    config = load_config()
    logging.basicConfig(filename=config["logging"]["file"], level=config["logging"]["level"])

    canvas = render_dashboard(config)
    canvas.save(OUTPUT_PATH)
    print(f"{OUTPUT_PATH} generated.")


if __name__ == "__main__":
    main()
