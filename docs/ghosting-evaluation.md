# Evaluating ePaper ghosting on hardware

`DISPLAY_FULL_REFRESH_EVERY` (`firmware/include/app_config.h`) controls how
many partial refreshes happen between full (flashing) refreshes. Partial
refreshes never re-sync the UC8179 controller's internal "old frame" plane,
so gray ghosting slowly accumulates around repeatedly-redrawn black regions
until the next full refresh clears it. Lowering the constant trades more
frequent flashing for less accumulated ghosting; this doc is the procedure
for judging that tradeoff on real hardware before touching the value - per
the visual acceptance checklist, the ePaper panel itself is the source of
truth here, not serial output.

## Procedure

1. Flash the current firmware and let the dashboard run undisturbed for at
   least `DISPLAY_FULL_REFRESH_EVERY` render cycles (renders happen once a
   minute once the clock is NTP-synced, so ~10 minutes at the current
   value of 10) - long enough to observe at least one full refresh.
2. Watch the MRT/LRT rows in particular (the check-mark icons are the
   worst-observed ghosting spot) immediately after each partial refresh.
   Note the render count (since the last full refresh) at which ghosting
   first becomes visible to the eye at normal viewing distance/lighting -
   not just detectable on close inspection.
3. Also note whether ghosting is visible anywhere else on the panel (bus
   badges, weather icon, footer bar) - if a different region ghosts worse
   than the MRT icons, that changes which UI change (if any, see
   `renderMrt`) is worth prioritizing over just retuning the cadence.
4. Repeat across a few full-refresh cycles to check the pattern is
   consistent, not a one-off.
5. Compare the render count from step 2 against the current
   `DISPLAY_FULL_REFRESH_EVERY` value:
   - If ghosting becomes visible well *before* the Nth render, the cadence
     is too loose for this panel/environment - lower the constant.
   - If it's still clean right up to the full refresh, the cadence has
     headroom - raising it trades less-frequent flashing for (currently
     unknown) additional ghosting risk; only do this deliberately, and
     re-run this procedure afterward.
6. Record the observed "ghosting becomes visible at render N" result
   somewhere durable (commit message, project memory, or a note in this
   file) alongside the firmware/build version tested, so future tuning
   isn't starting from scratch.

## What this doesn't cover

This procedure evaluates the existing mitigation (full-refresh cadence)
only. It does not evaluate the two other mitigations identified during
the ghosting investigation - re-syncing the controller's old-plane on
partial updates (would require patching the vendored Seeed_GFX library),
or triggering an extra full refresh specifically when the MRT disruption
set changes rather than on a fixed render count. Both remain unimplemented
pending a decision informed by this procedure's results.
