# The settings record, in plain terms

*What the meter remembers, where it keeps it, and how new settings fit.*

This is the explanation for someone who knows the meter's screens but not
the code. It answers three questions:

1. What is a "settings record"?
2. What changed from the old 56-byte card?
3. What does that mean for the dozen new features on the list?

## 1. What a settings record is

The meter has three kinds of memory, and they live in three different
places in the chip's flash:

| What it remembers | Where | Size |
| --- | --- | --- |
| Your settings: the function you were on, the backlight, the theme, the beep | the **settings record** | one blob, 56 bytes today (plus any shared fields a feature allocates) |
| Your recorded readings (the data log) | its own pages | 10,668 points |
| The factory calibration (the accuracy) | a page we never touch | 1,392 bytes |

The **settings record** is the meter's memory of *your* preferences. Think
of it as a small note card. It holds one value per thing you can change:
the function you were measuring, the range you were on, how bright the
backlight is, which theme, how fast the meter reads, how it beeps, how
often it records, and so on.

Two things about it matter more than they look:

**It is written whole, every time.** The meter does not reach in and change
one byte. When you change something, it writes out a **complete new copy**
of the note card, and the newest copy is the one that counts. The old
copies stay where they are until the flash page they are on is full, and
then that page is erased and reused. This is how a power cut in the middle
of a save cannot leave you with half a note card: a copy that was not
finished carries a checksum that does not match, so it is thrown away and
the previous complete copy is used instead.

**It is not the calibration.** The calibration lives at a different address
(0x0803F800) and this firmware never writes there. That is deliberate and
absolute: overwriting the calibration would cost the meter its accuracy and
cannot be undone. So a settings problem can cost you your preferences; it
can never cost you your accuracy.

### Where it sits

```
0x08002800 +-------------------+
            |  the firmware    |   <- this is what "flash size" means
0x08030000 +-------------------+
            |  your recorded   |
            |  data            |
0x0803B800 +-------------------+
            |  YOUR SETTINGS   |   <- the note card lives here
0x0803C800 +-------------------+
            |  saved readings  |
0x0803D800 +-------------------+
            |  stock's records |   <- NEVER written. The factory
            |  and the factory |      calibration is at 0x0803F800,
0x08040000 +-------------------+      at the very top of this block.
```

The settings area is **4 KB of flash that was reserved from the start** -
two 2 KB pages. Nothing about the record growing has used up any of it;
the pages were already there, empty, waiting. The record is data the meter
writes at runtime; the flash *size* that the project's budget watches is
the firmware in the top block, and that is a different thing entirely.

## 2. What was different before

### The old record: 56 bytes, one value for the whole meter

Before this work, the note card was **56 bytes**, and it held one value for
each setting - **one value for the entire meter**, no matter which screen
you were on.

Concretely, from the old card:

| Byte | What it held |
| --- | --- |
| 0 | which function you were on |
| 1-11 | the range for each of the 11 functions |
| 12 | auto-ranging on or off |
| 13 | frequency shown as period or as Hz |
| 14 | which dB reference impedance |
| 15-16 | the continuity beep threshold, in ohms |
| 17 | the beeper on or off |
| 18 | the backlight brightness, % |
| 19 | the theme |
| 20 | the reading speed |
| 21 | C / F / K |
| 22-55 | the rest: dim timeout, baud rate, graph span, recording interval and mode, diode beep threshold, bar graph, beep pitch / volume / style / attack / release / glide, key click length, PT100 lead resistance, cold-junction offset, what to do when the recording fills, the SCPI terminal mode, the beep pattern, the battery gauge, Wi-Fi, the click volume, the F5 shortcut, fixed-width digits, auto power-off, power off on an empty cell, the serial number shown, HI-RES, and the dB reference |

So the old card had **one** backlight setting, **one** beep pitch, **one**
continuity threshold, **one** dB reference - for all eleven functions at
once.

There was exactly one exception: **the range was already per-function**
(bytes 1-11, one per function). So "volts is on the 20 V range, amps is on
the 500 mA range" already worked.

### The 232-byte shelf card: leftovers now removed

A later layout grew the card to **232 bytes**: the same 56 preferences plus
**176 bytes of per-function shelves** (11 functions x 8 shelves x 2
bytes). A shelf was a slot where a function's own page could keep one
signed 16-bit number.

No shipped screen ever used a shelf: all 176 bytes were reserved and
empty. Reserving 176 of the 240 payload bytes (73%) up front for a handful
of planned features is too wasteful. The shelves are therefore **gone**
(issue #97): `app_t.pset` and `PANEL_NSLOT` no longer exist.

### The new record: preferences plus an explicit map

The card still starts with the **same 56 preference bytes at 0..55** - byte
for byte unchanged, never renumbered. After them is **shared storage** that
features allocate from one table, `lib/app/settings_record.map`. Today that
table is empty, so the record written is **56 bytes** and **175 bytes** are
free for future features. The new format stops at 231 bytes: 0.2.6-rc1
reads any record of 232 bytes or more as its old shelf layout, so 9 of the
240 slot bytes stay unused on purpose.

| Part | Bytes | What |
| --- | --- | --- |
| The old preferences | 0-55 | **byte for byte unchanged** - the same 56 values in the same places |
| Shared fields | 56-230 | allocated explicitly in `settings_record.map`; none today, 175 bytes free |

The map is the note card's table of contents. A feature that needs to
remember something asks the map tool (`scripts/record-map.py --add`) for
the bits or bytes it needs; the tool appends the next aligned place, checks
nothing overlaps or reaches byte 231, and updates the generated C header
(`lib/app/settings_record_map.h`). A yes/no option costs **1 bit**, not 22
bytes of per-function shelves; a per-function option costs only the
functions it exists for; a number costs its width, only where needed.

The alarm is the first planned consumer: 9 thresholds x 16 bits (3
significant digits + decimal exponent, 18 bytes), 2 bytes of state bits,
and its steps kept in RAM only (0 bytes) - **20 bytes** instead of 160
bytes of shelves plus 50 bytes of alarm fields. That leaves 155 of the
231-byte new-format space free. (It is not on this branch yet; the alarm
PR adds those rows with the same tool.)

### What a shared field looks like

A row in the map is one line: name, type (`bool`, `u8`, `i8`, `u16`,
`i16`, `u32`, `i32`), width in bits, element count, alignment, position,
default, scope (`meter`, `function` or `screen`), and a description. For
example, if the alarm were allocated on this branch:

```
alarm_th       | u16  | 16 |  9 | byte | 56.0    |     0 | screen   | nine thresholds, 16-bit decimal float
alarm_armed    | bool |  1 |  9 | bit  | 74.0    |     0 | screen   | one armed bit per screen
alarm_sign     | bool |  1 |  3 | bit  | 75.1    |     0 | meter    | negative allowed: DCV, DCI, TEMP
alarm_powerup  | bool |  1 |  1 | bit  | 75.4    |     0 | meter    | armed at power-up
```

The firmware reads and writes these through small inline accessors
(`settings_bits_get/set`, `settings_bit_get/set`, `settings_field_get/set`)
against `app_t.extra`, the RAM copy of the shared bytes. The record's own
layout is still the 56 bytes in `settings.c` plus `app_t.extra` after them,
so `settings_pack` / `settings_apply` copy it without any per-field code.

The new menu system still draws a menu as a **list of rows**. A row that
is not a Utility setting names one of these map fields (a descriptor), and
the same engine reads, writes, displays and steps it. Adding a new
per-function or per-meter setting is a map row plus a menu row - data, not
a switch in four places - and it costs only the record bits it uses.

## 3. What it costs

Being honest about the three real costs:

**No flash.** The record lives in flash that was already reserved, and the
shared bytes are part of the same note card. The firmware image - the
thing the project's size budget watches - is not affected by how many
fields the map allocates. The generated accessors fold to a shift and a
load/store, and the map tool never runs on the meter.

**Page erases stay at 256-byte slots for now.** The record still lives in
256-byte slots, 8 to a 2 KB page, because the 0.2.6-rc1 shelf layout and
the map layout have to coexist for upgrades. When a page fills it is
erased. That is the same 8 saves per erase the shelf layout had; the old
56-byte card went into 128-byte slots, 16 to a page. It is a genuine
trade, not a free lunch, but it is unchanged from before this cleanup and
a later move to smaller slots would need a compatibility path.

**Less RAM, not more.** The old shelf array was 176 bytes; it is gone. The
RAM working copy of the card is still 240 bytes (`SETTINGS_MAX_LEN`), and
the shared fields live in `app_t.extra`, sized by the map (a 4-byte
minimum always; it grows only as fields are allocated).
So this work returns the shelf RAM rather than spending more.

## 4. Getting the settings across

**Going up from a pre-shelf firmware: your settings come with you.** The
boot reads the old 128-byte-slot layout first, then the 256-byte layout,
and applies each field it finds. The 56 preference bytes are in the same
places, so your backlight, theme, beep and the rest are read straight
across. Shared fields start at their defaults and fill in as you use them.

**Going up from the 232-byte shelf card (0.2.6-rc1): your preferences come
with you.** The 56 preference bytes are read the same way; bytes 56..231
are old shelf data and the new reader skips them by length
(`SETTINGS_OLD_SHELF_LEN`), so old shelf bytes never become map fields.
They were never used anyway.

**Going down to the 232-byte shelf firmware:** the new card is at most 231
bytes (in the same 256-byte slot), so the old shelf read (which requires at
least 232 bytes) does not trigger, while the 56 preference bytes still
load. Your preferences survive going back one version; map fields are lost.

**Going down to a pre-shelf firmware:** while the record is the current 56
bytes, your preferences still survive. The old firmware looks for note
cards in 128-byte slots, and 256-byte boundaries are also 128-byte
boundaries; 56 bytes fits the old slot's 112-byte payload, so the old scan
finds the card and reads your preferences. Once the shared map grows the
record past 112 bytes, the old scan rejects it and that firmware starts
from defaults. Your *accuracy* is untouched in either case - the
calibration is in a different place and is never written - and your
recorded data is untouched. (Both cases are tested: the current 56-byte
card is found by the old layout, and a longer card is not.)

**The card can grow again.** The version number stayed at 1; what tells the
layouts apart is the card's *length*, and every field is checked for length
before it is read. A shorter card applies only the shared bytes it has and
leaves newer fields at their map defaults. The map checker forbids 232
bytes and anything longer, because 232 is the old shelf card's length and
0.2.6-rc1 would read a longer record as shelves too. The next feature that
needs a new preference or field does not need a migration.

### The ceiling

The store's biggest slot is 512 bytes, which holds a 496-byte payload. The
new format is capped at 231 bytes inside its 256-byte slot (the top 9 bytes
of the 240-byte payload stay unused); the map has 175 bytes free today (155
after the planned alarm), and the checker stops an allocation past byte
230. If it ever needs more, moving to a 512-byte slot is the same known
change as before: a bigger slot does not see a smaller card's records
except by luck, so the boot reads the old layouts first. That is avoided
for now.

## 5. The short version

- A settings record is one small note card in flash holding everything you
  have changed. It is rewritten whole each time, so a power cut cannot
  corrupt it.
- It starts with the same **56 preference bytes** as always. The old 176
  bytes of **per-function shelves** were never used and have been removed.
- New settings are **shared fields** allocated explicitly in
  `lib/app/settings_record.map` and managed by `scripts/record-map.py`: a
  yes/no option costs a bit, a number costs its width, only where needed.
- The record written today is **56 bytes**, leaving **175 bytes** free
  (the new format stops at 231 bytes so 0.2.6-rc1 never reads it as
  shelves); the planned alarm takes 20 of them, leaving 155.
- It costs no firmware flash, keeps the 256-byte slot and its 8 saves per
  erase for now, and returns the 176 bytes of shelf RAM.
- Your preferences survive upgrades from both older layouts and going back
  to the 232-byte shelf build (and, while the record is 56 bytes, to a
  pre-shelf build too). The old 232-byte shelf bytes are skipped by length,
  so they are never misread as new fields.

## Where the details are

| File | What |
| --- | --- |
| `lib/app/settings_record.map` | the shared field map: one row per field, explicit positions |
| `lib/app/settings_record_map.h` | generated constants, descriptors and accessors (do not edit by hand) |
| `scripts/record-map.py` | allocate (--add), check (--check), emit the header (--emit), render the doc table (--render) |
| `lib/app/settings.h` | the sizes: 56 legacy bytes, 256-byte slot, 240-byte payload, 231-byte new-format ceiling |
| `lib/app/settings.c` | the legacy layout 0..55, the pack/unpack, skipping the old 232-byte card |
| `lib/app/app.c` | the boot: the old layout first, then the new one; `app_t.extra` defaults |
| `lib/app/panel.c` | panel rows backed by map field descriptors |
| `lib/store/store.c` | how a card is written, checksummed and found |
| `docs/settings-record-map.md` | the design, tooling and the rendered map table |
| `test/test_settings/`, `scripts/test_record_map.py` | the tests for all of the above |
