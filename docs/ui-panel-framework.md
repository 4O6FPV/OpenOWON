# The panel framework: a menu of your own, for every function

*Why: F5 is a different key on every screen, and every feature that wants a
menu brings its own. The framework makes the second level of menu a thing the
UI has once, so a function gets one for the price of a table.*

## The problem

Three separate wants, one cause.

1. **F5 should be "Options" everywhere.** On the measure screen F5 means five
   different things: it saves a reading (when SAVE KEY is on), it picks the
   mA or A input (current), it steps the dBm reference impedance (volts in
   dBm), it is the SPEED/BEEPER/THEME shortcut (everywhere else), and it ends
   dual display. The manual has to list all of it.
2. **A function wants a menu of its own.** The threshold alarm (defect 0038,
   originally called Buzz) is the first: a submenu of four rows plus a back button, and two modals over the
   measurement screen. It is written from scratch, with its own key handler
   and its own drawing.
3. **The cost has to scale.** If every function's menu is bespoke, then every
   function's menu is another few hundred lines and another kilobyte of
   flash. The image had 4.6 KB of headroom once; it has about 54 KB now
   (docs/flash-budget.md), which is enough for one more bespoke menu but not
   for ten.

The framework answers all three at once: the engine is paid for once, and
after that a function's menu is a table.

## The model

### A page

A page is a list of rows with a title. It belongs to a function (the DC volts
page) or to every function (a common page). A page may need something the
board has to offer (the current functions' page needs the A jack); without
it, the page is not offered at all.

```c
typedef struct {
    const char *title;
    const panel_row_t *rows;
    uint8_t nrows;
    uint8_t owner;      /* the function; PANEL_ANY for a common page */
    uint8_t need;       /* PANEL_NEED_AJACK, PANEL_NEED_VOLTS, ...: what
                         * the board must have for the page to be offered */
    uint8_t view;       /* a panel_view_t: PANEL_VIEW_FULL or _RAIL */
} panel_page_t;
```

### A row

A row is a label, a kind, and where its value lives.

| Kind | The value | Changing it |
| --- | --- | --- |
| `PANEL_SETTING` | a setting from the settings table (`uivalue.c`); `slot` is its `MI_` item | the table's own step; a list opens the box |
| `PANEL_CHOICE` | one of the row's `choices[]` (a name and the value it stands for), in a record-map field | steps through the list, wrapping |
| `PANEL_NUM` | a number, `min`..`max`, `step` a press, in a record-map field | steps, and stops at the ends |
| `PANEL_HOOK` | the meter's own state (the input jack) | a case in `panel_hook_set` |
| `PANEL_INFO` | the row's own text | read-only |
| `PANEL_PAGE` | the rail's place in the Options page chain ("1/2", "2/2"), or the alarm's state ("OFF" / "4.5V" / "±4.5V"), or blank - `slot` = a `panel_page_value_t` | opens another page, or - for a PAGE row - cycles to the next Options page |
| `PANEL_BACK` | - | back one level |
| `PANEL_EXIT` | the text "EXIT" (the OPTIONS over EXIT key) | closes the panel |

The **generic** kinds cost no code at all: `PANEL_SETTING` names a row of
the settings table (`lib/app/uivalue.c`), and `PANEL_CHOICE` / `PANEL_NUM`
name a field descriptor from the settings record map (`field` and `elem`;
`panel_fields`, generated from `lib/app/settings_record.map`). The code
grows only for a new *kind*, never for a new row.

`PANEL_HOOK` is the escape hatch for rows that are about the meter's own
state rather than a setting (the mA/A input). It is a case in each of
`panel_hook_choices`, `panel_hook_value` and `panel_hook_set`, so it costs
code - keep them few.

`need` is what a row needs of the board to mean anything (`PANEL_NEED_VOLTS`
for the dBm reference): a row that does not apply is not drawn, and the
cursor steps over it, the same as an empty row.

**The rail compacts.** The content rows that are there fill F1..F3 in
order, PAGE is fixed on F4 and EXIT/BACK keeps F5, so an absent content row
leaves no gap among F1..F3. On frequency and ohms, where the dBm reference
is absent, ALARM moves to F1 (F2 and F3 stay blank, PAGE stays on F4). A
rail with no PAGE row fills F1..F4 and keeps BACK/EXIT on F5.

**A page row to nothing is not drawn.** A `PANEL_PAGE` row whose target
page is unavailable or has no content (only blank rows, BACK, EXIT or a
PAGE row) is unavailable itself (`page_has_content`), so continuity and
diode show no PAGE row at all. A page row's `slot` says what its value
shows (`PANEL_PAGE_VALUE_NONE` blank, `PANEL_PAGE_VALUE_MORE` the page
count, `PANEL_PAGE_VALUE_ALARM` the alarm's **OFF** or threshold, prefixed
with **±** when the alarm watches both signs); buttons never show a ">"
arrow. The PAGE count is the current rail's index in the chain of Options
pages (`page_more_walk`, `page_more_list`, `page_more_text`): the walk
follows only `PANEL_PAGE` rows whose slot is `PANEL_PAGE_VALUE_MORE`. On DC
volts the chain is page 1/2 and page 2/2, so the first page's PAGE shows
**1/2** and the second's shows **2/2**; pressing PAGE cycles to the next
page (`panel_page_cycle`), wrapping from 2/2 to 1/2. The alarm's own rail
is opened by the ALARM row, not by PAGE, and is not counted. The Options
pages end with **OPTIONS** over **EXIT** (`PANEL_EXIT`), which closes the
whole panel from either page; a nested rail (the alarm's) keeps **BACK**,
which goes back one level. On the screen itself, the F5 key reads
**OPTIONS** over **EDIT**; inside the menu the same key reads **OPTIONS**
over **EXIT**, so the entry point becomes the exit. The PAGE row is fixed
on the fourth key (`rail_row_index`): content rows fill F1..F3 only, and
PAGE stays on F4 on every Options page even where fewer rows are present.

### The settings

A row's value comes from one of three places.

- **The settings table** (`lib/app/uivalue.c`) - the way a new setting should
go. One row describes the value wherever it appears: the Utility menu, the
menu page, SCPI. A `PANEL_SETTING` row names it (`slot` = the `MI_` item) and
adds no code.
- **A record-map field** (`lib/app/settings_record.map`, generated into
`lib/app/settings_record_map.h`) - for a row that is not a Utility setting:
a per-function threshold, say. The field is allocated explicitly (bits for
a boolean, an aligned numeric only where needed) in the shared bytes of the
settings record, held in `app_t.extra`; a `function`-scoped field is an
array indexed by `a->fn`, so the DC volts and capacitance values do not
interfere, and it survives a power cycle
([settings-record-map.md](settings-record-map.md) for the design and
[settings-record.md](settings-record.md) for the plain version). The old
per-function shelf array (`app_t.pset`) is gone. The threshold alarm's
per-screen settings are map fields (`screen` scope) with `UVH_ALARM_*`
hooks in the settings table, because their value depends on the screen on
show.
- **The meter's own state**, through a hook (`PANEL_HOOK`) - the input jack,
the range.

### The keys

The keys are the Utility menu's, so the meter's two menus feel the same:

| Key | A full page | A rail |
| --- | --- | --- |
| F1..F5 | F1/F2 up/down, F3 the row's own key, F4 step down, F5 back | the row on that soft key, as its own key |
| UP / DOWN | the row above / below | the cursor along the soft keys (empty rows skipped) |
| RIGHT / F3 | the row's own key: open its box, or step it (+1) | the row under the cursor, as its own key |
| LEFT (the Range key) | the row's own key, the same as F3 | the row under the cursor, as its own key |
| F4 | change the row (-1) | the fourth soft key's row |
| F5 | back: out of the box, then out of the sub-page, then out of the panel | the fifth soft key's row (OPTIONS EXIT on the Options pages, BACK in a nested rail) |
| any other key | the panel closes and the key does its usual job | the same |

The rail shows its rows in the soft keys, one per key (F1..F5), the one under
the cursor drawn in the theme's accent; an empty row is a blank key.

A row's **own key** is the key that opened its box: in a rail, the soft key
the row sits on; on a full page, F3 (or the Range key, which does the same).
Pressing it again cycles the box's choices; any other soft key closes the
box and does nothing else.

### How a page is shown

A page is shown in one of two ways, and the page says which:

| | The screen | The rows |
| --- | --- | --- |
| `PANEL_VIEW_FULL` | the page replaces the measurement | a list of rows with a cursor |
| `PANEL_VIEW_RAIL` | **the measurement stays**, and keeps updating | the softkeys: F1..F5, one row each (the last is OPTIONS EXIT on the Options pages, BACK in a nested rail) |

The rail is the one to use when the point of the menu is to change something
*while watching the reading*: the output is live behind the buttons, so you
can step a setting and see the number move. It is also what the alarm
submenu did by hand (ALARM / THRES / STEP / SIGN / BACK in the
softkeys, the reading still on screen), so the framework does not have to
invent a new idea - it has to make that idea reusable.

The rail's keys are its rows: **F1..F5 act on their own row**, and the
arrows are the cursor (UP/DOWN move it, LEFT/RIGHT change the row under it).
A page opens with the cursor on its first available row, never on a blank or
not-applicable one.
A row with no label is an empty button: the softkey is drawn blank and does
nothing, which is how a row is reserved before it is written.

Because the rows are laid out in the soft keys in order, the last key can be
a row like any other, so a page can end with **BACK** (back one level),
**OPTIONS EXIT** (close the panel) or **PAGE 1/2** / **PAGE 2/2** (cycle
the Options pages). A rail holds five rows; a full page holds as many as
fit on the screen (about twelve). So the choice is: a short menu of things
you adjust while measuring (rail), or a long list of settings (full page).

A tree of rails falls out of this:

```
Options page 1/2     SPEED  BEEPER  THEME  PAGE 1/2  OPTIONS EXIT
  -> page 2/2        dBm REF  ALARM  (blank)  PAGE 2/2  OPTIONS EXIT
    -> AlarmRail     ALARM  THRES  STEP  SIGN  BACK
```

Each rail is a page; each page is a table; the soft keys are the rows in
order; **PAGE** cycles the Options pages, the **ALARM** row opens its own
rail (where **BACK** goes back a level), and **OPTIONS EXIT** closes the
panel.

### The picker (the modal)

The modal is a box over the screen: the choices, with the current one under
the cursor. It moves the value as the cursor moves, so the effect is seen at
once, and it works over a full page and over a rail alike (over the rail it
sits on the measurement, which keeps showing).

Its keys (2026-12-25, from using it):

| Key | In the modal |
| --- | --- |
| the key that opened it | cycles to the next choice (and round at the ends) |
| UP / DOWN / RIGHT | cycle back and on, round at the ends |
| LEFT (the Range key) | take the highlighted choice and close |
| F5 | close |
| any other soft key | close, and nothing else |

The box belongs to the key that opened it: another soft key closes it the
way F5 does, and does not change the value under the cursor. The Range key
opens the box of the row the cursor is on, so the box's owner is that
row's own key - press it again and it cycles, as if it had opened it.

The box sits **below the reading**, so the number stays visible while the
choice is made; a list too long for the space moves up to fit. Its title is
the label of the row that opened it ("INPUT"), so the box says what it is
about.

The box draws **six choices at once** and scrolls a longer list so the one
under the cursor is always in it (the dBm reference has seventeen). The rule
is one function, `ui_modal_first()` (`lib/ui/ui.c`), used by the box itself
and by the panel when it builds the names: the panel hands the box exactly
the window the box will draw, and never a shorter list - a shorter list
stops the box at the end of it, and the choices past that are never drawn.

In a rail with no modal open, the arrows move the cursor from key to key
(empty and non-applicable rows skipped); the softkeys are the way into a
row, and a row is only ever chosen by its own key or the Range key.

## What ships

The framework is in `main` (0.2.6-rc1 and on). Three rails ship today, and
F5 is always **Options**:

- **The common page** (`OPTIONS`, F5 on every screen): **Speed**, **Beeper**,
  **Theme**, **PAGE 1/2** and **OPTIONS EXIT**. **PAGE 1/2** on the fourth
  key shows its place among the Options pages and cycles to page 2/2:
  there the **dBm reference** (volts screens only: the dBm maths is volts
  only) and **ALARM** (screens with a threshold alarm; its button shows
  **OFF** or the threshold, with **±** when the alarm watches both signs)
  sit on F1 and F2, with F3 blank, **PAGE 2/2** fixed on F4 and
  **OPTIONS EXIT** on F5. Each row names a setting; the reading stays on
  screen and keeps updating.
- **The current functions' own rail** (DC and AC current, on a board with the
  A jack): **INPUT** (the mA/A jack), **Speed**, **Theme**, **PAGE 1/2** and
  **OPTIONS EXIT**. Its page 2/2 is **Beeper** and **ALARM** on F1/F2, F3
  blank, **PAGE 2/2** on F4 and **OPTIONS EXIT** on F5. A board with no A
  jack gets the common page instead.
- **The alarm's own rail** (`ALARM` on page 2/2): **ALARM** (the switch;
  shows **OFF**/**ON**), **THRES**, **STEP**, **SIGN** (screens that read
  negative) and **Back**.
- **F5 is always "Options"**: every screen opens a page, and the reading
  stays on screen behind it. On the measurement screen the key reads
  **OPTIONS** over **EDIT**; inside the menu it reads **OPTIONS** over
  **EXIT**. The Utility menu's **F5 key** setting is gone, and **SAVE KEY**
  with it: a reading is saved from the saved-readings screen (**RECORD**
  twice, then **F1**). The alarm's power-up preference is Utility's **ALARM
  ARMED AT POWER UP** row, not an Options row.

**The overflow rule** (decisions.md, 2026-12-31): a rail holds five keys,
**OPTIONS EXIT** takes F5 and **PAGE** is fixed on F4, so three content
rows fit on F1-F3. When a rail has more than three shared items, the first
three stay on F1-F3 and **PAGE** on F4 cycles to the rest on page 2/2 (the
same layout, even where F2/F3 stay blank). The dBm reference moved to the
second page with the alarm, so the three most-used shared rows stay one
press away. **Content rows compact** (absent rows leave no gap on F1-F3, so
ALARM is on F1 outside volts) while **PAGE stays on F4**; a **PAGE** whose
second page would be empty is not shown (continuity, diode). **PAGE** cycles
and the Options pages end in **OPTIONS EXIT**, which closes the whole menu;
nested rails keep **BACK**.

<img src="screens/panel-dc-current.png" width="480" alt="The DC current rail">

<img src="screens/panel-input-modal.png" width="480" alt="The input's modal, over the live reading">

## What it costs

Measured on the `xdm1241-ui` image, on top of the merged stack (Bob's eight
PRs and ours, 128,304 bytes):

| | bytes |
| --- | --- |
| the engine alone: the key handler, the page drawing, the wiring, the settings array | 2,216 |
| of which the modal (once, for every row that has a list) | 480 |
| of which the rail mode (its key handling, once, for every rail page) | 168 |
| the current functions' page (a title and five rows) | 168 |
| a second function's page over the same rows | 48 (the title and the descriptor) |
| a page with four generic rows | 176 (about 35 a row: a 20-byte descriptor and the label) |
| **the whole branch: the engine, the rail mode and two pages** | **2,696** |

RAM: the panel's state. The old 88-byte per-function slot array is gone; the
record's shared fields live in `app_t.extra` (20 bytes today for the alarm).

So the order is: **about 2.7 KB once** (the engine, its modal and its rail
mode), and then **about 35 bytes a row**, and **nothing at all** for a row
that is data. A function with a four-row menu of generic rows costs less
than a single bespoke modal.

And the second function's menu is the cheapest thing of all: **48 bytes**
for a full page, **64** for a rail page, over the same rows. That is the
scalability answer: ten functions with a menu of their own is about 600
bytes of tables, not ten bespoke screens.

The engine is not free, and it should not have to be: it replaces the alarm
submenu and its two modals, which were written by hand.

## Where the plan stands

The plan (the session's, with the seven stages) is through everything the
framework needs, and one step short of the feature that tests it:

| stage | what | where it is |
| --- | --- | --- |
| 1 | the flash guard | `scripts/flash-size.py`, `docs/flash-budget.md` |
| 2 | one table of settings | `lib/app/uivalue.[ch]`; `menu.c` and `setreg.c` read it |
| 3 | the page engine, and a row that names a setting | `lib/app/panel.[ch]`, `PANEL_SETTING` |
| 4 | F5 is always Options | the common page |
| 5 | the functions' own settings survive a power cycle | the settings record map carries `app_t.extra` fields |
| 6 | our own decimal printing | `lib/fmt/`, 4,400 bytes |
| 7 | the threshold alarm on the engine | `lib/app/alarm.[ch]`; rows in `panel.c` and `uivalue.c` |

**The plan's common page was to carry a SAVE row**, so that saving a reading
is a row and F5 keeps no job of its own. The rail holds five keys and
**OPTIONS EXIT** takes one of them, so the page has room for four: the
Speed, Beeper, Theme and PAGE 1/2 rows, and the dBm reference moved to
page 2/2 with the alarm. Saving a reading is on the **saved screen's F1**
instead (docs/features.md), which is where it is on the meter today.

**Stage 7 - the threshold alarm - is now on the engine.** `lib/app/alarm.[ch]`
has the screen table, per-screen state, hysteresis and sound; its five
settings (`MI_ALARM_ARMED`, `MI_ALARM_THRESH`, `MI_ALARM_STEP`,
`MI_ALARM_SIGN`, `MI_ALARM_PWR`) are rows of the settings table; the four
per-screen rows are hidden from the Utility menu and `MI_ALARM_PWR` is the
visible **ALARM ARMED AT POWER UP** row there; the alarm's own rail is one
page table and three `PANEL_NEED_*` checks. Its per-screen values are
record-map fields (`alarm_th`, `alarm_armed`, `alarm_sign`,
`alarm_powerup`, 20 bytes; steps are RAM only) read through `UVH_ALARM_*`
hooks: the screens are not the same as the eleven functions (ohms shares
two, frequency has rate and period), so the alarm's table carries its own
screen list.


## The common page

Every function gets a page of its own or the **common page**: **Speed**,
**Beeper** and **Theme** on the first three keys, **PAGE 1/2** on the
fourth and **OPTIONS EXIT** on the last. **PAGE 1/2** cycles to page 2/2:
the **dBm reference** (volts screens only: the dBm maths is volts only) and
**ALARM** (screens with a threshold alarm; **OFF**, or the threshold with
**±** when both signs are watched) on F1/F2, F3 blank, **PAGE 2/2** fixed
on F4 and **OPTIONS EXIT** on F5. The reading stays on screen and keeps
updating.

A row can need something of the board to mean anything (`PANEL_NEED_VOLTS`
for the dBm reference, `PANEL_NEED_ALARM` for the alarm rows,
`PANEL_NEED_BIPOLAR` for the sign row): a row that does not apply is not
drawn, the rest close up on F1..F3 (`rail_row_index`), and the cursor steps
over empty keys. A page row whose target would have no content is not drawn
(`page_has_content`), so continuity and diode lose their PAGE row.

Each of those rows *names a setting* (uivalue.h), so the page is data: a
setting on it is a row of a table and no code at all. That is what makes
the framework cheap to extend - the same alarm that cost 2,744 bytes more
than a hand-written one, because it needed nine hooks, now needs none.

The Utility menu's **F5 key** setting is gone: F5 is always Options, so
there is no shortcut to choose. **SAVE KEY** is gone with it; a reading is
saved from the saved-readings screen (**RECORD** twice, then **F1**).

## Open questions

These are the decisions the framework needs before more functions use it.

1. ~~**What happens to the F5 shortcut?**~~ **Answered:** F5 is always
   **Options**, the common page carries SPEED, BEEPER, THEME and PAGE 1/2
   (dBm reference and alarm on page 2/2), and the Utility → F5 key setting
   is gone.
2. ~~**SAVE KEY and F5 both want the key.**~~ **Answered:** F5 does not
   save, so SAVE KEY is gone; a reading is saved from the saved-readings
   screen (RECORD twice, then F1).
3. ~~**Rows that cannot apply.**~~ **Answered:** a row carries `need`
   (`panel_row_t.need`: `PANEL_NEED_VOLTS`, `PANEL_NEED_AJACK`); a row that
   does not apply is not drawn and the cursor steps over it - the dBm
   reference on the non-volts screens.
4. ~~**Do the per-function settings persist?**~~ **Answered, then
   replaced:** per-function persistence works through the **settings
   record map** (`lib/app/settings_record.map`, issue #97), not fixed
   shelves. The old `app_t.pset[fn][slot]` array reserved 176 bytes on
   every record with no shipped user; it is removed. A field is allocated
   only when a feature exists, as bits or aligned bytes in `app_t.extra`,
   and lives in the same 256-byte store record (56 preference bytes plus
   the map's shared bytes; the record is 76 bytes today - 20 of them the
   threshold alarm - with 155 bytes of new-format space free, capped at 231
   bytes). `scripts/record-map.py --check` guards overlaps, bounds and the
   old 232-byte shelf layout.
5. ~~**How deep do the levels go?**~~ **Answered:** three is enough: the
   alarm's rail is the third level (F5 Options -> PAGE 2/2 -> ALARM) and its
   threshold, step and sign boxes sit on top of it.
6. ~~**The alarm feature's bespoke screens.**~~ **Answered:** they are on the
   framework now, as the alarm's rows and rail (`alarm.c`, `PAGE_ALARM`);
   its threshold's step grid and step ladder are `uivalue_choices()` and
   the box. The overflow rule (PAGE on the fourth key) was added for it.
7. ~~**The rail's empty rows.**~~ **Answered:** SPEED, BEEPER and THEME are
   `PANEL_SETTING` rows - the settings table (`lib/app/uivalue.c`) numbers
   the value, prints it and steps it - so they cost no hook at all.
8. ~~**The common page's rows are hooks.**~~ **Answered:** they are not: the
   common page's rows name settings (`PANEL_SETTING`), and the settings
   table's `off` - a field in `app_t` - is the "named app field" the
   question asked for.

## What the open features ask of it

The features in the upstream issues (58 to 72) are the ones the framework
has to carry, so here is what each one asks for and what it costs.

| Issue | What it wants | What the framework gives it |
| --- | --- | --- |
| 58 a chime when the reading settles | a switch, and a tolerance | a choice row (OFF/ON) and a number row |
| 59 the pitch follows the reading | a mode, and settings | a mode is the display side; its settings are rows |
| 60 a different tone for a negative reading | a switch | a choice row |
| 61 a live circuit warning | a switch | a choice row |
| 63 auto-hold re-arms itself | a switch | a choice row |
| 64 component binning | a target, a tolerance, two counters, and a PASS/FAIL display | two number rows (target, tolerance) and a mode for the display |
| 65 watts from a fixed voltage or load | a constant and a row in the power mode's settings | a number row in the power mode's own rail |
| 66 a logic-level readout | a family (1.8 V, 3.3 V, 5 V) and a badge | a choice row with the families in the modal; the badge is the display side |
| 67 a ghost-voltage warning | a switch | a choice row |
| 68 null the leads, and the wire length | a capture, and a gauge | a hook for the capture, a choice row for the gauge |
| 69 peak detect | a mode and a time | a mode; its settings are rows |
| 70 a configurable filter | a kind, a window, a number of samples | a choice row for the kind and the window (the modal shows them all), a number row for the samples |
| 71 dBV, dBu, more reference impedances | two more maths, four more impedances | the impedance list is a choice row's list; the maths is the display side |
| 72 custom scaling and your own unit | a multiplier, an offset, a unit | two number rows and a choice row for the unit (a short fixed list) |

Two things come out of that table.

**The menu axis and the display axis are different.** Most of these
features are a *mode*: PASS/FAIL, HIGH/LOW/FLOAT, the Geiger pitch, a
scaled reading. A mode changes what the big digits say, and that is the
same job MATH does today - it is not the menu's business. The framework
gives a mode its *settings* (its own rail, its own rows) and the mode
itself stays where MATH is. The panel is where a setting lives; the display
is where a reading becomes something else.

**The same menu with different code is cheap.** The component matcher on
ohms and on capacitance is one page with the same rows (target, tolerance),
because a `function`-scoped record-map field is indexed by `a->fn`: the
settings are per function for the cost of the bits allocated. What differs
between them is the *behaviour* -
which unit, which limits - and that is one hook, or one case in one switch.
So "the same menu, different code" costs one hook, not a second menu.

## Adding to it

[`developer-guide.md`](developer-guide.md) "Adding to the menu" is the
how-to: a setting on the common page, a row that is not a setting, a
function's own page, the keys the engine owns, and the tests. The rules a
row must keep - the box belongs to the key that opened it, the Range key is
the row's own key, a choice's number is not its value, a row says what it
needs, the accent is the highlight - are in [decisions.md](decisions.md).

## The files

| File | What |
| --- | --- |
| `lib/app/panel.h` | the model: rows, pages, the kinds, the API |
| `lib/app/panel.c` | the engine: the key handler, the values, the drawing, the pages that ship |
| `lib/app/uivalue.[ch]` | the settings table: a row is a setting everywhere (menu, page, SCPI) |
| `lib/app/menu.c`, `menu.h` | the Utility menu's labels and item order |
| `lib/ui/ui.c` | `screen_modal_pick`: the one modal, and the theme's accent |
| `test/test_panel/` | the engine's own tests (pages of their own, every kind; the keys; the dBm reference's box; the window) |
| `test/test_ui/` | the modal's drawing and the themes' highlight |
| `scenarios/panel.sim` | the current functions' page, in the simulator |
| `scenarios/panel-keys.sim` | the common page and its keys, in the simulator |
| `docs/decisions.md` | the rules the keys, the box and the themes keep |

The page table is a pointer, so a test can offer pages of its own and drive
every kind of row without the meter shipping a page that exists only to be
tested.