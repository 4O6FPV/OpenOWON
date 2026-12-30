/* See menu.h. */
#include "menu.h"
#include "clock.h"

#include <stdio.h>
#include <string.h>

#include "app.h"
#include "power.h"
#include "uivalue.h"

/* Not time-critical: size over speed (the meter build is -O2, and the image
 * must fit 18 bootloader packs; linker/app.ld). */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("Os")
#endif

const char *const menu_labels[MI_COUNT] = {
    [MI_BACKLIGHT] = "BACKLIGHT",
    [MI_DIM]       = "DIM AFTER",
    [MI_AUTO_OFF]  = "AUTO OFF",
    [MI_BEEPER]    = "BEEPER",
    [MI_BEEP_PITCH] = "BEEP PITCH",
    [MI_BEEP_VOL]  = "BEEP VOLUME",
    [MI_BEEP_STYLE] = "BEEP STYLE",
    [MI_BEEP_ATTACK] = "  ATTACK",
    [MI_BEEP_RELEASE] = "  RELEASE",
    [MI_BEEP_GLIDE] = "  GLIDE",
    [MI_BEEP_PATTERN] = "  PATTERN",
    [MI_CLICK_LEN] = "CLICK LENGTH",
    [MI_CLICK_VOL] = "CLICK VOLUME",
    [MI_THRESHOLD] = "CONT THRESHOLD",
    [MI_DIODE_TH]  = "DIODE THRESHOLD",
    [MI_BARGRAPH]  = "BAR GRAPH",
    [MI_DIGITS]    = "DIGITS",
    [MI_HIRES]     = "HI-RES",
    [MI_BATT_GAUGE] = "BATTERY GAUGE",
    [MI_LOWBATT_OFF] = "LOW BATT OFF",
    [MI_SPEED]     = "SPEED",
    [MI_TEMP_UNIT] = "TEMP UNIT",
    [MI_RTD_LEADS] = "PT100 LEADS",
    [MI_CJ_OFFSET] = "CJ OFFSET",
    [MI_DBM_REF]   = "dBm REFERENCE",
    [MI_DB_REF]    = "dB REFERENCE",
    [MI_DB_REF_FINE] = "  FINE",
    [MI_THEME]     = "THEME",
    [MI_WIFI]      = "WI-FI",
    [MI_WIFI_SETUP] = "WI-FI SETUP",
    [MI_BAUD]      = "BAUD",
    [MI_TERMINAL]  = "TERMINAL MODE",
    [MI_POWER_OFF] = "POWER OFF",
    [MI_DEFAULTS]  = "LOAD DEFAULTS",
    [MI_VERSION]   = "VERSION",
    [MI_MODEL]     = "MODEL",
    [MI_CLOCK]     = "CLOCK",
    [MI_SERIAL]    = "SERIAL NUM",
    [MI_SERIAL_SHOW] = "  SHOW",
    [MI_CAL]       = "CALIBRATION",
    [MI_BATTERY]   = "BATTERY",
    [MI_ALARM_ARMED]  = "ALARM",
    [MI_ALARM_THRESH] = "ALARM THRESHOLD",
    [MI_ALARM_STEP]   = "ALARM STEP",
    [MI_ALARM_SIGN]   = "ALARM SIGN",
    [MI_ALARM_PWR]    = "ALARM ARMED AT POWER UP",
};

const bool menu_divider[MI_COUNT] = {
    [MI_SPEED] = true, [MI_BEEPER] = true, [MI_WIFI] = true, [MI_ALARM_PWR] = true,
};

const uint16_t menu_dim_s[MENU_NDIM] = { 0, 60, 300, 900, 1800 };
const uint32_t menu_baud[MENU_NBAUD] = { 9600, 19200, 38400, 57600, 115200 };

/* Continuity threshold steps, ohms. Stock's default is 50 (prefs +0x14). */
const uint16_t menu_thresholds[MENU_NTHRESH] = { 5, 10, 20, 30, 50, 100, 200, 500, 1000 };
#define BACKLIGHT_MIN  10      /* the menu never turns the panel fully dark */
#define BACKLIGHT_STEP 10

/* SPEED (issue #70): stored codes, and the order the menu and F5 step in.
 * Declared in app.h; here because this file is built for size. */
const char *const app_speed_name[APP_NSPEED] = { "LOW", "MID", "HIGH", "VLO", "ULO" };
static const uint8_t speed_order[APP_NSPEED] = {
    APP_SPEED_ULO, APP_SPEED_VLO, APP_SPEED_LOW, APP_SPEED_MID, APP_SPEED_HIGH
};

uint8_t app_speed_step(uint8_t code, int dir, bool wrap)
{
    int i = 0;
    while (i < APP_NSPEED - 1 && speed_order[i] != code) i++;
    i += dir;
    if (wrap) i = (i % APP_NSPEED + APP_NSPEED) % APP_NSPEED;
    else i = i < 0 ? 0 : i >= APP_NSPEED ? APP_NSPEED - 1 : i;
    return speed_order[i];
}

int app_ad1_rate(const app_t *a)
{
    return a->rate <= APP_SPEED_HIGH ? a->rate : APP_SPEED_LOW;
}

uint32_t app_window_ms(const app_t *a)
{
    bool ac = a->fn == MEAS_ACV || a->fn == MEAS_ACI;
    if (ac && a->rate == APP_SPEED_LOW) return APP_AC_LOW_MS;   /* issue #77: R22 stays, */
    if (ac && a->rate == APP_SPEED_MID) return APP_AC_MID_MS;   /* the RMS sums are averaged */
    if (a->rate != APP_SPEED_VLO && a->rate != APP_SPEED_ULO) return 0;
    if (a->power) return 0;              /* B21: watts and integrals follow every V/I pair */
    switch (a->fn) {
    case MEAS_DCV: case MEAS_DCI: case MEAS_OHM2: case MEAS_OHM4: case MEAS_TEMP:
    case MEAS_ACV: case MEAS_ACI:
        return a->rate == APP_SPEED_VLO ? APP_VLO_MS : APP_ULO_MS;
    default:
        return 0;                        /* continuity, diode, capacitance, frequency: their own pace */
    }
}

void menu_value(const app_t *a, menu_item_t it, char *out, size_t cap)
{
    uivalue_text(a, it, out, cap);
}

void menu_adjust(app_t *a, menu_item_t it, int dir)
{
    uivalue_adjust(a, it, dir);
}

static void close_menu(app_t *a)
{
    a->menu_open = false;
    a->menu_armed = false;
    a->hash_valid = false;
}

bool menu_item_visible(const app_t *a, int item)
{
    /* The alarm's per-screen rows are on the panel's alarm page (F5 ->
     * More -> Alarm), not in the Utility menu; the power-up preference is
     * an overall setting and stays in Utility. */
    if (item >= MI_ALARM_ARMED && item <= MI_ALARM_SIGN) return false;
    if (item == MI_WIFI || item == MI_WIFI_SETUP) return a->link_seen;
    if (item == MI_AUTO_OFF || item == MI_LOWBATT_OFF || item == MI_POWER_OFF) {
        if (!a->p || !a->p->power_off) return false;     /* B48: a board that can */
        return item != MI_LOWBATT_OFF || app_cell_known(a);   /* a cell only on an XDM1241 */
    }
    return item >= 0 && item < MI_COUNT;
}

static void menu_move(app_t *a, int dir)
{
    for (int n = 0; n < MI_COUNT; n++) {              /* skip rows that don't apply */
        a->menu_sel = (a->menu_sel + MI_COUNT + dir) % MI_COUNT;
        if (menu_item_visible(a, a->menu_sel)) break;
    }
    a->menu_armed = false;
}

bool menu_key(app_t *a, app_key_t k)
{
    a->dirty = true;
    switch (k) {
    case KEY_UP: case KEY_F1:   menu_move(a, -1); return true;
    case KEY_DOWN: case KEY_F2: menu_move(a, +1); return true;
    /* + above -, as Item Up above Item Down (seen on the meter 2026-11-12) */
    case KEY_RIGHT: case KEY_F3: menu_adjust(a, (menu_item_t)a->menu_sel, +1); return true;
    case KEY_LEFT: case KEY_F4:  menu_adjust(a, (menu_item_t)a->menu_sel, -1); return true;
    case KEY_UTILITY: case KEY_F5: case KEY_RUNSTOP:     /* F5: EXIT */
        close_menu(a);
        return true;
    default:
        close_menu(a);                   /* a function key: leave and do its job */
        return false;
    }
}
