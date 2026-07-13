import logging
import time
from datetime import datetime

from api.bus_provider import BusCache, get_bus_stops
from api.mrt_provider import MrtCache, get_mrt_lines
from api.weather_provider import WeatherCache, get_weather
from config.loader import load_config
from renderer.canvas import Canvas
from renderer.layout import BORDER_WIDTH, CANVAS_HEIGHT, CANVAS_WIDTH, build_layout
from renderer.widgets import buses, clock, mrt, weather

logger = logging.getLogger(__name__)

OUTPUT_PATH = "dashboard.png"


class RefreshSchedule:
    """Gates a data source behind its own refresh interval: fetch_fn is
    only called once interval_seconds have elapsed since the last call -
    otherwise the previous result is returned with no new network
    request, per source, independently of every other source.
    """

    def __init__(self, interval_seconds: float, fetch_fn):
        self._interval_seconds = interval_seconds
        self._fetch_fn = fetch_fn
        self._result = None
        self._last_fetched_at: float | None = None

    def due(self, now_monotonic: float) -> bool:
        return self._last_fetched_at is None or (now_monotonic - self._last_fetched_at) >= self._interval_seconds

    def get(self, now_monotonic: float):
        if self.due(now_monotonic):
            self._result = self._fetch_fn()
            self._last_fetched_at = now_monotonic
        return self._result

    @property
    def last_updated(self) -> datetime | None:
        """The data's own last-successful-fetch timestamp (every provider's
        fetch_fn returns (data, using_cache/status, last_updated)) - kept
        independently per schedule instance so a future diagnostics view
        can tell which specific source (bus/weather/mrt) has gone stale,
        rather than only knowing "something" is."""
        return self._result[2] if self._result is not None else None


def render_dashboard(
    stops, weather_data, mrt_lines, mrt_status, has_advisory, now, bus_using_cache, bus_last_updated, weather_using_cache
) -> Canvas:
    layout = build_layout(stops, mrt_line_count=len(mrt_lines))
    canvas = Canvas(CANVAS_WIDTH, CANVAS_HEIGHT)

    canvas.rectangle((0, 0, CANVAS_WIDTH - 1, CANVAS_HEIGHT - 1), width=BORDER_WIDTH)
    canvas.line(layout.divider, width=1)

    buses.render(canvas, layout, stops=stops, now=now, last_updated=bus_last_updated, using_cache=bus_using_cache)
    clock.render(canvas, layout.clock, layout.date, now=now)
    mrt.render(
        canvas,
        layout.mrt_divider_y,
        layout.mrt_header,
        layout.mrt_advisory,
        layout.mrt_rows,
        lines=mrt_lines,
        data_status=mrt_status,
        has_advisory=has_advisory,
    )
    weather.render(
        canvas, layout.weather_divider_y, layout.weather, weather=weather_data, using_cache=weather_using_cache
    )

    return canvas


def run_forever(config: dict) -> None:
    bus_cache = BusCache()
    weather_cache = WeatherCache()
    mrt_cache = MrtCache()
    refresh_cfg = config["display"]["refresh"]

    bus_schedule = RefreshSchedule(refresh_cfg["bus_seconds"], lambda: get_bus_stops(config, bus_cache))
    weather_schedule = RefreshSchedule(refresh_cfg["weather_seconds"], lambda: get_weather(config, weather_cache))
    mrt_schedule = RefreshSchedule(refresh_cfg["mrt_seconds"], lambda: get_mrt_lines(config, mrt_cache))
    tick_seconds = refresh_cfg["tick_seconds"]

    last_rendered_minute = None

    while True:
        now_monotonic = time.monotonic()
        now = datetime.now()
        current_minute = now.strftime("%Y-%m-%d %H:%M")

        any_due = bus_schedule.due(now_monotonic) or weather_schedule.due(now_monotonic) or mrt_schedule.due(now_monotonic)
        minute_changed = current_minute != last_rendered_minute

        if any_due or minute_changed:
            try:
                # Each .get() returns fresh data only if that source's own
                # schedule is due; otherwise its last cached result, with
                # no network request - the render below always uses
                # whichever of those it got. Each schedule separately
                # retains its own .last_updated (see RefreshSchedule
                # above) for future diagnostics use.
                stops, bus_using_cache, bus_last_updated = bus_schedule.get(now_monotonic)
                weather_data, weather_using_cache, _ = weather_schedule.get(now_monotonic)
                mrt_lines, mrt_status, _ = mrt_schedule.get(now_monotonic)
                has_advisory = len(mrt_cache.messages) > 0

                canvas = render_dashboard(
                    stops,
                    weather_data,
                    mrt_lines,
                    mrt_status,
                    has_advisory,
                    now,
                    bus_using_cache,
                    bus_last_updated,
                    weather_using_cache,
                )
                canvas.save(OUTPUT_PATH)
                logger.info("%s refreshed", OUTPUT_PATH)
            except Exception:
                # A bug here shouldn't take down a service meant to run
                # continuously; provider fetch failures are already
                # handled inside get_bus_stops/get_weather, so anything
                # reaching here is unexpected.
                logger.exception("Unexpected error during refresh cycle, will retry")
            finally:
                last_rendered_minute = current_minute

        time.sleep(tick_seconds)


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
