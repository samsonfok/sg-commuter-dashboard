# Sprint 8 Release Notes — Live MRT/LRT Integration & Dashboard Polish

Branch: `feature/mrt-live`
Status: validated, pending release

## Summary

Sprint 8 replaces the MRT/LRT widget's mock data with live LTA DataMall
status, and follows it with a round of product-quality polish identified
during hardware verification. Both the firmware and the Python reference
renderer were updated together throughout, so they stay pixel-equivalent.

## What shipped

**Live MRT/LRT status**
- New `api/mrt_provider.py` / `firmware/src/services/mrt_service.cpp`:
  fetches LTA DataMall Train Service Alerts on a 60s cycle, mirroring the
  existing bus/weather service architecture (commit-on-success cache,
  Live/Cached/Mock header states).
- Per-line status derives solely from `AffectedSegments` - the four LRT
  loops (SK LRT (W)/(E), PG LRT (W)/(E)) are tracked as independent rows,
  never merged, config-driven via `config.yaml`'s `mrt_lines` section and
  a generated firmware header (`tools/gen_mrt_config.py` →
  `mrt_config_gen.h`).

**MRT advisory banner**
- A permanently-reserved banner row below the MRT header shows a fixed
  **"Advisory Active"** state (bitmap warning icon + text, no filled
  background) whenever LTA publishes one or more `Message[]` advisories.
- By design, this is a widget-level signal only: `Message[]` content is
  cached internally for future use but never inferred onto a specific
  line's status - only `AffectedSegments` can mark a line "Disrupted".
  The banner deliberately shows no count, to avoid implying the number
  of advisories is itself meaningful.
- The row is reserved whether or not an advisory is active, so the line
  grid below it never shifts position (avoids extra ePaper redraw).

**Bitmap header icons**
- Replaced the hand-drawn vector "vehicle badge" (used identically for
  both NEXT BUS and MRT/LRT) with dedicated bus/train/warning icons
  sourced from Phosphor Icons (MIT license, fill weight), converted to
  monochrome 1-bit bitmaps via a reproducible pipeline
  (`tools/gen_icons.py`, vendored sources in `tools/icon_sources/`).
- Bus and train icons share a 28px size for consistent visual weight; the
  advisory banner's warning icon is 14px (the smallest size at which its
  exclamation mark stayed legible in testing).

**Peak-hour bus wording**
- Routes 671/679 (AM-peak-only City Direct services) no longer show a
  generic "No Service" label. Outside the configured operating window
  they show only **"Peak Hours Only"**; inside the window with no
  reported arrival, they show the real destination with **"No Arrivals
  Reported"** underneath; inside the window with an arrival, they render
  as an ordinary service row like any other route.
- The operating window (`peak_start`/`peak_end`) is config-driven, not
  sourced from an official LTA timetable - see the caveat in
  `config/config.yaml`.

**Diagnostics groundwork**
- Firmware and Python now retain each data source's own last-successful
  timestamp independently (`gWeatherLastUpdated`, `gMrtLastUpdated` on
  the firmware side; `RefreshSchedule.last_updated` on the Python side),
  so a future diagnostics view can identify which specific source has
  gone stale rather than only knowing "something" has.

**Ghosting**
- Investigated and documented; the full-refresh cadence
  (`DISPLAY_FULL_REFRESH_EVERY`) was left unchanged pending a proper
  hardware evaluation. See `docs/ghosting-evaluation.md` for the
  procedure to follow before retuning it.

## Known Limitations

1. **First-boot advisory-logging scenario not directly validated.** The
   20-minute synchronized correlation run (API poller + serial capture)
   confirmed clean scheduler/heartbeat behaviour, correct refresh
   cadence, and accurate data-level correlation between the live LTA/NEA
   APIs and the device's own state throughout its window - but the
   device did not reboot during that run, so it could not exercise the
   specific case of the very first successful MRT fetch after power-on
   (the one case where advisory-change logging is guaranteed to fire).
   An earlier, separate boot capture showed no advisory log line on that
   first fetch despite the API having active messages at the time, but
   that capture wasn't run with synchronized API polling, so it isn't
   conclusive either. This is a **validation gap, not a demonstrated
   defect** - closing it needs one more run: a fresh reboot with the API
   poller already running beforehand, so the first fetch cycle is
   captured on both sides at once.
2. **`AffectedSegments` line-status granularity is coarser than some
   advisories.** LTA's advisory text can describe sub-line detail (e.g.
   "Sengkang West LRT Inner Loop" vs "Outer Loop") that has no
   corresponding row in the dashboard's model (SWL/SEL are two physical
   loops, not directions within one). This is an upstream API/data-model
   ceiling, not a bug - the advisory banner exists specifically so this
   class of detail isn't silently lost, without fabricating a per-line
   status the data doesn't support.
3. **Peak-hour operating window is not an authoritative schedule.** LTA's
   BusArrival API only reports live arrivals, never scheduled service
   hours, so `peak_start`/`peak_end` in `config.yaml` is an approximation
   that should be verified against the actual service and adjusted if it
   drifts.
4. **Third-party icon attribution is not yet in a canonical location.**
   The bus/train/warning icons are Phosphor Icons (MIT license);
   attribution currently lives only in `tools/icon_sources/README.md`,
   not in a top-level `THIRD_PARTY_NOTICES.md` or equivalent. Flagged
   during hardware verification, not yet resolved.
