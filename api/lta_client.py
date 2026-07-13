"""Low-level HTTP client for the LTA DataMall endpoints (Bus Arrival v3,
Train Service Alerts).

One bus request per stop code returns arrival estimates for every service
at that stop, so callers should not loop per-route.
"""

import requests

from api.exceptions import (
    BusApiTimeoutError,
    BusApiUnavailableError,
    MrtApiTimeoutError,
    MrtApiUnavailableError,
)

ENDPOINT = "/v3/BusArrival"
TRAIN_ALERTS_ENDPOINT = "/TrainServiceAlerts"


def fetch_bus_arrivals(stop_code: str, account_key: str, base_url: str, timeout_seconds: float) -> list[dict]:
    """Returns the raw "Services" list from LTA DataMall for one bus stop.

    Raises BusApiTimeoutError or BusApiUnavailableError on any failure -
    callers are expected to fall back gracefully, not propagate these.
    """
    if not account_key:
        raise BusApiUnavailableError("No LTA account key configured")

    try:
        response = requests.get(
            base_url + ENDPOINT,
            params={"BusStopCode": stop_code},
            headers={"AccountKey": account_key, "accept": "application/json"},
            timeout=timeout_seconds,
        )
    except requests.exceptions.Timeout as exc:
        raise BusApiTimeoutError(f"LTA API timed out for stop {stop_code}") from exc
    except requests.exceptions.RequestException as exc:
        raise BusApiUnavailableError(f"LTA API unreachable for stop {stop_code}: {exc}") from exc

    if response.status_code != 200:
        raise BusApiUnavailableError(f"LTA API returned HTTP {response.status_code} for stop {stop_code}")

    try:
        payload = response.json()
    except ValueError as exc:
        raise BusApiUnavailableError(f"LTA API returned malformed JSON for stop {stop_code}") from exc

    services = payload.get("Services")
    if services is None:
        raise BusApiUnavailableError(f"LTA API response missing 'Services' for stop {stop_code}")

    return services


def fetch_train_service_alerts(account_key: str, base_url: str, timeout_seconds: float) -> dict:
    """Returns the raw "value" object from LTA DataMall Train Service
    Alerts ({"Status": 1|2, "AffectedSegments": [...], "Message": [...]}).

    Raises MrtApiTimeoutError or MrtApiUnavailableError on any failure -
    callers are expected to fall back gracefully, not propagate these.
    """
    if not account_key:
        raise MrtApiUnavailableError("No LTA account key configured")

    try:
        response = requests.get(
            base_url + TRAIN_ALERTS_ENDPOINT,
            headers={"AccountKey": account_key, "accept": "application/json"},
            timeout=timeout_seconds,
        )
    except requests.exceptions.Timeout as exc:
        raise MrtApiTimeoutError("LTA API timed out for train service alerts") from exc
    except requests.exceptions.RequestException as exc:
        raise MrtApiUnavailableError(f"LTA API unreachable for train service alerts: {exc}") from exc

    if response.status_code != 200:
        raise MrtApiUnavailableError(f"LTA API returned HTTP {response.status_code} for train service alerts")

    try:
        payload = response.json()
    except ValueError as exc:
        raise MrtApiUnavailableError("LTA API returned malformed JSON for train service alerts") from exc

    value = payload.get("value")
    if not isinstance(value, dict) or "Status" not in value:
        raise MrtApiUnavailableError("LTA API response missing 'value.Status' for train service alerts")

    return value
