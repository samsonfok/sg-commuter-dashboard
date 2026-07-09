"""Converts LTA DataMall live arrival data into the renderer's bus stop
data model (the same shape as renderer.widgets.buses.MOCK_STOPS), merging
it with static stop/route metadata from config.yaml - the arrival API
only reports *when* a bus is coming, not stop names or destinations.
"""

import logging
from datetime import datetime

from api.exceptions import BusApiError
from api.lta_client import fetch_bus_arrivals
from config.loader import load_config

logger = logging.getLogger(__name__)

NO_ARRIVAL = "-"


def get_bus_stops(config: dict | None = None) -> list[dict]:
    config = config or load_config()
    lta_cfg = config["api"]["lta"]

    return [_build_stop(stop_cfg, lta_cfg) for stop_cfg in config["bus_stops"]]


def _build_stop(stop_cfg: dict, lta_cfg: dict) -> dict:
    try:
        raw_services = fetch_bus_arrivals(
            stop_cfg["code"], lta_cfg["account_key"], lta_cfg["base_url"], lta_cfg["timeout_seconds"]
        )
        by_route = {s["ServiceNo"]: s for s in raw_services}
        api_available = True
    except BusApiError as exc:
        logger.warning("Bus arrivals unavailable for stop %s: %s", stop_cfg["code"], exc)
        by_route = {}
        api_available = False

    services = []
    for svc_cfg in stop_cfg["services"]:
        raw = by_route.get(svc_cfg["route"])
        eta1 = _eta_from(raw, "NextBus") if raw else None
        eta2 = _eta_from(raw, "NextBus2") if raw else None

        if eta1 is None and api_available and svc_cfg.get("peak_only"):
            # A live response (not just an unreachable API) confirming no
            # upcoming bus for a known peak-only route: this stop has
            # exactly one such route, so the whole stop becomes the
            # existing "no service" block rather than a per-row dash.
            return {
                "name": stop_cfg["name"],
                "code": stop_cfg["code"],
                "no_service": {"route": svc_cfg["route"], "note": "(AM Peak Only)"},
            }

        services.append(
            {
                "route": svc_cfg["route"],
                "destination": svc_cfg["destination"],
                "eta1": eta1 or NO_ARRIVAL,
                "eta2": eta2 or NO_ARRIVAL,
            }
        )

    return {"name": stop_cfg["name"], "code": stop_cfg["code"], "services": services}


def _eta_from(raw_service: dict, key: str) -> str | None:
    next_bus = raw_service.get(key) or {}
    estimated_arrival = next_bus.get("EstimatedArrival")
    if not estimated_arrival:
        return None

    arrival = datetime.fromisoformat(estimated_arrival)
    now = datetime.now(arrival.tzinfo)
    minutes = (arrival - now).total_seconds() / 60
    return "Arr" if minutes <= 1 else str(round(minutes))
