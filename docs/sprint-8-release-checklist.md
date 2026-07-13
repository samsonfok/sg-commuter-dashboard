# Sprint 8 Release Checklist

## Code quality

- [x] Python test suite passes (13/13, `uv run pytest`)
- [x] Firmware builds clean (`pio run -d firmware`), no new warnings
- [x] Python and firmware implementations kept in parity throughout
      (icons, advisory banner, peak-hour wording, layout geometry)
- [ ] `THIRD_PARTY_NOTICES.md` (or equivalent) added for Phosphor Icons
      attribution - currently only documented in
      `tools/icon_sources/README.md` (see Known Limitations)

## Hardware validation performed

- [x] Bus icon: visually recognizable, no missing pixels, no clipping
- [x] MRT/train icon: visually recognizable, correct alignment
- [x] Warning/advisory icon: legible at 14px (12px was tested and
      rejected - lost the exclamation mark)
- [x] Peak-hour wording verified in all three states (outside window,
      in-window no arrival, in-window with arrival) via rendered
      screenshots and live-API cross-checks
- [x] 20-minute synchronized correlation run (device serial + parallel
      LTA/NEA API polling, 60s cadence): scheduler/heartbeat continuous
      with no gaps, 2 full refreshes at the expected 10-render cadence,
      zero fetch failures, weather/bus/MRT data tracked API ground truth
      within their configured refresh cadences
- [x] Live MRT advisory content cross-checked against the API (2 active
      messages, 0 `AffectedSegments`, confirmed stable for the full
      20-minute window)
- [ ] First-boot advisory-logging scenario (see Known Limitations in
      release notes) - not yet conclusively validated
- [ ] Ghosting severity evaluation (see `docs/ghosting-evaluation.md`) -
      procedure documented, not yet executed as a dedicated pass

## Documentation

- [x] `docs/sprint-8-release-notes.md` - this sprint's shipped work and
      known limitations
- [x] `docs/ghosting-evaluation.md` - procedure for the still-pending
      ghosting pass
- [x] `tools/icon_sources/README.md` - icon provenance/regeneration
- [ ] Top-level third-party notices file

## Release mechanics

- [ ] Version bumped in `pyproject.toml` (recommend 0.1.0 → 0.2.0)
- [ ] Commit created on `feature/mrt-live`
- [ ] Pull request opened against `main`
- [ ] `uv.lock` reviewed (only new dev-dependency additions from `pytest`
      and its transitive deps - no runtime dependency changes)

## Recommendation

Ready to proceed to PR once the version bump and commit are made. The two
open checklist items (`THIRD_PARTY_NOTICES.md`, first-boot advisory
validation) are tracked as known limitations rather than release
blockers, per the decision to record - not block on - the first-boot
scenario specifically. `THIRD_PARTY_NOTICES.md` was not explicitly
scoped into this decision and is worth a deliberate call before or
shortly after release.
