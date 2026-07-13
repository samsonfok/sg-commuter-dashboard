"""Guards the generated firmware header against drifting from
config/config.yaml: the committed mrt_config_gen.h must be exactly what
tools/gen_mrt_config.py produces from the committed config."""

import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT / "tools"))

from gen_mrt_config import CONFIG_PATH, HEADER_PATH, load_mrt_lines, render_header  # noqa: E402


def test_committed_header_matches_regeneration():
    lines = load_mrt_lines(CONFIG_PATH)
    assert HEADER_PATH.read_text() == render_header(lines), (
        "mrt_config_gen.h is stale - rerun: python3 tools/gen_mrt_config.py"
    )


def test_config_has_all_four_lrt_loops_separately():
    codes = [entry["code"] for entry in load_mrt_lines(CONFIG_PATH)]
    for loop in ("SWL", "SEL", "PWL", "PEL"):
        assert loop in codes, f"LRT loop {loop} must be its own row, never merged"
