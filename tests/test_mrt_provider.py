"""Unit tests for api.mrt_provider - the executable spec for the C++ port
(firmware/src/services/mrt_service.cpp). Fixtures follow the LTA DataMall
Train Service Alerts "value" object shape.

Covers the Sprint 8 design's testing plan: one independent test per LRT
loop (never merged), multi-segment disruptions, unknown codes, Message[]
preservation through the cache, malformed-payload fallback, and the
config-driven mapping (adding a line without touching the implementation).
"""

import pytest

import api.mrt_provider as mrt_provider
from api.exceptions import MrtApiUnavailableError
from api.mrt_provider import MrtCache, get_mrt_lines
from renderer.widgets.mrt import MrtDataStatus

MRT_LINES_CONFIG = [
    {"code": "SWL", "display": "SK LRT (W)"},
    {"code": "SEL", "display": "SK LRT (E)"},
    {"code": "PWL", "display": "PG LRT (W)"},
    {"code": "PEL", "display": "PG LRT (E)"},
    {"code": "NEL", "display": "NEL"},
    {"code": "NSL", "display": "NSL"},
    {"code": "CCL", "display": "CCL"},
    {"code": "TEL", "display": "TEL"},
    {"code": "DTL", "display": "DTL"},
    {"code": "EWL", "display": "EWL"},
]


def make_config(mrt_lines=None):
    return {
        "api": {"lta": {"account_key": "test-key", "base_url": "http://test", "timeout_seconds": 1}},
        "mrt_lines": mrt_lines if mrt_lines is not None else MRT_LINES_CONFIG,
    }


def alerts(status=1, segments=(), messages=()):
    return {
        "Status": status,
        "AffectedSegments": [{"Line": code} for code in segments],
        "Message": [{"Content": content, "CreatedDate": "2026-07-13 12:00:00"} for content in messages],
    }


def stub_alerts(monkeypatch, value):
    monkeypatch.setattr(mrt_provider, "fetch_train_service_alerts", lambda *args: value)


def stub_failure(monkeypatch):
    def raise_unavailable(*args):
        raise MrtApiUnavailableError("test failure")

    monkeypatch.setattr(mrt_provider, "fetch_train_service_alerts", raise_unavailable)


def states(lines):
    return {line["code"]: line["operational"] for line in lines}


def test_all_normal(monkeypatch):
    stub_alerts(monkeypatch, alerts(status=1))
    lines, status, last_updated = get_mrt_lines(make_config(), MrtCache())

    assert status == MrtDataStatus.LIVE
    assert last_updated is not None
    assert [line["code"] for line in lines] == [e["display"] for e in MRT_LINES_CONFIG]
    assert all(line["operational"] for line in lines)


@pytest.mark.parametrize(
    ("api_code", "display", "sibling"),
    [
        ("SWL", "SK LRT (W)", "SK LRT (E)"),
        ("SEL", "SK LRT (E)", "SK LRT (W)"),
        ("PWL", "PG LRT (W)", "PG LRT (E)"),
        ("PEL", "PG LRT (E)", "PG LRT (W)"),
    ],
)
def test_each_lrt_loop_is_independent(monkeypatch, api_code, display, sibling):
    """A disruption on one LRT loop must flip only its own row - the
    sibling loop (and every other line) stays operational."""
    stub_alerts(monkeypatch, alerts(status=2, segments=[api_code]))
    lines, status, _ = get_mrt_lines(make_config(), MrtCache())

    assert status == MrtDataStatus.LIVE
    line_states = states(lines)
    assert line_states[display] is False
    assert line_states[sibling] is True
    assert sum(1 for operational in line_states.values() if not operational) == 1


def test_multi_segment_disruption(monkeypatch):
    stub_alerts(monkeypatch, alerts(status=2, segments=["NEL", "PEL"]))
    lines, _, _ = get_mrt_lines(make_config(), MrtCache())

    line_states = states(lines)
    assert line_states["NEL"] is False
    assert line_states["PG LRT (E)"] is False
    assert line_states["PG LRT (W)"] is True
    assert sum(1 for operational in line_states.values() if not operational) == 2


def test_unknown_line_code_is_ignored(monkeypatch):
    stub_alerts(monkeypatch, alerts(status=2, segments=["BPL", "NEL"]))
    lines, status, _ = get_mrt_lines(make_config(), MrtCache())

    assert status == MrtDataStatus.LIVE
    line_states = states(lines)
    assert line_states["NEL"] is False
    assert sum(1 for operational in line_states.values() if not operational) == 1


def test_messages_preserved_in_model_and_cache(monkeypatch):
    cache = MrtCache()
    stub_alerts(monkeypatch, alerts(messages=["DTL planned closure", "SWL loop closed"]))
    get_mrt_lines(make_config(), cache)

    assert [m["content"] for m in cache.messages] == ["DTL planned closure", "SWL loop closed"]

    # A later failed fetch serves the cache - lines AND advisories intact.
    stub_failure(monkeypatch)
    lines, status, _ = get_mrt_lines(make_config(), cache)
    assert status == MrtDataStatus.CACHED
    assert [m["content"] for m in cache.messages] == ["DTL planned closure", "SWL loop closed"]
    assert all(line["operational"] for line in lines)


def test_failure_before_any_success_returns_mock(monkeypatch):
    stub_failure(monkeypatch)
    lines, status, last_updated = get_mrt_lines(make_config(), MrtCache())

    assert status == MrtDataStatus.MOCK
    assert last_updated is None
    assert [line["code"] for line in lines] == [e["display"] for e in MRT_LINES_CONFIG]
    assert all(line["operational"] for line in lines)


def test_failure_after_success_returns_cached_disruption(monkeypatch):
    """Stale disruption info beats silently reverting to 'all normal'."""
    cache = MrtCache()
    stub_alerts(monkeypatch, alerts(status=2, segments=["SEL"]))
    get_mrt_lines(make_config(), cache)

    stub_failure(monkeypatch)
    lines, status, _ = get_mrt_lines(make_config(), cache)

    assert status == MrtDataStatus.CACHED
    assert states(lines)["SK LRT (E)"] is False


def test_config_driven_mapping_supports_new_lines(monkeypatch):
    """Adding BPL to the config yields an 11th row with no code change."""
    config = make_config(MRT_LINES_CONFIG + [{"code": "BPL", "display": "BPL"}])
    stub_alerts(monkeypatch, alerts(status=2, segments=["BPL"]))
    lines, _, _ = get_mrt_lines(config, MrtCache())

    assert len(lines) == 11
    assert states(lines)["BPL"] is False
