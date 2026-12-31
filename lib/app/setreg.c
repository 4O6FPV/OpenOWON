/* See setreg.h: the Utility settings by a stable name, for SCPI (B42).
 *
 * The settings themselves are described once, in uivalue.c. This file only
 * maps them to the SCPI names, in the order the registry has always had:
 * that order is part of the wire format (SYST:SETT:LIST?), so it is fixed
 * here rather than taken from the menu's order. */
#include "setreg.h"

#include <string.h>

#include "alarm.h"
#include "app.h"

/* The registry's order: the menu item of each named setting. */
static const uint8_t order[] = {
    MI_BACKLIGHT, MI_DIM, MI_AUTO_OFF, MI_THEME, MI_BARGRAPH, MI_DIGITS, MI_HIRES,
    MI_BATT_GAUGE, MI_LOWBATT_OFF, MI_SPEED, MI_THRESHOLD, MI_DIODE_TH,
    MI_TEMP_UNIT, MI_CJ_OFFSET, MI_RTD_LEADS, MI_DBM_REF, MI_DB_REF, MI_BEEPER,
    MI_BEEP_PITCH, MI_BEEP_VOL, MI_BEEP_STYLE, MI_BEEP_ATTACK, MI_BEEP_RELEASE,
    MI_BEEP_GLIDE, MI_BEEP_PATTERN, MI_CLICK_LEN, MI_CLICK_VOL, MI_WIFI, MI_WIFI_SETUP,
    MI_BAUD, MI_TERMINAL, MI_POWER_OFF, MI_DEFAULTS, MI_VERSION, MI_MODEL, MI_CLOCK,
    MI_SERIAL, MI_CAL, MI_BATTERY, MI_SERIAL_SHOW,
    /* appended: the threshold alarm, about the screen on show */
    MI_ALARM_ARMED, MI_ALARM_THRESH, MI_ALARM_STEP, MI_ALARM_SIGN, MI_ALARM_PWR,
};
#define NORDER (int)(sizeof order / sizeof order[0])

int setreg_count(void) { return NORDER; }

const sr_def_t *setreg_def(int i)
{
    return (i >= 0 && i < NORDER) ? &uivalues[order[i]] : NULL;
}

const sr_def_t *setreg_find(const char *name)
{
    if (!name) return NULL;
    for (int i = 0; i < NORDER; i++) {
        const sr_def_t *d = &uivalues[order[i]];
        if (strcmp(d->name, name) == 0) return d;
    }
    return NULL;
}

bool setreg_available(const app_t *a, const sr_def_t *d)
{
    if (!d) return false;
    /* the per-screen alarm rows need a screen with an alarm; alarm_powerup
     * is a whole-meter setting and stays available everywhere */
    if (d->hook >= UVH_ALARM_ARMED && d->hook <= UVH_ALARM_SIGN)
        return alarm_has(a);
    return true;
}

int setreg_get(const app_t *a, const sr_def_t *d)
{
    return d ? uivalue_get(a, d->item) : 0;
}

void setreg_text(const app_t *a, const sr_def_t *d, char *out, size_t cap)
{
    if (!d) { if (cap) out[0] = 0; return; }
    uivalue_text(a, d->item, out, cap);
}

int setreg_set(app_t *a, const sr_def_t *d, int v)
{
    return d ? uivalue_set(a, d->item, v) : SCPI_E_PARAM;
}

size_t setreg_options(const app_t *a, const sr_def_t *d, char *out, size_t cap)
{
    if (!d) { if (cap) out[0] = 0; return 0; }
    return uivalue_options(a, d->item, out, cap);
}
