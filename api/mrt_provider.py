"""Serves MRT/LRT line status from LTA DataMall Train Service Alerts.

Per-line status derives from value.Status + AffectedSegments[].Line,
mapped onto display rows via config.yaml's "mrt_lines" section - this
module contains no line codes, and the four LRT loops (SWL/SEL/PWL/PEL)
are tracked separately, never merged. value.Message[] advisories are kept
in the model and cache and logged when they change, but not rendered (v1).

Follows the same architecture as weather_provider.py: lta_client does the
HTTP call, this module handles conversion plus the in-memory cache used
when a fetch fails.
"""

import logging
from datetime import datetime

from api.exceptions import MrtApiError
from api.lta_client import fetch_train_service_alerts
from config.loader import load_config
from renderer.widgets.mrt import MrtDataStatus

logger = logging.getLogger(__name__)

MAX_MESSAGES = 2


class MrtCache:
    """Last successful line statuses + advisories, kept in memory only -
    mirrors WeatherCache in weather_provider.py."""

    def __init__(self):
        self.lines: list[dict] | None = None
        self.messages: list[dict] = []
        self.last_updated: datetime | None = None


def get_mrt_lines(config: dict | None = None, cache: MrtCache | None = None) -> tuple[list[dict], MrtDataStatus, datetime | None]:
    """Returns (lines, data_status, last_updated). lines is one dict per
    config.yaml mrt_lines entry, in display order:
    {"code": <display label>, "operational": bool}."""
    config = config or load_config()
    cache = cache if cache is not None else MrtCache()
    lta_cfg = config["api"]["lta"]

    try:
        value = fetch_train_service_alerts(lta_cfg["account_key"], lta_cfg["base_url"], lta_cfg["timeout_seconds"])
    except MrtApiError as exc:
        logger.warning("Train service alerts unavailable, retrying next refresh: %s", exc)
        if cache.lines is not None:
            return cache.lines, MrtDataStatus.CACHED, cache.last_updated
        return _mock_lines(config), MrtDataStatus.MOCK, None

    lines = _map_lines(config["mrt_lines"], value.get("AffectedSegments") or [])
    messages = [
        {"content": m.get("Content", ""), "created_date": m.get("CreatedDate", "")}
        for m in (value.get("Message") or [])[:MAX_MESSAGES]
    ]
    _log_changed_advisories(cache.messages, messages)

    cache.lines = lines
    cache.messages = messages
    cache.last_updated = datetime.now()
    return lines, MrtDataStatus.LIVE, cache.last_updated


def _mock_lines(config: dict) -> list[dict]:
    """All-operational fallback rows, derived from the same config table so
    the mock can never drift from the configuration."""
    return [{"code": entry["display"], "operational": True} for entry in config["mrt_lines"]]


def _map_lines(line_configs: list[dict], affected_segments: list[dict]) -> list[dict]:
    disrupted_codes = set()
    known_codes = {entry["code"] for entry in line_configs}
    for segment in affected_segments:
        api_code = segment.get("Line")
        if not api_code:
            continue
        if api_code not in known_codes:
            logger.info("Ignoring unmapped line code %r in AffectedSegments", api_code)
            continue
        disrupted_codes.add(api_code)

    return [
        {"code": entry["display"], "operational": entry["code"] not in disrupted_codes}
        for entry in line_configs
    ]


def _log_changed_advisories(old: list[dict], new: list[dict]) -> None:
    """Advisories are logged only when they change - at the configured
    poll cadence, logging every cycle would drown the log file."""
    if [m["content"] for m in old] == [m["content"] for m in new]:
        return
    if not new:
        logger.info("Train service advisories cleared")
        return
    for message in new:
        logger.info("Train service advisory (%s): %s", message["created_date"], message["content"])
