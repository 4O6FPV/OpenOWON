# The settings record without shelves: an explicit, tool-managed map

*Status: implemented on branch `feature/settings-record-map`; it replaces
draft PR #87 (issue #74). Tracking issue: #97. The map is empty on this
branch (the record is 56 bytes until the first feature allocates a field);
draft alarm PR #90 will be rebased onto it as the first consumer.*

This document records why the per-function "shelves" were dropped from the
settings record and replaced with **explicit bits and fields in shared
storage**, managed from one human-readable map. It records the reasoning,
the byte layout, the helper tooling, and the compatibility rules.

## 1. Why the shelves are being dropped

The shelves were `app_t.pset[MEAS_NFUNC][PANEL_NSLOT]`: signed 16-bit
slots. They came in with the panel framework (commit `4264dd0`,
2026-12-24) so a generic menu row (`PANEL_CHOICE` / `PANEL_NUM`) could
keep its value in the function's own array and cost only a table row, not
code. They were persisted to the record in commit `5b84b84` (2026-12-27)
at eight per function: 11 × 8 × 2 = 176 bytes, the 232-byte 0.2.6-rc1
layout at bytes 56..231. PR #87 proposed halving them to four per function
(88 bytes). **No shipped row ever used a shelf**; all 176 bytes on main
were reserved and empty.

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
  payload in a 256-byte slot. On main, shelves spend 176 bytes (73% of the
  payload) up front for roughly a dozen planned settings (issues 58–72).

Dropping the shelves turns that reservation into **175 shared bytes**
(after the 56 preference bytes) that future features allocate only when
they exist. Booleans become bits; per-function features pay only for the
functions that offer them; numeric fields are stored only where needed.
The new format stops at byte 230 (a 231-byte record): 0.2.6-rc1 reads any
record of 232 bytes or more as its old shelf layout, so the last 9 bytes of
the 240-byte payload cannot be used without breaking that downgrade.

## 2. Record layout

Preferences stay byte-for-byte unchanged at 0..55. The shelves are gone:
`app_t.pset` and `PANEL_NSLOT` no longer exist. On this branch the map
is empty, so `settings_pack` writes **56 bytes** and leaves **175 bytes**
of the new-format space free (of the 240-byte slot payload, 231 bytes are
the new-format ceiling; the top 9 bytes are deliberately unused so 0.2.6-rc1
never reads the record as shelves). The alarm is the planned first consumer
of the explicit map, using the compact encoding below.

| Bytes | Size | Element |
|---|---:|---|
| 0–55 | 56 | Existing preferences (unchanged) |
| 56–73 | 18 | Alarm: 9 × 16-bit threshold (3 significant digits + exponent) |
| 74–75 | 2 | Alarm state bits: armed (9) + sign (3) + power-up (1) + 3 spare |
| 76–230 | **155** | Free for future features, allocated explicitly through the map |

With the alarm allocated as above the written record would be **76 bytes**
(was 194 on the alarm branch), still in a 256-byte store slot. Free
new-format payload: **155 bytes** (the alarm branch had 37 below the
231-byte ceiling). On this branch, before any map row exists, the record is
56 bytes with 175 bytes free.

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

A single map file, `lib/app/settings_record.map`, lists every shared
field: one pipe-separated row per allocation, with a commented column
header. Comments are allowed anywhere. Positions (`at`) are `byte.bit`
from the start of the record, and are explicit so inserting a row cannot
silently shift the others. The columns are:

`name | type | bits | count | align | at | default | scope | description`

- `type` is `bool` (1 bit), `u8`/`i8`, `u16`/`i16` or `u32`/`i32`;
  `bits` is the width of one element and must match the type.
- `count` is the number of elements (stride equals bits); a plain field has
  1. A `function` field must have `--count 11` (one per `MEAS_NFUNC`
  function; the checker verifies it), and a `screen` field must give an
  explicit count (9 for the alarm's screens). `--count` is required for
  both scopes.
- `align` is `bit`, `byte`, `word` or `dword`.
- `scope` is `meter`, `function` (rows index by `a->fn`) or `screen`.
- `description` says why the field exists: one line, no `|`.

The map as it stands, rendered by `--render` (`--check` verifies this
table, the generated header and the map agree):

<!-- record-map:begin -->
| Field | Type | Bits | Count | Align | At | Default | Scope | Description |
| --- | --- | ---: | ---: | --- | ---: | ---: | --- | --- |
| *preferences* (legacy) | raw | 448 | 1 | byte | 0.0 | - | meter | bytes 0..55: unchanged legacy preferences (settings.c) |
| *no shared fields yet* | | | | | | | | |
<!-- record-map:end -->

Bytes 0..55 are the legacy preferences and never move; allocation starts at
byte 56 and appends after the highest field already in the map (it never
fills an alignment gap, so `SETTINGS_FULL_LEN` grows monotonically and
length-gated defaults stay right). The old 232-byte shelf card is skipped
by length, so the checker caps `SETTINGS_FULL_LEN` at 231 and refuses any
field that would reach byte 231 (a 232-byte or longer record).

### 3.2 Offline allocator and checker

A small Python script (`scripts/record-map.py`, stdlib only) manages the
map; none of it runs on the meter:

- `--check` — verify no overlapping bits, no overflow past byte 230 (record
  231), alignment and default rules, and that the generated header and this
  document's table are in sync (a missing document is an error). It runs in
  `make check` through `make record-map`.
- `--add NAME --type TYPE [--count N] [--align A] [--default D] [--scope S]
  --desc "..."` — allocate the next aligned position after the record's
  current end (booleans default to `bit` alignment, numerics to `byte`),
  append the row, and update both the generated header and this table.
  `--count` is required for `function` and `screen` scope; the
  description is required, trimmed, and must be one line without `|`. The
  map, header and document are only written after every check succeeds.
  Example:

  ```sh
  python3 scripts/record-map.py --add alarm_th --type u16 --count 9 \
      --align byte --scope screen --desc "alarm threshold, 16-bit decimal float"
  ```

- `--emit` / `--render` — regenerate the C header and the rendered table
  in this document from the map.

No firmware flash cost: generated offsets/masks are compile-time constants
that fold into immediates. The build depends only on the committed header,
so normal builds need no Python beyond what the repo already uses.

### 3.3 On-device accessors and data-driven rows

The generated `lib/app/settings_record_map.h` contains the compile-time
constants (`SETTINGS_EXTRA_BYTES`, `SETTINGS_FULL_LEN`, per-field
`REC_<NAME>_BIT/BITS/STRIDE/COUNT/FLAGS/DEFAULT`) and inline helpers:

```c
static inline uint32_t settings_bits_get(const uint8_t *b, uint16_t bit, uint8_t n);
static inline void     settings_bits_set(uint8_t *b, uint16_t bit, uint8_t n, uint32_t v);
static inline bool     settings_bit_get(const uint8_t *b, uint16_t bit);
static inline void     settings_bit_set(uint8_t *b, uint16_t bit, bool on);
static inline uint32_t settings_field_get(const uint8_t *b, const settings_field_t *f, uint8_t idx);
static inline void     settings_field_set(uint8_t *b, const settings_field_t *f, uint8_t idx, uint32_t v);
static inline int32_t  settings_field_get_signed(const uint8_t *b, const settings_field_t *f, uint8_t idx);
```

The shared bytes live in `app_t.extra` in RAM (sized by
`SETTINGS_EXTRA_BYTES`, with a 4-byte minimum always so the array is valid
C and tests can exercise the accessors) and are copied to and from record
bytes 56.. by `settings_pack` / `settings_apply` through
`settings_extra_pack` / `settings_extra_apply`. `settings_defaults`
zeroes the whole RAM array and then copies the map's `default` column. A
short record copies only the shared bytes it contains and leaves the rest
alone; the old 232-byte card is skipped entirely. The shared bytes are
copied raw: no generic validation runs on load, so each feature validates a
value when it uses it (the panel's `PANEL_NUM` rows clamp to
`min`..`max`). With constant offsets, LTO folds the accessors into a shift
and a load/store: near-zero flash cost.

The old automatic behaviour of `pset[fn][slot]` for panel rows is kept by
**descriptors** rather than a shelf array: `PANEL_CHOICE` and `PANEL_NUM`
rows name a descriptor in `settings_fields[]` (generated from the map) with
`field` and `elem`, and one generic get/set helper reads/writes it. A
`function`-scoped field is indexed by `a->fn`; other fields use the row's
element index. A new row is still data — no switch in four places — and
costs only descriptor bytes in flash, not 2 bytes per function in the
record.

## 4. Compatibility and migration

The existing length-based rules still apply; no version bump. **Every
install clears the settings record, the log and the saved readings**
([bootloader.md](bootloader.md), "What an update erases"); the rules below
describe what the code does with a card from another version, if one is
still there. The calibration is never touched.

- **Old 232-byte card (0.2.6-rc1, eight shelves):** bytes 56..231 are old
  shelf data and are zero on every field build. The new reader skips the
  shared region for a 232-byte record (`settings_extra_apply` rejects
  `SETTINGS_OLD_SHELF_LEN`) and leaves the shared fields at their defaults;
  preferences 0..55 still load unchanged. The map checker caps
  `SETTINGS_FULL_LEN` at 231, and a `_Static_assert` guards it, because
  0.2.6-rc1 reads any record of 232 bytes or more as its old shelf layout.
- **Downgrade to 0.2.6-rc1, if the card is still there:** the new card is at
  most 231 bytes, so the old shelf read (gated on `len >= 232`) does not
  trigger and the 56 preference bytes still load; any map fields are lost.
  Older pre-shelf 128-byte cards are handled by the existing boot path (old
  layout read first).
- **Downgrade to a pre-shelf 128-byte firmware, if the card is still
  there:** while the record is the current 56 bytes it still fits the old
  128-byte slot (256-byte boundaries are 128-byte boundaries, and 56 bytes
  is within its 112-byte payload), so the old scan finds it and can read
  the preferences. Once the map grows the record past 112 bytes the old
  scan rejects the payload and the old firmware starts from defaults.
- **New fields append by length:** each generation sets
  `SETTINGS_FULL_LEN`; `settings_apply` copies only the shared bytes a
  shorter record contains and leaves newer fields at their defaults. The
  shared bytes are copied raw, with each feature validating its own values
  when it uses them.
- **The 512-byte store slot remains the ceiling** (496-byte payload) if
  the record ever outgrows 240; that migration is unchanged and avoided
  for now because a 512-byte scan cannot see 256-byte records.
- **Current alarm branch (194-byte layout, PR #90):** never shipped; it
  will be rebased and repacked into the new map rather than migrated.

## 5. Savings and future room

| Item | Current (alarm branch) | With the map |
|---|---:|---:|
| Preferences | 56 B | 56 B |
| Per-function shelves | 88 B reserved, 0 used | **0 B — removed** |
| Alarm thresholds | 36 B (9 × u32) | **18 B** (9 × u16 decimal) |
| Alarm steps | 9 B | **0 B** (RAM only) |
| Alarm state bits | 5 B | **2 B** |
| **Total written** | **194 B** | **76 B** |
| **Free of 231-byte ceiling** | **37 B** | **155 B** |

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

1. ~~**This branch (`feature/settings-record-map`, off `main`)** replaces
   PR #87.~~ **Done here:** the shelf array (`pset`, `PANEL_NSLOT`) is
   removed; the map, allocator/checker, generated header, accessors and
   descriptor path for panel rows are in place; tests and docs updated.
2. **PR #87** stays draft until this lands, then is closed as superseded.
3. **PR #90 (alarm)** stays draft, is rebased onto the new record, and its
   record fields are added through `scripts/record-map.py --add` with the
   compact layout (thresholds u16, steps RAM, state bits 2 bytes).
4. **Issue #74** ("Settings record storage approaching capacity") is the
   parent problem; this work closes the record-space concern and leaves
   175 free shared bytes on this branch (155 once the alarm allocates its
   20; the 231-byte ceiling reserves 9 bytes of the slot for 0.2.6-rc1
   compatibility).

## 7. Decisions and remaining open questions

Settled in this branch:

- **Map format:** a pipe-separated, commented table with explicit
  `byte.bit` positions; the allocator owns positions, the header and this
  table. Stdlib-only.
- **Panel rows:** `PANEL_CHOICE` and `PANEL_NUM` are kept and repointed
  to generated map descriptors instead of deleted.
- **Defaults:** the map's `default` column is initialised into
  `app_t.extra` by `settings_defaults`; a missing/short record leaves
  those defaults alone.

Still open for future features:

- Scope granularity for each feature (meter / function / screen).
- 3 vs 4 significant digits for alarm thresholds.
- How much validation each feature does when a corrupt record value is
  used (the shared bytes load raw; the panel numeric rows clamp to
  min..max).
