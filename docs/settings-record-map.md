# The settings record without shelves: an explicit, tool-managed map

*Status: proposed, in progress. Replaces the four-shelf approach in draft
PR #87 (issue #74), and draft alarm PR #90 will be rebased onto it. Tracking
issue: #97.*

This document records the plan to **drop the per-function "shelves"** from
the settings record and replace them with **explicit bits and fields in
shared storage**, managed from one human-readable map. It records the
reasoning, the proposed byte layout, the helper tooling, and the
compatibility rules.

## 1. Why the shelves are being dropped

The shelves are `app_t.pset[MEAS_NFUNC][PANEL_NSLOT]`: signed 16-bit
slots, four per function, stored in the settings record at bytes 56..143
(11 × 4 × 2 = 88 bytes).

They came in with the panel framework (commit `4264dd0`, 2026-12-24) so a
generic menu row (`PANEL_CHOICE` / `PANEL_NUM`) could keep its value in
the function's own array and cost only a table row, not code. They were
persisted to the record in commit `5b84b84` (2026-12-27) at eight per
function (176 bytes, the 232-byte 0.2.6-rc1 layout). PR #87 halved them to
four per function to free shared space. **No shipped row has ever used a
shelf**; all 88 bytes are reserved and empty.

The shelf model over-allocates and fits awkwardly:

- **Fixed cost per function.** Every function reserves four 2-byte slots
  even if a feature never applies to it. A meter-wide yes/no option cannot
  use a shelf without paying 2 bytes *per function* (22 bytes for 11
  functions), where a bit would do.
- **Fixed granularity.** A shelf is always a plain signed 16-bit number.
  The threshold alarm is per **screen** (9 screens), not per function (11
  functions): ohms shares two functions, and frequency has two screens
  (rate and period). Storing the alarm in shelves needs aliasing and
  special cases.
- **Reserved forever.** The record is the scarce resource: 240 bytes of
  payload in a 256-byte slot. Shelves spend 88 bytes (37% of the payload)
  up front for roughly a dozen planned settings (issues 58–72).

Dropping the shelves turns that reservation into **184 shared bytes**
(after the 56 preference bytes) that future features allocate only when
they exist. Booleans become bits; per-function features pay only for the
functions that offer them; numeric fields are stored only where needed.

## 2. Proposed record layout

Preferences stay byte-for-byte unchanged at 0..55. The shelves disappear.
The alarm is the first consumer of the explicit map, using the compact
encoding below.

| Bytes | Size | Element |
|---|---:|---|
| 0–55 | 56 | Existing preferences (unchanged) |
| 56–73 | 18 | Alarm: 9 × 16-bit threshold (3 significant digits + exponent) |
| 74–75 | 2 | Alarm state bits: armed (9) + sign (3) + power-up (1) + 3 spare |
| 76–239 | **164** | Free for future features, allocated explicitly through the map |

Written record: **76 bytes** (was 194 with the current alarm, or 144 with
the four-shelf interim), still in a 256-byte store slot with a 240-byte
payload. Free payload: **164 bytes** (was 46).

### 2.1 Thresholds: 16-bit decimal float

A threshold is a count in the screen's base unit (1 mV on DC volts, 1 µA
on DC current, 1 Ω on ohms, 1 nF on capacitance, 1 Hz on frequency, 1 µs
on period, 0.1 °C on temperature). Ceilings run up to 100,000,000 counts,
so a plain 16-bit integer cannot hold the full range — and a fixed
fraction of each screen's ceiling gives unusable resolution at the bottom
of a decade-spanning range (50 MΩ / 65,535 ≈ 763 Ω on ohms).

Use **3 significant digits plus a decimal exponent**, 14 bits per screen
in a 16-bit field:

- 10-bit mantissa (0–999; mantissa 0 = no threshold / off)
- 4-bit exponent (0–9)
- value = mantissa × 10^exponent counts
- relative resolution roughly 0.05–0.5% (one part in ~1000)

Example: 49,000,123 counts stores as 490 × 10⁵ = 49,000,000 counts — a
0.00025% difference. That precision is well beyond what an alarm threshold
needs and beyond meter accuracy at the top of a range. If 4 significant
digits is ever wanted, 18 bits per screen fits 9 × 18 = 162 bits = 21
bytes (still saving 15 bytes over today's 36).

### 2.2 Steps and state bits

- **Steps are RAM only.** The selected decade step per screen is a UI
  convenience; the threshold is stored separately. Dropping the 9 step
  bytes saves **9 bytes**; a screen's step resets to its default on power
  cycle (SCPI `alarm_step` readback resets too).
- **State bits pack into 2 bytes** (saves 3 from the current 5 bytes):
  - armed: 9 bits (one per screen)
  - sign: 3 bits — only DC volts, DC current and temperature read
    negative (one bit each, not one per screen)
  - power-up: 1 bit (armed state at launch)
  - spare: 3 bits for future alarm/screen flags
  - Total: 13 bits in a 16-bit word.
- Threshold 14 bits + armed 1 bit inside the same 16-bit field would also
  let all alarm state live inside shelves if shelves were ever kept; once
  shelves are dropped everything lives in the shared map at 56..75.

Alarm record cost goes from **50 bytes to 20 bytes** (a 60% cut).

## 3. The record map and helper tooling

The goal is for the byte layout to be **one human-readable, commented map**
that both people and agents can edit safely, without hand-maintaining
scattered offsets or silently overlapping bit positions.

### 3.1 One source of truth

A single map file (working name `lib/app/settings_record.map`) lists every
field, one line/row per allocation:

| Field | Type | Bits | Align | Default | Scope | Description |
|---|---|---:|---:|---:|---|---|
| `fn` … `db_ref` | legacy prefs | 448 | — | — | meter | bytes 0–55, untouched |
| `alarm_th[9]` | `u16` decimal float | 9 × 16 = 144 | byte | 0 | screen | 3 sig digits + exponent |
| `alarm_armed` | bitfield | 9 | — | 0 | screen | one armed bit per screen |
| `alarm_sign` | bitfield | 3 | — | 0 | meter | DCV, DCI, TEMP |
| `alarm_powerup` | bit | 1 | — | 0 | meter | armed at power-up |
| … | | | | | | |

The map is the only place a position is chosen. Comments hold the
description; the allocation tool fills in offsets/masks.

### 3.2 Offline allocator and checker

A small Python script (`scripts/record-map.py`, stdlib only) manages the
map; none of it runs on the meter:

- `--check` — verify no overlapping bits, no overflow past 240 bytes,
  alignment rules respected, generated header in sync, and old layouts not
  colliding (e.g. length 232). Intended for CI and `make check`.
- `--add NAME --bits N --align B --default D --scope ... --desc ...` —
  allocate the next free position (bit-packed booleans; byte/word-aligned
  numerics) and update the map.
- `--emit` / `--render` — regenerate the C header and the rendered table
  in this document from the map.

No firmware flash cost: generated offsets/masks are compile-time constants
that fold into immediates. The build depends only on the committed header,
so normal builds need no Python beyond what the repo already uses.

### 3.3 On-device accessors and data-driven rows

A tiny inline helper layer (in the generated header or a small C file)
provides:

```c
static inline bool rec_get_bit(const uint8_t *b, int bit);
static inline void rec_set_bit(uint8_t *b, int bit, bool on);
/* and byte/u16/u32 field accessors with masks */
```

With constant offsets, LTO folds these to a shift and a load/store: near-zero
flash cost.

The old automatic behaviour of `pset[fn][slot]` for panel rows is kept by
**descriptors** rather than a shelf array: each setting row names a small
descriptor `{bit_offset, width, min, max, default}` (or a field in the
existing settings table), and one generic get/set helper reads/writes it.
A new per-function or per-screen setting is again one data row — no switch
in four places — but the row costs only its descriptor bytes in flash, not
a 2-byte record slot per function.

## 4. Compatibility and migration

The existing length-based rules still apply; no version bump:

- **Old 232-byte card (0.2.6-rc1, eight shelves):** bytes 56..231 are old
  shelf data and are zero on every field build. The new reader skips it by
  length (`len != 232`) and applies defaults for new fields; preferences
  0..55 still load unchanged.
- **Downgrade to 0.2.6-rc1:** the new card is shorter than 232 bytes, so
  the old shelf read (gated on `len >= 232`) does not trigger. The 56
  shared preference bytes still load, so preferences survive going back
  one version. Older pre-shelf 128-byte cards are handled by the existing
  boot path (old layout read first).
- **New fields append by length:** each generation sets
  `SETTINGS_FULL_LEN`; a shorter card leaves newer fields at their
  defaults. Fields should have zero defaults so an absent/old byte is
  unambiguous; validation on load rejects corrupt values.
- **The 512-byte store slot remains the ceiling** (496-byte payload) if
  the record ever outgrows 240; that migration is unchanged and avoided
  for now because a 512-byte scan cannot see 256-byte records.
- **Current alarm branch (194-byte layout, PR #90):** never shipped; it
  will be rebased and repacked into the new map rather than migrated.

## 5. Savings and future room

| Item | Current (alarm branch) | Proposed |
|---|---:|---:|
| Preferences | 56 B | 56 B |
| Per-function shelves | 88 B reserved, 0 used | **0 B — removed** |
| Alarm thresholds | 36 B (9 × u32) | **18 B** (9 × u16 decimal) |
| Alarm steps | 9 B | **0 B** (RAM only) |
| Alarm state bits | 5 B | **2 B** |
| **Total written** | **194 B** | **76 B** |
| **Free of 240-byte payload** | **46 B** | **164 B** |

For scale, the planned per-function features want about 12 settings;
shelves would reserve 88 B for them. With explicit allocation:

- A meter-wide boolean (e.g. a different tone for a negative reading) is
  **1 bit**; if made per-function it is 11 bits (~2 bytes), not 22 bytes of
  shelves.
- A per-function switch plus tolerance pays bits for the switch and only
  the tolerance width where the feature exists.
- Numeric fields (binning target/tolerance, custom scaling) still cost
  their width, but only for the screens/functions that actually offer them.

The exact scope of each future feature (meter / function / screen) is an
open decision; the map makes the choice visible in one place.

## 6. Work plan and PR sequence

1. **This branch (`feature/settings-record-map`, off `main`)** replaces
   PR #87: remove the shelf array (`pset`, `PANEL_NSLOT`), add the map
   file, allocator/checker, generated header, accessors, and descriptor
   path for panel rows; update tests and the user/developer docs.
2. **PR #87** stays draft and is superseded/closed once this lands.
3. **PR #90 (alarm)** stays draft, is rebased onto the new record, and its
   record fields move into the map with the compact layout (thresholds
   u16, steps RAM, state bits 2 bytes).
4. **Issue #74** ("Settings record storage approaching capacity") is the
   parent problem; this work closes the record-space concern and leaves
   164 free shared bytes.

## 7. Open questions

- Exact storage map format and whether the allocator emits the header,
  this document's table, or both; keep it stdlib-only.
- Whether to remove the unused `PANEL_CHOICE` / `PANEL_NUM` shelf row
  kinds outright or repoint them to map field descriptors.
- Scope granularity for each future feature; 3 vs 4 significant digits for
  alarm thresholds.
- How much validation the generic descriptor path does on loaded values.
