/* Every Utility setting by a stable name (B42), so a remote front end can
 * list, read and set them without knowing the menu. Over SCPI:
 *   SYST:SETT:LIST?        name|type|value|text|options;...  (one line)
 *   SYST:SETT? <name>      value,text
 *   SYST:SETT <name>,<v>   set; -222 out of range, -221 read-only
 * type: B bool, E enum (options: texts by index, '/'-separated), I int
 * (options: min/max/step), T read-only text, A action (any value runs it).
 * Values are what the setting stores: indexes for enums, the menu's units
 * for ints (0.1 V, 0.1 C, mOhm, Hz, ms, %, 0.01 dBm). Texts are menu_value's.
 * Utility rows that edit another row's setting (dB REFERENCE's FINE) have
 * no entry of their own.
 *
 * The settings themselves are described once, in uivalue.c; this is only the
 * SCPI registry's names and their order (the order is part of the wire
 * format, so it is fixed).
 */
#ifndef APP_SETREG_H
#define APP_SETREG_H

#include <stdbool.h>
#include <stddef.h>

#include "menu.h"
#include "uivalue.h"

typedef uv_type_t sr_type_t;

#define SR_BOOL   UV_BOOL
#define SR_ENUM   UV_ENUM
#define SR_INT    UV_INT
#define SR_TEXT   UV_TEXT
#define SR_ACTION UV_ACTION

/* A row of the table: the same struct the Utility menu reads. */
typedef uivalue_t sr_def_t;

struct app;

int             setreg_count(void);
const sr_def_t *setreg_def(int i);
const sr_def_t *setreg_find(const char *name);
/* False where the named setting has no meaning on the screen on show (the
 * four per-screen alarm settings on continuity and diode). */
bool            setreg_available(const struct app *a, const sr_def_t *d);
int             setreg_get(const struct app *a, const sr_def_t *d);
void            setreg_text(const struct app *a, const sr_def_t *d, char *out, size_t cap);
/* 0, or -222 (out of range), -221 (read-only). */
int             setreg_set(struct app *a, const sr_def_t *d, int v);
size_t          setreg_options(const struct app *a, const sr_def_t *d, char *out, size_t cap);

#endif
