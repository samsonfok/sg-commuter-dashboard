"""Converts NEA real-time weather data into the renderer's weather widget
data model (the same shape as renderer.widgets.weather.MOCK_WEATHER).

Follows the same architecture as bus_provider.py: a thin client
(nea_client.py) does the HTTP calls, and this module handles conversion
plus the in-memory cache used when a fetch fails.
"""

import logging
from datetime import datetime

from api.exceptions import WeatherApiError
from api.nea_client import fetch_air_temperature, fetch_relative_humidity, fetch_two_hour_forecast
from config.loader import load_config

logger = logging.getLogger(__name__)

# Shown only if the very first fetch ever fails, before any cache exists -
# "-" matches the dash convention already used elsewhere on the dashboard
# for "no data available".
NO_DATA_WEATHER = {"condition": "Unavailable", "temp_c": "-", "feels_like_c": "-"}


class WeatherCache:
    """Last successful weather reading, kept in memory only - mirrors
    BusCache in bus_provider.py."""

    def __init__(self):
        self._weather: dict | None = None
        self.last_updated: datetime | None = None

    def get(self) -> dict | None:
        return self._weather

    def set(self, weather: dict) -> None:
        self._weather = weather


def get_weather(config: dict | None = None, cache: WeatherCache | None = None) -> tuple[dict, bool, datetime | None]:
    """Returns (weather, using_cache, last_updated)."""
    config = config or load_config()
    cache = cache if cache is not None else WeatherCache()
    nea_cfg = config["api"]["nea"]

    try:
        weather = _fetch_weather(nea_cfg)
        cache.set(weather)
        cache.last_updated = datetime.now()
        return weather, False, cache.last_updated
    except WeatherApiError as exc:
        logger.warning("Weather unavailable, retrying next refresh: %s", exc)
        cached = cache.get()
        if cached is not None:
            return cached, True, cache.last_updated
        return NO_DATA_WEATHER, False, cache.last_updated


def _fetch_weather(nea_cfg: dict) -> dict:
    station_id = nea_cfg["station_id"]
    base_url = nea_cfg["base_url"]
    timeout = nea_cfg["timeout_seconds"]

    temp_c = fetch_air_temperature(station_id, base_url, timeout)
    humidity_pct = fetch_relative_humidity(station_id, base_url, timeout)
    condition = fetch_two_hour_forecast(nea_cfg["forecast_area"], base_url, timeout)

    return {
        "condition": _clean_condition(condition),
        "temp_c": round(temp_c),
        "feels_like_c": round(_heat_index_c(temp_c, humidity_pct)),
    }


def _clean_condition(condition: str) -> str:
    # NEA's forecast text carries a "(Day)"/"(Night)" qualifier (e.g.
    # "Partly Cloudy (Night)"); dropped since the widget's condition
    # column is narrow and the qualifier isn't essential information.
    return condition.removesuffix(" (Day)").removesuffix(" (Night)")


def _heat_index_c(temp_c: float, humidity_pct: float) -> float:
    """NOAA/Rothfusz heat index regression, computed in Fahrenheit (its
    native units) and converted back to Celsius.

    NEA does not publish a "feels like" figure directly, so this derives
    one from temperature + relative humidity. Singapore's climate (air
    temperature consistently above 27C / 80F) sits well within the
    regression's valid range.
    """
    t = temp_c * 9 / 5 + 32
    r = humidity_pct

    heat_index_f = (
        -42.379
        + 2.04901523 * t
        + 10.14333127 * r
        - 0.22475541 * t * r
        - 0.00683783 * t * t
        - 0.05481717 * r * r
        + 0.00122874 * t * t * r
        + 0.00085282 * t * r * r
        - 0.00000199 * t * t * r * r
    )
    return (heat_index_f - 32) * 5 / 9
