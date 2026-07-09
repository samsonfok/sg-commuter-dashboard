"""Serves MRT/LRT line status. Still mock data - no live API integration
yet - but follows the same provider shape (data, using_cache,
last_updated) as bus_provider.get_bus_stops()/weather_provider.get_weather()
so it can be gated by its own entry in the independent refresh scheduler.
"""

from datetime import datetime

from renderer.widgets.mrt import MOCK_LINES


def get_mrt_lines() -> tuple[list[dict], bool, datetime]:
    """Returns (lines, using_cache, last_updated). There is no network
    call yet to fail, so this always succeeds and using_cache is always
    False."""
    return MOCK_LINES, False, datetime.now()
