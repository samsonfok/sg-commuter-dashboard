"""Converts LTA DataMall live arrival data into the renderer's bus stop
data model (the same shape as renderer.widgets.buses.MOCK_STOPS), merging
it with static stop/route metadata from config.yaml - the arrival API
only reports *when* a bus is coming, not stop names or destinations.

Also holds the in-memory cache used to keep showing the last successful
data for a stop when a later refresh cycle's fetch fails.
"""

import logging
from datetime import datetime, timedelta, timezone

from api.exceptions import BusApiError
from api.lta_client import fetch_bus_arrivals
from config.loader import load_config

logger = logging.getLogger(__name__)

NO_ARRIVAL = "-"
SGT = timezone(timedelta(hours=8))


class BusCache:
    """Last successful raw LTA response per stop, kept in memory only -
    lives for the process's lifetime, nothing is persisted to disk.
    """

    def __init__(self):
        self._raw_by_stop: dict[str, list[dict]] = {}
        self.last_updated: datetime | None = None

    def get(self, stop_code: str) -> list[dict] | None:
        return self._raw_by_stop.get(stop_code)

    def set(self, stop_code: str, raw_services: list[dict]) -> None:
        self._raw_by_stop[stop_code] = raw_services


def get_bus_stops(config: dict | None = None, cache: BusCache | None = None) -> tuple[list[dict], bool, datetime | None]:
    """Returns (stops, using_cache, last_updated).

    using_cache is True if any stop's data this call came from a previous
    successful fetch rather than a fresh one. last_updated is the last
    time every configured stop fetched successfully in the same call.
    """
    config = config or load_config()
    cache = cache if cache is not None else BusCache()
    lta_cfg = config["api"]["lta"]

    stops = []
    any_from_cache = False
    all_fresh = True

    for stop_cfg in config["bus_stops"]:
        stop, from_cache, fetched_fresh = _build_stop(stop_cfg, lta_cfg, cache)
        stops.append(stop)
        any_from_cache = any_from_cache or from_cache
        all_fresh = all_fresh and fetched_fresh

    if all_fresh:
        cache.last_updated = datetime.now()

    return stops, any_from_cache, cache.last_updated


def _build_stop(stop_cfg: dict, lta_cfg: dict, cache: BusCache) -> tuple[dict, bool, bool]:
    stop_code = stop_cfg["code"]

    try:
        raw_services = fetch_bus_arrivals(
            stop_code, lta_cfg["account_key"], lta_cfg["base_url"], lta_cfg["timeout_seconds"]
        )
        cache.set(stop_code, raw_services)
        from_cache = False
        fetched_fresh = True
    except BusApiError as exc:
        logger.warning("Bus arrivals unavailable for stop %s, retrying next refresh: %s", stop_code, exc)
        cached = cache.get(stop_code)
        raw_services = cached if cached is not None else []
        from_cache = cached is not None
        fetched_fresh = False

    by_route = {s["ServiceNo"]: s for s in raw_services}
    have_valid_data = fetched_fresh or from_cache
    stop = _stop_from_raw(stop_cfg, by_route, have_valid_data)

    return stop, from_cache, fetched_fresh


def _stop_from_raw(stop_cfg: dict, by_route: dict, have_valid_data: bool) -> dict:
    services = []
    for svc_cfg in stop_cfg["services"]:
        raw = by_route.get(svc_cfg["route"])
        eta1 = _eta_from(raw, "NextBus") if raw else None
        eta2 = _eta_from(raw, "NextBus2") if raw else None

        if eta1 is None and have_valid_data and svc_cfg.get("peak_only"):
            # A real response (fresh or cached, not just an unreachable
            # API) confirming no upcoming bus for a known peak-only route:
            # this stop has exactly one such route, so the whole stop
            # becomes the "no service" block. BusArrival can't distinguish
            # "outside operating hours" from "should be running but isn't
            # showing an arrival" from "suspended" - it only ever reports
            # "no arrival". We can at least rule the first case in/out by
            # clock time; the other two remain indistinguishable, so
            # "No Arrivals Reported" is deliberately non-committal rather
            # than implying either. destination is None outside the
            # window (nothing meaningful to route toward right now, so
            # "Peak Hours Only" is the whole message) and the real
            # destination inside it (a route that should be running but
            # isn't showing an arrival still gets its destination shown,
            # same as a normal service row would).
            if _in_peak_window(svc_cfg):
                no_service = {"route": svc_cfg["route"], "destination": svc_cfg["destination"], "status": "No Arrivals Reported"}
            else:
                no_service = {"route": svc_cfg["route"], "destination": None, "status": "Peak Hours Only"}
            return {"name": stop_cfg["name"], "code": stop_cfg["code"], "no_service": no_service}

        services.append(
            {
                "route": svc_cfg["route"],
                "destination": svc_cfg["destination"],
                "eta1": eta1 or NO_ARRIVAL,
                "eta2": eta2 or NO_ARRIVAL,
            }
        )

    return {"name": stop_cfg["name"], "code": stop_cfg["code"], "services": services}


def _in_peak_window(svc_cfg: dict) -> bool:
    start_h, start_m = (int(x) for x in svc_cfg["peak_start"].split(":"))
    end_h, end_m = (int(x) for x in svc_cfg["peak_end"].split(":"))
    now = datetime.now(SGT).time()
    return (start_h, start_m) <= (now.hour, now.minute) < (end_h, end_m)


def _eta_from(raw_service: dict, key: str) -> str | None:
    next_bus = raw_service.get(key) or {}
    estimated_arrival = next_bus.get("EstimatedArrival")
    if not estimated_arrival:
        return None

    arrival = datetime.fromisoformat(estimated_arrival)
    now = datetime.now(arrival.tzinfo)
    minutes = (arrival - now).total_seconds() / 60
    return "Arr" if minutes <= 1 else str(round(minutes))
