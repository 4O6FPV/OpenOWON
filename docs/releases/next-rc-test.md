# Next release: meter test plan and results

The bench card for the RCs after 0.2.5. Most of these changes came from
outside PRs (bobbillybrown, EverlastEngineering, aurelj), several already
measured on their authors' meters; each was checked by host tests and the
simulator. The RCs are public pre-releases on GitHub, for anyone who wants
to test. 0.2.5's card and results: `0.2.5-rc-test.md`.

**Status of each row:** *open PR* (not in the RC yet), *in RC* (merged, in the
RC image), *pass* / *fail* (with the date and a note).

## RC1: 0.2.6-rc1 (built 2026-12-29, public pre-release)

0.2.5 plus #44-#57 (bobbillybrown, EverlastEngineering), #76
(EverlastEngineering: the panel framework, F5 = More, the settings table),
#81 and #82 (bobbillybrown: capacitance) and #83/#84 (aurelj's #80/#79,
with fixes). `make check` passes (588 host tests). Not yet on a meter.

- Meter: `OpenOWON-0.2.6-rc1-xdm1241.bin` 123,592 B (**13 packs**, 60,728 B
  free; 0.2.5 was 18 packs, 9,208 B free), SHA-256 `df79e9f8…b40773e7`;
  `*IDN?` reports `OpenOWON-0.2.6-rc1`.
- Link: `link-0.2.6-rc1`. Optional: its page drops the F5 key row (#76); an
  older Link shows that row with nothing behind it.

## Setup (once, ~5 min)

1. Meter on the Link, running `OpenOWON-0.2.5`. `*IDN?` first.
2. Owner's OK, then install the RC's meter image through the Link
   (`/api/image`, then `/api/install`). The update clears OpenOWON's
   settings, recordings and saved readings (B8); calibration is never touched.
   (So #76's carrying over of 0.2.5's settings can't be seen this way: it is
   host-tested only.)
3. Utility shows the RC's version. A quick DC volts reading on a known
   source still reads as before (regression smoke).

## Changes in this RC

| # | Change | PR | Issue | Source | Status |
| --- | --- | --- | --- | --- | --- |
| R1 | Factory calibration judged slot by slot: one implausible gain runs on unity and shows BAD, the rest stays in use; CAP 500 µF-50 mF limits widened to V4.9.1's 0.4-1.4 (bobbillybrown's meter: 0.473; DOUBLEXXtv's XDM1041: 0.4646) | [#49](https://github.com/halucinatedhex/OpenOWON/pull/49) | [#17](https://github.com/halucinatedhex/OpenOWON/issues/17), [#78](https://github.com/halucinatedhex/OpenOWON/issues/78) | GitHub | in RC; pass on bobbillybrown's XDM1241 (PR) |
| R2 | Autoranging no longer shows a wrong value first when a voltage is connected (a stale INTF flag let an early reading through; MAX could keep it) | [#46](https://github.com/halucinatedhex/OpenOWON/pull/46) | | bobbillybrown | in RC; pass on bobbillybrown's meter (PR) |
| R3 | REL keeps the minus sign of a large difference (-4000.00 mV, not 4000.000) | [#45](https://github.com/halucinatedhex/OpenOWON/pull/45) | | bobbillybrown | in RC; pass on bobbillybrown's meter (PR) |
| R4 | Start-up: interrupts off until VTOR moves, so a serial byte during boot can't run the bootloader's handler on the app's RAM | [#44](https://github.com/halucinatedhex/OpenOWON/pull/44) | | bobbillybrown | in RC; pass on bobbillybrown's meter (PR, 12 restarts) |
| R5 | About 47 KB smaller image: reading font as run lengths (#47), UI at -Os with drawing at -O2 (#48), simulated front end out of the meter build (#51), label fonts at 2 bits per pixel (#56), own SCPI number parser (#53), no logarithm for the plot label (#54), label glyphs clipped to the strip (#52); render buffer only in panel builds (#55, RAM) | [#47](https://github.com/halucinatedhex/OpenOWON/pull/47) [#48](https://github.com/halucinatedhex/OpenOWON/pull/48) [#51](https://github.com/halucinatedhex/OpenOWON/pull/51) [#52](https://github.com/halucinatedhex/OpenOWON/pull/52) [#53](https://github.com/halucinatedhex/OpenOWON/pull/53) [#54](https://github.com/halucinatedhex/OpenOWON/pull/54) [#55](https://github.com/halucinatedhex/OpenOWON/pull/55) [#56](https://github.com/halucinatedhex/OpenOWON/pull/56) [#57](https://github.com/halucinatedhex/OpenOWON/pull/57) | [#6](https://github.com/halucinatedhex/OpenOWON/issues/6) | bobbillybrown, EverlastEngineering | in RC; #56's 2-bit labels simulator only |
| R6 | The bar graph keeps running in HOLD and auto-hold while the digits hold; continuity's bar keeps the display's pace (aurelj) | [#83](https://github.com/halucinatedhex/OpenOWON/pull/83) ([#80](https://github.com/halucinatedhex/OpenOWON/pull/80)) | | GitHub | in RC; #80 tested on aurelj's XDM1041 |
| R7 | HOLD / A-HOLD in red while the digits show a held value; A-HOLD green while waiting, a one-reading green flash at each new hold; a close value is a new hold once the probes have been away (aurelj) | [#84](https://github.com/halucinatedhex/OpenOWON/pull/84) ([#79](https://github.com/halucinatedhex/OpenOWON/pull/79)) | | GitHub | in RC; #79 tested on aurelj's XDM1041 |
| R8 | Capacitance up to 500 µF reads like OWON's V4.9.1: the chip is left alone while it counts (reading it shortened the charge cycles: 0.7 % low at 10 nF, 2.6 % at 100 µF); a user calibration of those ranges made on 0.2.5 or earlier has to be redone (bobbillybrown) | [#81](https://github.com/halucinatedhex/OpenOWON/pull/81) | | GitHub | in RC; pass on bobbillybrown's XDM1241 (PR, five parts) |
| R9 | 5 mF and 50 mF on meters whose HY3131 runs at 4.9152 MHz: the charge fit takes its point spacing from the clock (200 ms there, 246 ms at 4 MHz), so the value no longer jumps (470 µF read 632, now 516); no change at 4 MHz, our meter (bobbillybrown) | [#82](https://github.com/halucinatedhex/OpenOWON/pull/82) | | GitHub | in RC; pass on bobbillybrown's XDM1241 (4.9152 MHz); ours can't show it |
| R10 | The panel framework: **F5 is More** on every function (the reading stays on and updating): the current functions' page has the mA/A INPUT, every other function the common page (SPEED, BEEPER, THEME, dBm reference). **Gone:** Utility → F5 KEY and SAVE KEY (save is RECORD twice, then F1). One table of settings for Utility, the pages and SCPI; per-function settings kept over a power cycle through the settings record map (no fixed shelves; record 56 bytes plus shared fields, 184 bytes free today); the firmware's own float printing and maths (no newlib printf float, no libm) (EverlastEngineering) | [#76](https://github.com/halucinatedhex/OpenOWON/pull/76) ([#75](https://github.com/halucinatedhex/OpenOWON/pull/75)) | [#74](https://github.com/halucinatedhex/OpenOWON/issues/74) | GitHub | in RC; simulator only |

## Tests (in order of play; ~45 min)

### R1: calibration in use (~2 min, no setup)

1. Utility → Calibration, RIGHT for the calibration page. **Pass:** no slot
   shows BAD on our meter (all 35 in use, as before).
2. DC volts on a known source (the setup's smoke reading). **Pass:** reads
   as on 0.2.5.

### R5: the smaller image looks and reads the same (~5 min, a DC source)

1. **Labels (#56, 2 bits per pixel):** the measuring screen, Utility, the
   graph, the histogram and the SAVED list. **Pass:** every label and menu
   reads cleanly, with no ragged or missing strokes; the big digits look as
   before.
2. **Every function gives a reading (#51):** each function key once, with
   leads shorted or open as fits. **Pass:** a reading or the usual overload
   on each, never `PIN CHECK FAILED`.
3. **SCPI numbers (#53):** `scripts/bench-check.py <port> scpi-num`.
   **Pass:** 17 of 17 PASS.
4. **Graph axis (#54):** the trend graph on a slowly changing reading.
   **Pass:** the axis labels show sensible decimals.

### R2: connecting a voltage on auto (~5 min, 1 V and 3.3 V DC)

DC volts, autorange, SPEED LOW (the default), STATS on.
1. Connect 1 V ten times from open leads, watching the first figure.
   **Pass:** never a wrong value first (main showed 3.4-3.8 V), and STATS
   MAX stays at 1.0 V.
2. The same with 3.3 V. **Pass:** never about 0.8 V first.

### R3: REL with a large negative difference (~2 min, a ~4 V source)

DC volts, autorange. REL on the 4 V source, then short the leads.
**Pass:** `-4000.00` mV (the minus sign shown); `MEAS?` agrees in sign.

### R10: F5 is More, and the readings print right (~12 min, a DC source, leads)

1. **Readings print as before (#76's own printing):** DC volts on a known
   source, ohms on a resistor, frequency on the Link's or any signal if to
   hand, temperature (type K). **Pass:** the digits, decimals and units look
   as on 0.2.5; `MEAS?` and `MEAS:SHOW?` give the same figures; the trend
   graph's axis labels and STATS (MIN/MAX/AVG/SD) look sensible.
2. **The common page:** DC volts, F5. **Pass:** the softkeys become SPEED,
   BEEPER, THEME, dBm reference and Back, the reading stays and keeps
   updating. Change SPEED with the arrows: the reading's pace follows. Back.
3. **Current:** DC current, F5. **Pass:** INPUT on F1; F1 opens the box with
   mA and A below the reading; F1 or the arrows move it; RANGE takes it and
   the range line shows the jack ("500 mA" / "5 A"). Leads unpowered.
4. **Saving:** RECORD twice, F1. **Pass:** `SAVED #1`, the list shows the
   reading; F5 back to the measurement.
5. **Kept over a power cycle:** SPEED to mid and THEME to another theme from
   the More page; power off and on. **Pass:** both as set (they now go
   through #76's settings table).
6. **SCPI and the Link page:** `SYST:SETT speed,2` sets SPEED high (the
   More page shows it); the Link page's settings drawer lists the settings
   (no F5 key row with `link-0.2.6-rc1`) and changing Speed there moves the
   meter. **Pass:** no errors, the meter follows.

### R8: capacitance against 0.2.5's figures (~5 min, a few parts)

Capacitance, the range chosen by hand for each part (10 nF, 100 nF, 1 µF,
100 µF if to hand; earlier figures from 0.2.5 or a reference meter help).
**Pass:** each reads up to ~2.5 % higher than on 0.2.5 (closer to stock
V4.9.1); a reading still comes about as often (100 µF about every 2 s); on
auto, 100 µF still settles on its range.

### R9: 5 mF on our 4 MHz meter (~3 min, 1000 µF or larger)

5 mF range by hand. **Pass:** the reading is as on 0.2.5 (no change at 4 MHz).
On a 4.9152 MHz meter (bobbillybrown's), the value no longer jumps.

### R6 and R7: HOLD (~8 min, a steady cell and a variable source)

DC volts, BAR GRAPH ON.
1. RUN/STOP (HOLD). **Pass:** HOLD and its dot are red. Vary the source:
   the digits stay held and the bar follows the source.
2. RUN/STOP (A-HOLD). **Pass:** green while it waits. Touch the cell: after
   about a second, a beep, a brief green flash, then red. Lift the probes:
   the digits hold, A-HOLD stays red, the bar falls to zero.
3. Back on the same cell. **Pass:** a new beep and a new hold.
4. SPEED VLO, the same, lifting the probes the moment it beeps. **Pass:**
   A-HOLD turns red and stays red with the probes off.
5. Continuity, BAR GRAPH ON: touch and lift the leads quickly. **Pass:**
   the beeper is as prompt as with the bar OFF.
6. Graph and histogram in HOLD: the title's status is red there too.

### R4: start-up with the Link talking (~3 min)

The Link's page open (it queries the meter). Power the meter off and on
five times. **Pass:** it starts to the measuring screen every time and the
page reconnects.

## Results

| # | Date | Meter | Result |
| --- | --- | --- | --- |
