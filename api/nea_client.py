"""Low-level HTTP client for NEA's real-time weather APIs (data.gov.sg v2).

Unlike LTA DataMall, these endpoints are fully public - no API key is
required.
"""

import requests

from api.exceptions import WeatherApiTimeoutError, WeatherApiUnavailableError


def _get(base_url: str, path: str, timeout_seconds: float) -> dict:
    try:
        response = requests.get(base_url + path, timeout=timeout_seconds)
    except requests.exceptions.Timeout as exc:
        raise WeatherApiTimeoutError(f"NEA API timed out for {path}") from exc
    except requests.exceptions.RequestException as exc:
        raise WeatherApiUnavailableError(f"NEA API unreachable for {path}: {exc}") from exc

    if response.status_code != 200:
        raise WeatherApiUnavailableError(f"NEA API returned HTTP {response.status_code} for {path}")

    try:
        payload = response.json()
    except ValueError as exc:
        raise WeatherApiUnavailableError(f"NEA API returned malformed JSON for {path}") from exc

    if payload.get("code") != 0:
        raise WeatherApiUnavailableError(f"NEA API error for {path}: {payload.get('errorMsg')}")

    data = payload.get("data")
    if data is None:
        raise WeatherApiUnavailableError(f"NEA API response missing 'data' for {path}")

    return data


def fetch_air_temperature(station_id: str, base_url: str, timeout_seconds: float) -> float:
    data = _get(base_url, "/air-temperature", timeout_seconds)
    return _reading_for_station(data, station_id, "air-temperature")


def fetch_relative_humidity(station_id: str, base_url: str, timeout_seconds: float) -> float:
    data = _get(base_url, "/relative-humidity", timeout_seconds)
    return _reading_for_station(data, station_id, "relative-humidity")


def _reading_for_station(data: dict, station_id: str, label: str) -> float:
    readings = data.get("readings") or []
    if not readings:
        raise WeatherApiUnavailableError(f"NEA API returned no {label} readings")

    for point in readings[0].get("data", []):
        if point.get("stationId") == station_id:
            return point["value"]

    raise WeatherApiUnavailableError(f"Station {station_id} not present in {label} response")


def fetch_two_hour_forecast(area: str, base_url: str, timeout_seconds: float) -> str:
    data = _get(base_url, "/two-hr-forecast", timeout_seconds)
    items = data.get("items") or []
    if not items:
        raise WeatherApiUnavailableError("NEA API returned no forecast items")

    for entry in items[0].get("forecasts", []):
        if entry.get("area") == area:
            return entry["forecast"]

    raise WeatherApiUnavailableError(f"Area '{area}' not present in forecast response")
