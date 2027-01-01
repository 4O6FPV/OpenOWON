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

## RC2: 0.2.6-rc2 (built 2026-12-31, public pre-release)

RC1 plus #85 (EverlastEngineering: six fixes to the panel framework from
its first hands-on run), #95, #96, #98, #100, #101 (bobbillybrown) and two
with no change on the meter: #93 (aurelj: a compiler warning) and #88
(EverlastEngineering: the 10 A warning's names). `make check` passes (620
host tests). RC1 never went on our meter; RC2 replaces it on the bench, and
the whole card (R1-R16) is played on RC2. Not yet on a meter.

- Meter: `OpenOWON-0.2.6-rc2-xdm1241.bin` 124,336 B (**13 packs**, 59,984 B
  free), SHA-256 `4b3633a9…44d5afd09`; `*IDN?` reports `OpenOWON-0.2.6-rc2`.
- Link: `link-0.2.6-rc2` (only the version string changed since RC1).
- Not in RC2: #89 (aurelj: autoranging in HOLD), waiting for
  bobbillybrown's three fixes to be added to it.
- **Don't install over RC1 or RC2 through the Link**
  ([#105](https://github.com/halucinatedhex/OpenOWON/issues/105)): both
  leave r6 at 1 when they reset into OWON's bootloader, which then cuts the
  last pack short, and a Link before `link-0.2.6-rc3` sends no tail pack
  to make up for it. In bobbillybrown's emulator the new image doesn't
  start. Use the installer app or `serial-update.py` over them, or update
  the Link to RC3's first. RC2's R15 step 1 is dropped; RC2 never went on
  our meter.

## RC3: 0.2.6-rc3 (built 2027-01-01, public pre-release)

RC2 plus #109 and #107 (bobbillybrown: installs over RC1/RC2 arrive whole),
#90 (EverlastEngineering: the threshold alarm), #103 (the settings record
map, no more shelves), #113 (Fira Mono labels, the sage theme, the bar's
scale, the bell), #114 (OPTIONS/EDIT, PAGE on F4), #89 and #108 (aurelj:
autoranging in HOLD, with bobbillybrown's fixes; the continuity bar in
HOLD), #106 (bobbillybrown: the recording after a full 15 ms one), and
docs and CI only: #104, #110, #111, #112. `make check` passes. RC2 never
went on our meter; RC3 does, and the whole card (R1-R23) is played on RC3.
Not yet on a meter.

- Meter: `OpenOWON-0.2.6-rc3-xdm1241.bin` 133,944 B (**14 packs**, 50,376 B
  free), SHA-256 `2c12a0e9…349526d`; `*IDN?` reports `OpenOWON-0.2.6-rc3`.
- Link: `link-0.2.6-rc3`, **needed before installing over RC1 or RC2**
  through the Link (#107: the tail pack). Its page has the alarm's labels
  (#90).
- R10's step 2 and R16 now follow the Options layout of R20: first page
  SPEED, BEEPER, THEME, PAGE 1/2, OPTIONS EXIT; dBm REF and ALARM on page 2.

## RC4: 0.2.6-rc4 (built 2027-01-01, public pre-release; the candidate for 0.2.6)

RC3 plus #99 (bobbillybrown: the time at a 15 ms recording's cursor follows
the front end's clock, 16.3 ms a reading at 4 MHz, 13.3 at 4.9152 MHz). No
other change, so RC3's results stand for every other row. `make check`
passes (666 host tests).

- Meter: `OpenOWON-0.2.6-rc4-xdm1241.bin` 134,024 B (**14 packs**, 50,296 B
  free), SHA-256 `d706ea0e…4a4b3e07`; `*IDN?` reports `OpenOWON-0.2.6-rc4`.
- Link: `link-0.2.6-rc4` (only the version string changed since RC3).
- Install it over RC3 through the Link (RC3 resets with r6 at 0, and
  `link-0.2.6-rc3` sends the tail: safe either way), then play what's left of
  the card, and R24.

## Setup (once, ~5 min)

0. **RC3: the Link first.** Owner's OK, then the page's ⚙ → Firmware with
   `OpenOWON-Link-0.2.6-rc3-c3-update.bin` (keeps the Wi-Fi settings; about
   a minute, then reload). **Pass:** `/api/status` shows `link-0.2.6-rc3`.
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
| R10 | The panel framework: **F5 is More** on every function (the reading stays on and updating): the current functions' page has the mA/A INPUT, every other function the common page (SPEED, BEEPER, THEME, dBm reference). **Gone:** Utility → F5 KEY and SAVE KEY (save is RECORD twice, then F1). One table of settings for Utility, the pages and SCPI; per-function settings kept over a power cycle through the settings record map (no fixed shelves; record 56 bytes plus shared fields, 175 bytes free then; 76 bytes with 155 free once the alarm allocates its 20); the firmware's own float printing and maths (no newlib printf float, no libm) (EverlastEngineering) | [#76](https://github.com/halucinatedhex/OpenOWON/pull/76) ([#75](https://github.com/halucinatedhex/OpenOWON/pull/75)) | [#74](https://github.com/halucinatedhex/OpenOWON/issues/74) | GitHub | in RC; simulator only |
| R11 | SCPI numbers of 20 digits or more keep their size (`CALC:NULL:OFFS 500.00000000000000000` set 50, not 500; Python prints `1.0/300` that long); a fault of RC1's own parser (#53), 0.2.5 was right (bobbillybrown) | [#95](https://github.com/halucinatedhex/OpenOWON/pull/95) | | GitHub | in RC2; pass on bobbillybrown's XDM1241 (PR) |
| R12 | No reading lost to the front end's flag: INTF is read only once the chip's interrupt line shows a flag (reading it cleared a flag raised meanwhile). A 470 µF capacitor no longer vanishes for ~15 s on AUTO; ~3 % of readings in every function no longer go missing; if the line shows nothing for 0.3 s, INTF is read as before (bobbillybrown) | [#96](https://github.com/halucinatedhex/OpenOWON/pull/96) | | GitHub | in RC2; pass on bobbillybrown's XDM1241 (4.9152 MHz) |
| R13 | A 15 ms recording with the record screen open keeps its readings (RC1 lost ~30 %): 24 can wait while the screen draws (bobbillybrown) | [#98](https://github.com/halucinatedhex/OpenOWON/pull/98) | | GitHub | in RC2; pass on bobbillybrown's XDM1241 |
| R14 | 5 mF and 50 mF: a capacitor connected or swapped during a charge no longer shows a first value up to 3× too high; a bent charge is taken again (a leaky part's first value: 5.7 s, was 2.5 s) (bobbillybrown) | [#100](https://github.com/halucinatedhex/OpenOWON/pull/100) | | GitHub | in RC2; pass on bobbillybrown's XDM1241 (0 of 300 swaps) |
| R15 | Serial received by DMA: a flash erase (recording, a settings save) no longer loses a query; the receive buffer is 2 KB (bobbillybrown) | [#101](https://github.com/halucinatedhex/OpenOWON/pull/101) | | GitHub | in RC2; pass on bobbillybrown's XDM1241, Link mode and installing over it included |
| R16 | The panel framework's six fixes: the modal's own key cycles it, any other soft key closes it; RANGE opens a row's box and carries out BACK; SPEED listed HIGH, MID, LOW, VLO, ULO; the dBm reference only on volts screens, its box with every impedance; a highlight colour of their own in five themes (dark, amber, synthwave, studio, phosphor) (EverlastEngineering) | [#85](https://github.com/halucinatedhex/OpenOWON/pull/85) | | GitHub | in RC2; host tests (the defects came from a hands-on run) |
| R17 | Installs over RC1/RC2 and later arrive whole: the firmware sets r6 to 0 just before it resets into OWON's bootloader (#109, checked on every built image by `scripts/test_reset_r6.py`), and the Link sends `serial-update.py`'s tail pack after the image (#107) (bobbillybrown) | [#109](https://github.com/halucinatedhex/OpenOWON/pull/109) [#107](https://github.com/halucinatedhex/OpenOWON/pull/107) | [#105](https://github.com/halucinatedhex/OpenOWON/issues/105) | GitHub | in RC3; #109 pass on bobbillybrown's XDM1241 (4 installs); #107 host tests and emulator only, **first run on a Link is ours** |
| R18 | The threshold alarm: Options → PAGE 2/2 → ALARM on every function with a threshold (volts, current, ohms, capacitance, frequency, period, temperature): ALARM on/off, THRES, STEP, SIGN; Utility → ALARM ARMED AT POWER UP (on by default) keeps it armed over a power cycle; a beep above the threshold, released through a hysteresis band; `SYST:SETT alarm_*` (EverlastEngineering) | [#90](https://github.com/halucinatedhex/OpenOWON/pull/90) | | GitHub | in RC3; on EverlastEngineering's meter |
| R19 | New look: Fira Mono labels (Noto Sans Symbols 2 for the bell), a ninth theme **sage**, the bar graph as 44 segments with a 20-division ruler and scale labels, the key rail's value box, the bell as the alarm's marker (EverlastEngineering) | [#113](https://github.com/halucinatedhex/OpenOWON/pull/113) | | GitHub | in RC3; on EverlastEngineering's XDM1241 |
| R20 | Options: F5 reads OPTIONS / EDIT, inside the menu OPTIONS / EXIT, and closes it from either page; PAGE stays on F4 (EverlastEngineering) | [#114](https://github.com/halucinatedhex/OpenOWON/pull/114) | | GitHub | in RC3; simulator (from a review on hardware) |
| R21 | The settings record map: the unused per-function shelves are gone; new settings get explicit fields from one map (`lib/app/settings_record.map`, `scripts/record-map.py`); R10's "56 → 232 bytes" no longer holds (EverlastEngineering) | [#103](https://github.com/halucinatedhex/OpenOWON/pull/103) | [#74](https://github.com/halucinatedhex/OpenOWON/issues/74), [#97](https://github.com/halucinatedhex/OpenOWON/issues/97) | GitHub | in RC3; host tests |
| R22 | HOLD keeps autoranging live; the held value keeps its range; HOLD on "-----" stays "-----", an overload stays one, `MEAS:SHOW?` answers the held reading (aurelj, fixes by bobbillybrown); continuity's bar updates in HOLD (aurelj) | [#89](https://github.com/halucinatedhex/OpenOWON/pull/89) [#108](https://github.com/halucinatedhex/OpenOWON/pull/108) | | GitHub | in RC3; on aurelj's XDM1041 |
| R23 | After a 15 ms recording fills the log, the next recording keeps its own rate (main stored 1,545 readings in 20 s at 1 s); dimming no longer slows a 15 ms recording (bobbillybrown) | [#106](https://github.com/halucinatedhex/OpenOWON/pull/106) | | GitHub | in RC3; pass on bobbillybrown's XDM1241 |
| R24 | The time at a 15 ms recording's cursor follows the front end's clock: 65,280 ticks a reading, 16.3 ms at 4 MHz (our meter: 16.34 measured), 13.3 ms at 4.9152 MHz; before, it counted 15 ms, 2:10 showed as 2:21 on a 4.9152 MHz meter (bobbillybrown) | [#99](https://github.com/halucinatedhex/OpenOWON/pull/99) | | GitHub | in RC4; pass on bobbillybrown's XDM1241 (4.9152 MHz); the 4 MHz time from ours (2027-01-01) |

## Tests (in order of play; ~45 min for R1-R10, ~30 min more for R11-R16, ~25 min for R17-R23)

On RC3, play R15 and R17 first: the setup's install done twice, the second over RC3 through the updated Link.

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
   (no F5 key row with `link-0.2.6-rc1` or later) and changing Speed there moves the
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

### R15 and R17: installing over RC3, and queries during erases (~8 min, the Link)

1. **Install over it:** right after the setup's install of RC3 (with the
   Link already on `link-0.2.6-rc3`), install RC3 again through the Link
   (`/api/image`, then `/api/install`). **Pass:** the install completes and
   `*IDN?` answers `OpenOWON-0.2.6-rc3`: the DMA serial receive hands the
   meter to the bootloader as before (R15), and the image arrives whole,
   with r6 at 0 and the Link's tail pack (R17). Keep OWON's USB board at
   hand; if the meter doesn't start, #105 has the recovery.
2. **Queries during a recording (optional):** bobbillybrown's
   [lost-queries](https://github.com/bobbillybrown/OpenOWON/tree/meter-tests/lost-queries)
   script over the USB cable (read it before running it). **Pass:** 0
   unanswered.

### R11: long numbers over SCPI (~2 min, nothing connected)

`CALC:NULL:OFFS 500.00000000000000000` (20 digits), then `CALC:NULL:OFFS?`.
**Pass:** 500.00 (RC1: 50.00). `CALC:STAT OFF` after.

### R12 and R13: readings kept (~10 min, leads shorted; a 470 µF part)

1. **Every function at its pace (R12):** each function key, leads shorted
   or open as fits. **Pass:** readings come at the usual pace (DC volts at
   SPEED HIGH visibly fast), never a pause of a second or more; continuity
   still beeps at once.
2. **470 µF on AUTO (R12):** capacitance, AUTO, a 470 µF part for 3 min.
   **Pass:** the value never disappears (RC1 lost it ~5 times in 3 min on
   bobbillybrown's meter).
3. **Counting (R12, R13, and #99):** bobbillybrown's
   [count-readings](https://github.com/bobbillybrown/OpenOWON/tree/meter-tests/count-readings)
   script, leads shorted (~3 min; read it first; **it overwrites the
   stored recording**). **Pass:** the record-screen and measuring-screen
   recordings store about as many readings. Its time per reading answers
   [#99](https://github.com/halucinatedhex/OpenOWON/pull/99) (16.3 or
   15.4 ms on our 4 MHz HY3131): post it there.

### R14: 5 mF with a part connected mid-charge (~5 min, a 1000 µF part)

5 mF range by hand, nothing connected. Connect the discharged part, read
the first value, take it off, discharge it; 8 times. **Pass:** no first
value more than 2.5 % off the settled one (RC1: 1 in 8 about 1.6× too high).

### R16: the panel framework's fixes (~5 min, no setup)

1. DC volts, F5, then SPEED's key: the box opens. **Pass:** that key steps
   the choice, another soft key closes the box; the list reads HIGH, MID,
   LOW, VLO, ULO.
2. RANGE on a row opens its box; on BACK it goes back. **Pass:** both.
3. **Pass:** the dBm reference shows on DC/AC volts only (its key blank
   elsewhere), and its box lists every impedance.
4. THEME through dark, amber, synthwave, studio, phosphor. **Pass:** the
   current item stands out from the soft key labels in each.

### R18: the threshold alarm (~6 min, a variable DC source)

DC volts. F5, PAGE (2/2), ALARM: the alarm's rail opens.
1. THRES to a value inside the source's range (STEP to suit), ALARM ON.
   **Pass:** a green bell shows in the top bar by the battery; above the threshold it beeps,
   below it (past the hysteresis) it stops.
2. `SYST:SETT? alarm_threshold` answers the threshold. **Pass:** as set.
3. Power off and on (Utility → ALARM ARMED AT POWER UP on, the default).
   **Pass:** the alarm is armed again.
4. Continuity and diode. **Pass:** no ALARM row; their own beeper as before.

### R19 and R20: the new look and the Options key (~6 min, a DC source)

1. **Pass:** labels in Fira Mono read cleanly on the measuring screen,
   Utility, graph, histogram and SAVED list; the big digits as before.
2. THEME through all nine, sage last. **Pass:** each readable, the current
   item stands out.
3. BAR GRAPH ON, DC volts (centre zero) and ohms (from the left). **Pass:**
   the segments follow the reading, the scale labels match the range.
4. F5. **Pass:** it reads OPTIONS / EDIT, then OPTIONS / EXIT in the menu;
   PAGE on F4 on both pages; F5 closes the menu from page 2.

### R22: HOLD with autoranging (~5 min, a variable DC source, a resistor)

1. DC volts, auto, HOLD on 1 V, then 30 V on the leads. **Pass:** the held
   1 V stays, with its own range; relays may click behind it; released,
   the live 30 V on its range.
2. Ohms, leads open (overload), HOLD. **Pass:** the overload stays held.
3. HOLD while the display says "-----" (just after a function key).
   **Pass:** it stays "-----".
4. `MEAS:SHOW?` in HOLD with another part on the leads. **Pass:** the held
   reading.
5. Continuity, BAR GRAPH ON, HOLD. **Pass:** the bar keeps following the
   leads; the beeper still prompt with the bar on.

### R23: the recording after a full 15 ms one (~4 min, nothing needed)

RECORD, 15 ms, F1; wait for FULL (about 2.5 min). Then 1 s, F1, for 20 s.
**Pass:** about 20 readings stored, not ~1,500.

### R24: the time at a 15 ms recording's cursor (~3 min, nothing needed)

RECORD, 15 ms, F1, and a stopwatch (or the Link page's clock) for 2 min;
F1 to stop. Cursor on the last reading. **Pass:** it shows within ~5 s of
the 2:00 that passed (RC3 would show about 1:50 at 4 MHz: 15 ms counted for
each 16.3 ms reading).

### R4: start-up with the Link talking (~3 min)

The Link's page open (it queries the meter). Power the meter off and on
five times. **Pass:** it starts to the measuring screen every time and the
page reconnects.

## Results

| # | Date | Meter | Result |
| --- | --- | --- | --- |
| Setup | 2027-01-01 | ours (XDM1241, 4 MHz) | RC3 installed from 0.2.5 through the Link (`link-0.2.5`): `*IDN?` `OpenOWON-0.2.6-rc3` after ~20 s; DC volts reads (-0.175 mV, leads open); `CAL:FACT:LIST?` 35 of 35 OK |
| Setup 0 | 2027-01-01 | ours | Link updated from the page to `link-0.2.6-rc3+b296127e` (`/api/ota`), boot state valid; it found the meter on RC3 |
| R15, R17 | 2027-01-01 | ours | **pass**: RC3 installed over RC3 through `link-0.2.6-rc3`: the Link's log `done`, pack 14 of 14 (the tail after the image's 14), area erase 2,353 ms; `*IDN?` `OpenOWON-0.2.6-rc3`, DC volts reads, calibration 35 of 35 OK. First run of #107 on a Link |
| R12, R13 (3) | 2027-01-01 | ours | **pass**: bobbillybrown's `count_readings.py` over the Link's SCPI socket (Wi-Fi: 25-31 ms a query, so its beat finder found none), leads open: 3,672 readings in 60.0 s with the measuring screen, 3,656 with the record screen (main lost 30 % there). 16.34 ms a reading: the time scales with the 4 MHz clock (16.33 ms), not the datasheet's 15.36 ms; posted on [#99](https://github.com/halucinatedhex/OpenOWON/pull/99) |
