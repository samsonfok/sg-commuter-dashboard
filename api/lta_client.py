"""Low-level HTTP client for the LTA DataMall Bus Arrival (v3) endpoint.

One request per bus stop code returns arrival estimates for every service
at that stop, so callers should not loop per-route.
"""

import requests

from api.exceptions import BusApiTimeoutError, BusApiUnavailableError

ENDPOINT = "/v3/BusArrival"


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
