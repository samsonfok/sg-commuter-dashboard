import logging
import time
from datetime import datetime

from api.bus_provider import BusCache, get_bus_stops
from api.weather_provider import WeatherCache, get_weather
from config.loader import load_config
from renderer.canvas import Canvas
from renderer.layout import BORDER_WIDTH, CANVAS_HEIGHT, CANVAS_WIDTH, build_layout
from renderer.widgets import buses, clock, mrt, weather

logger = logging.getLogger(__name__)

OUTPUT_PATH = "dashboard.png"


def render_dashboard(config, bus_cache, weather_cache, now=None) -> Canvas:
    now = now or datetime.now()
    stops, bus_using_cache, bus_last_updated = get_bus_stops(config, bus_cache)
    weather_data, weather_using_cache, _ = get_weather(config, weather_cache)
    layout = build_layout(stops)
    canvas = Canvas(CANVAS_WIDTH, CANVAS_HEIGHT)

    canvas.rectangle((0, 0, CANVAS_WIDTH - 1, CANVAS_HEIGHT - 1), width=BORDER_WIDTH)
    canvas.line(layout.divider, width=1)

    buses.render(canvas, layout, stops=stops, now=now, last_updated=bus_last_updated, using_cache=bus_using_cache)
    clock.render(canvas, layout.clock, layout.date, now=now)
    mrt.render(canvas, layout.mrt_divider_y, layout.mrt_header, layout.mrt_rows)
    weather.render(canvas, layout.weather_divider_y, layout.weather, weather=weather_data, using_cache=weather_using_cache)

    return canvas


def run_forever(config: dict) -> None:
    bus_cache = BusCache()
    weather_cache = WeatherCache()
    interval = config["display"]["refresh_interval_seconds"]

    while True:
        try:
            canvas = render_dashboard(config, bus_cache, weather_cache)
            canvas.save(OUTPUT_PATH)
            logger.info("%s refreshed", OUTPUT_PATH)
        except Exception:
            # A bug here shouldn't take down a service meant to run
            # continuously; bus/weather fetch failures are already handled
            # inside get_bus_stops/get_weather, so anything reaching here
            # is unexpected.
            logger.exception("Unexpected error during refresh cycle, will retry")

        time.sleep(interval)


def main() -> None:
    print("SG Commuter Dashboard starting...")

    config = load_config()

    try:
        run_forever(config)
    except KeyboardInterrupt:
        logger.info("Shutting down (KeyboardInterrupt)")
        print("Stopped.")


if __name__ == "__main__":
    main()
