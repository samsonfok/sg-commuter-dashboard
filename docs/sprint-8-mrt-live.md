# Sprint 8 Design — Live MRT/LRT Service Status

Status: **awaiting approval — no code written**
Branch: `feature/mrt-live`
Author: prepared 2026-07-13, based on the live API probe performed during the
Sprint 7 review cycle. Revised 2026-07-13 per review: LRT loops kept
separate, `Message[]` preserved, mapping moved to configuration, per-loop
test coverage.

## Goal

Replace the MRT/LRT widget's mock rows (and their "Mock Data" header tag)
with live line status, following the same service architecture the bus and
weather sources already use. The Python reference (`api/mrt_provider.py`)
gets the same integration so it stays the authoritative model.

## 1. Data source

**LTA DataMall — Train Service Alerts.** Probe-tested on 2026-07-13 with
this project's existing DataMall account key: returned `Status: 1` (all
lines normal), empty `AffectedSegments`, and two real planned-adjustment
advisories in `Message[]` (DTL Friday-night closures, Sengkang West LRT
inner-loop closure), confirming the feed is actively maintained.

Response model (fields we consume in **bold**):

```json
{
  "value": {
    "Status": 1,                 // 1 = all normal, 2 = disruption ongoing
    "AffectedSegments": [ {      // present only during disruptions
      "Line": "NEL",             // line code, see mapping below
      "Direction": "...", "Stations": "...",
      "FreePublicBus": "...", "FreeMRTShuttle": "...", "MRTShuttleDirection": "..."
    } ],
    "Message": [ { "Content": "...", "CreatedDate": "..." } ]
  }
}
```

**Per-line status** derives from `Status` + `AffectedSegments[].Line`.

**`Message[]` is preserved, not discarded:** it is parsed into the data
model, kept in the service cache alongside the line statuses, and logged to
the serial console for diagnostics (see §5). It is **not rendered** in v1 —
there is no space in the row widget for prose — but keeping it in the model
means a future advisory display is a widget-only change.

## 2. API endpoint

```
GET https://datamall2.mytransport.sg/ltaodataservice/TrainServiceAlerts
accept: application/json
```

Same host as the bus service (`LTA_BASE_URL`), so the URL is built from the
existing constant. Response size is small (single object; a few hundred
bytes normal, low KB during disruptions or active advisories).

## 3. Authentication

`AccountKey: <LTA_ACCOUNT_KEY>` header — identical to the bus service, no
new secret. Same rate-limit budget; one request per refresh is negligible
next to the four per-minute BusArrival calls.

## 4. Refresh interval

Keep the existing `MRT_REFRESH_INTERVAL_MS = 60000` schedule slot (mirrors
`config.yaml` `mrt_seconds: 60`) — the slot has been ticking since Sprint 7,
so no scheduler changes are needed. The upstream feed updates ad-hoc (when
incidents change), so 60s polling is comfortably fresh for a disruption
notice; the fetch aligns with the minute-gated render, meaning new status
appears at most ~60s after LTA publishes it.

## 5. Data model, failure handling, and diagnostics

### Line-code mapping — configuration-driven, one row per API code

The mapping lives in **configuration, not C++ logic**. `config.yaml` gains
an `mrt_lines` section — one entry per API line code, in display order:

```yaml
# Right panel MRT/LRT rows, in display order. One entry per LTA
# TrainServiceAlerts line code; add a line (e.g. BPL) by adding an entry -
# no implementation change needed.
mrt_lines:
  - code: "SWL"
    display: "SK LRT (W)"
  - code: "SEL"
    display: "SK LRT (E)"
  - code: "PWL"
    display: "PG LRT (W)"
  - code: "PEL"
    display: "PG LRT (E)"
  - code: "NEL"
    display: "NEL"
  - code: "NSL"
    display: "NSL"
  - code: "CCL"
    display: "CCL"
  - code: "TEL"
    display: "TEL"
  - code: "DTL"
    display: "DTL"
  - code: "EWL"
    display: "EWL"
```

**The four LRT loops are separate rows with independent status** — SWL, SEL,
PWL, PEL are never merged. A disruption on the Sengkang West loop (exactly
the situation in the live advisory captured during the probe) marks only
"SK LRT (W)" as disrupted while "SK LRT (E)" stays normal.

Because the ESP32 cannot parse YAML at runtime, a small generator script
(`tools/gen_mrt_config.py`) emits a checked-in header
(`firmware/include/mrt_config_gen.h`) containing the ordered
`{apiCode, display}` table from `config.yaml`. Adding BPL (or CGL/CEL)
later is a YAML edit plus regeneration — `mrt_service.cpp` contains no line
codes at all. The Python provider reads the same YAML section directly, so
both implementations share one source of truth. (This replaces today's
hand-mirroring convention and is the pattern the bus stop table can migrate
to later.)

API codes in `AffectedSegments` that have no config entry are logged and
ignored — never a fetch failure.

### Model and cache

```
struct MrtStatus {
  MrtLine lines[<config count>];   // {display, operational} in config order
  char messages[2][200];           // Message[].Content, truncated; "" if unused
  uint8_t messageCount;
};
```

- Mirrors the weather service: build into a scratch `MrtStatus`, copy into
  the module cache only on fully successful parse. No double-buffering
  needed (small, fixed-size, single-threaded fetch→copy→render sequence).
- ArduinoJson filter keeps `Status`, `AffectedSegments[].Line`, and
  `Message[].Content` (+ `CreatedDate` for the log line).

### Failure handling

- **Success:** cache updated, status **Live**.
- **Fetch/parse failure with cache:** last successful `MrtStatus` (lines
  *and* messages) returned with status **Cached** — stale disruption info
  beats silently reverting to "all normal".
- **Failure before any success (or no account key):** mock lines (all
  operational, generated from the same config table) with status **Mock** —
  the widget keeps its "Mock Data" tag.
- WiFi-down fast-fail before any HTTP attempt (same guard as bus/weather).
- The widget's `bool mockData` parameter generalizes to
  `MrtDataStatus { Live, Cached, Mock }`; `main.cpp`'s MRT schedule slot
  replaces its no-op with the fetch, storing results the same way
  `gWeather`/`gWeatherUsingCache` work.

### Diagnostics (`Message[]` logging)

On each successful fetch, advisories are compared against the cached ones
and logged **only when they change** (new, updated, or cleared) — at a 60s
poll cadence, logging every cycle would drown the serial console:

```
[mrt] advisory (2026-07-09 20:00:20): 23:30-DTL-Planned Service Adjustments. From 10 Jul...
[mrt] advisories cleared
```

## 6. Widget layout

Going from 8 merged rows to **10 independent rows** (4 LRT loops + 6 MRT
lines) needs vertical room in the right panel; everything else is minimal:

- `MRT_ROW_HEIGHT` 27 → **21px**: 10 × 21 = 210px vs today's 8 × 27 =
  216px, so the weather block actually gains ~6px and no other section
  moves meaningfully. A 21px row still fits the 16px check-circle mark and
  the 13px-tall FreeSansBold9 line code with centering to spare. Mirrored
  in `renderer/layout.py`.
- Row count derives from the generated config table (removing `layout.cpp`'s
  hardcoded `kMrtLineCount = 8`); the vertical budget supports up to ~11
  rows before the weather block is squeezed, which is the practical cap for
  adding BPL later.
- Row content unchanged: mark + display name left ("SK LRT (W)" in
  FreeSansBold9 fits the ~120px name column), right-aligned "Service
  Normal"/"Disrupted" (77px, fits). Disrupted rows suppress the check mark
  as today; a dedicated "cross" mark stays with the bitmap-icon sprint.
- Header tag becomes status-driven, right-aligned as today: **Live** → no
  tag, **Cached** → "Cached" (62px), **Mock** → "Mock Data" (86px).
- `MOCK_LINES` (firmware + Python) regenerates to the 10 config-ordered
  display names, all operational.
- Python `renderer/widgets/mrt.py` gets the same status parameter/tag for
  parity.

## 7. Partial refresh strategy

**No changes.** Sprint 7's pipeline already redraws the full canvas from
per-source state every minute and pushes one full-window partial refresh
(full flash every `DISPLAY_FULL_REFRESH_EVERY`th render). MRT status is
just more state feeding that same render — a disruption appearing/clearing
changes pixels inside the existing right-panel rows and rides the next
minute's partial. No new update windows, no cadence changes.

## 8. Testing plan

1. **Live probe (pre-implementation sanity, already done):** `curl` the
   endpoint with the project key — normal-status shape confirmed.
2. **Python parity tests (first real tests in the repo):**
   `tests/test_mrt_provider.py` with fixture JSON, including **one
   independent test per LRT loop** — for each of SWL, SEL, PWL, PEL: a
   fixture where only that code appears in `AffectedSegments` must mark
   only its own row disrupted and leave the sibling loop (and all other
   rows) normal. Plus: all-normal status; multi-segment disruption (one
   MRT line + one LRT loop simultaneously); unknown line code (ignored +
   logged, fetch still succeeds); `Message[]` preserved into the model and
   surfaced through the cache on a subsequent failed fetch; malformed
   payload → cached/mock fallback; config-driven mapping (adding a BPL
   entry to a test config yields an 11th row with no code change).
3. **Generator test:** `tools/gen_mrt_config.py` output for the checked-in
   `config.yaml` matches the committed `mrt_config_gen.h` (guards against
   the two drifting).
4. **On-device fixture test (disrupted state):** the real feed will almost
   certainly report "all normal" during development, so point
   `LTA_BASE_URL` at a local HTTPS mock server (self-signed cert accepted —
   the client is `setInsecure()`) and step through fixtures on the panel:
   each of the four loop-only disruptions rendered one at a time (verify
   exactly one LRT row flips per fixture), one MRT-line disruption, and an
   advisory-bearing normal response (verify serial advisory log + no visual
   change). Test-build config change only, restored before commit — same
   scaffold discipline as the Sprint 7 SNTP verification.
5. **On-device live verification:** flash the real build; serial-verify the
   MRT fetch and advisory logs alongside the existing cadence (extend the
   render log line with MRT status), confirm all 10 rows render with the
   "Mock Data" tag gone, and confirm bus/weather behavior is unchanged in
   the logs. The currently-live Sengkang West advisory should appear in the
   serial log on the first fetch.
6. **Failure-path verification:** boot without the account key (tag shows
   "Mock Data"), and kill connectivity mid-run per the Sprint 7 offline
   playbook (tag shows "Cached", last statuses and messages retained).
7. **Regression:** `pio run` clean; one full multi-minute serial session
   matching Sprint 7's verified cadence; visual check that the 21px rows
   and the weather block sit correctly.

## Out of scope

- Bitmap icon migration (separate approved plan, next sprint).
- Rendering `Message[]` advisories on the panel (model/cache/logging only).
- Disruption "cross" mark, per-segment detail, shuttle-bus info.
- Migrating the bus stop table to the config generator (noted as the
  follow-on use of the same pattern).
