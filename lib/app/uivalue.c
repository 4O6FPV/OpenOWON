/* See uivalue.h: the settings, described once. */
#include "uivalue.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "app.h"
#include "clock.h"
#include "power.h"
#include "sound.h"
#include "ucal.h"

/* Not time-critical: size over speed (the meter build is -O2, and the image
 * must fit 18 bootloader packs; linker/app.ld). */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("Os")
#endif

/* ---- the choice lists ------------------------------------------------------ */

/* The lists the settings share. */
static const char *const uv_onoff[] = { "OFF", "ON" };
static const char *const uv_gauge[] = { "AUTO", "ON", "OFF" };
static const char *const uv_f5[] = { "SPEED", "BEEPER", "THEME", "OFF" };
static const char *const uv_tunit[] = { "\xC2\xB0" "C", "\xC2\xB0" "F", "K" };
static const char *const uv_digits[] = { "STOCK", "FIXED" };
static const char *const uv_hires[] = { "OFF", "DC V" };

/* ---- the rows that need real behaviour ------------------------------------- */

/* The rows whose text comes from the board, or is computed. */
static void uv_text_model(const app_t *a, char *out, size_t cap)
{
    const platform_t *p = a->p;
    snprintf(out, cap, "%s", p->model && p->model[0] ? p->model : "UNKNOWN");
}

static void uv_text_clock(const app_t *a, char *out, size_t cap)
{
    const platform_t *p = a->p;
    uint32_t t = p->clock_now ? p->clock_now() : 0;
    if (!p->clock_now) snprintf(out, cap, "NONE");
    else if (!t) snprintf(out, cap, "NOT SET");
    else { char b[24]; clock_fmt(b, sizeof b, t, ' '); snprintf(out, cap, "%.16s", b); }
}

static void uv_text_serial(const app_t *a, char *out, size_t cap)
{
    const platform_t *p = a->p;
    const char *s = p->serial_number ? p->serial_number : "-";
    size_t n = strlen(s);
    if (a->serial_show == APP_SERIAL_HIDDEN) s = "HIDDEN";
    else if (a->serial_show == APP_SERIAL_LAST4 && n > 4) { snprintf(out, cap, "****%s", s + n - 4); return; }
    snprintf(out, cap, "%s", s);
}

static void uv_text_cal(const app_t *a, char *out, size_t cap)
{
    const platform_t *p = a->p;
    int bad = p->cal_status ? p->cal_status() : -1;
    int user = ucal_count(&a->ucal);           /* B31 */
    if (bad == 0 && user) snprintf(out, cap, "FACTORY + USER %d >", user);
    else if (bad == 0) snprintf(out, cap, "FACTORY >");
    else if (bad > 0) snprintf(out, cap, "%s %d BAD >", meas_cal_validate(p->cal) ? "FACTORY" : "UNITY", bad);
    else snprintf(out, cap, "UNKNOWN >");
}

static void uv_text_battery(const app_t *a, char *out, size_t cap)
{
    const platform_t *p = a->p;
    int mv = p->battery_mv ? p->battery_mv() : -1;
    if (mv < 0) snprintf(out, cap, "NOT MEASURED");
    else if (app_battery_none(a, mv))            /* issue #1 */
        snprintf(out, cap, "NONE  %d.%02d V", mv / 1000, (mv % 1000) / 10);
    else snprintf(out, cap, "%d.%02d V  %d%%", mv / 1000, (mv % 1000) / 10, app_battery_pct(mv));
}

static void uv_text_wifi(const app_t *a, char *out, size_t cap)
{
    snprintf(out, cap, "%s >", a->wifi.state[0] ? a->wifi.state : "NO LINK");
}

/* An action waiting for its second press (only the row under the cursor). */
static bool uv_armed(const app_t *a, int item) { return a->menu_armed && a->menu_sel == item; }

static void uv_text_power_off(const app_t *a, char *out, size_t cap)
{
    snprintf(out, cap, "%s", uv_armed(a, MI_POWER_OFF) ? "Press > again"
                             : a->pwr.st == PWR_FAILED ? "FAILED >" : ">");
}

static void uv_text_defaults(const app_t *a, char *out, size_t cap)
{
    snprintf(out, cap, "%s", uv_armed(a, MI_DEFAULTS) ? "Press > again" : ">");
}

/* The rows a press changes in their own way. Each returns true when the
 * value changed, so the caller knows to push the preferences back. */
static int uv_adj_sound(app_t *a, int dir, int aux)
{
    sound_step(&a->snd, aux, dir);
    app_sound(a, aux == 3 ? SND_CLICK : SND_TEST);
    return 1;
}

static int uv_adj_pitch(app_t *a, int dir, int aux)
{
    (void)aux;
    a->snd.pitch_hz = sound_pitch_step(sound_pitch(&a->snd), dir);
    app_sound(a, SND_TEST);
    return 1;
}

static int uv_adj_threshold(app_t *a, int dir, int aux)
{
    (void)aux;
    uint16_t v = a->cont_threshold;
    if (dir > 0) {
        for (int i = 0; i < MENU_NTHRESH; i++) if (menu_thresholds[i] > v) { v = menu_thresholds[i]; break; }
    } else {
        for (int i = MENU_NTHRESH - 1; i >= 0; i--) if (menu_thresholds[i] < v) { v = menu_thresholds[i]; break; }
    }
    a->cont_threshold = v;
    return 1;
}

static int uv_adj_speed(app_t *a, int dir, int aux)
{
    (void)aux;
    a->rate = app_speed_step(a->rate, dir, false);   /* ULO .. HIGH (issue #70) */
    return 1;
}

static int uv_adj_style(app_t *a, int dir, int aux)
{   /* through the menu's order, CUSTOM last */
    (void)aux;
    int i = 0;
    while (i < SND_NSTYLE && snd_style_order[i] != a->snd.style) i++;
    sound_style(&a->snd, snd_style_order[(i + SND_NSTYLE + dir) % SND_NSTYLE]);
    app_sound(a, SND_TEST);
    return 1;
}

static int uv_adj_power_off(app_t *a, int dir, int aux)
{                                   /* B48 */
    (void)aux;
    if (dir < 0) { a->menu_armed = false; return 0; }
    if (!a->menu_armed) { a->menu_armed = true; return 0; }
    a->menu_armed = false;
    pwr_request(&a->pwr);
    return 1;
}

static int uv_adj_defaults(app_t *a, int dir, int aux)
{
    (void)aux;
    if (dir < 0) { a->menu_armed = false; return 0; }
    if (!a->menu_armed) { a->menu_armed = true; return 0; }
    a->menu_armed = false;
    app_factory_defaults(a);
    return 1;
}

static int uv_adj_wifi(app_t *a, int dir, int aux)
{                                   /* B42: open the Wi-Fi page */
    (void)aux;
    if (dir > 0) { a->wifi_page = true; a->hash_valid = false; }
    return 1;
}

static int uv_adj_cal(app_t *a, int dir, int aux)
{                                   /* B32: open the page */
    (void)aux;
    if (dir > 0) { a->cal_page = true; a->cal_sel = 0; a->hash_valid = false; }
    return 1;
}

/* ---- the table -------------------------------------------------------------- */

/* The settings, in the Utility menu's order. `off` is where the value lives:
 * an offset into app_t, or into the sound settings (UVF_SND). */
const uivalue_t uivalues[MI_COUNT] = {
    [MI_BACKLIGHT] = { .name = "backlight", .off = offsetof(app_t, backlight_pct), .press = 10,
                       .min = 10, .max = 100, .step = 10, .type = UV_INT, .fmt = UVF_PCT,
                       .mode = UVM_CLAMP, .flags = UVF_SNAP, .width = 1, .item = MI_BACKLIGHT },
    [MI_DIM] = { .name = "dim", .tab = menu_dim_s, .off = offsetof(app_t, dim_idx), .press = 1,
                  .min = 0, .max = MENU_NDIM - 1, .step = 1, .type = UV_ENUM, .fmt = UVF_MIN16,
                  .mode = UVM_CLAMP, .width = 1, .ntab = MENU_NDIM, .item = MI_DIM },
    [MI_AUTO_OFF] = { .name = "auto_off", .tab = pwr_auto_min, .off = offsetof(app_t, auto_off_idx),
                      .press = 1, .min = 0, .max = PWR_NAUTO - 1, .step = 1, .type = UV_ENUM,
                      .fmt = UVF_MIN8, .mode = UVM_CLAMP, .width = 1, .ntab = PWR_NAUTO,
                      .item = MI_AUTO_OFF },
    [MI_THEME] = { .name = "theme", .off = offsetof(app_t, theme_idx), .press = 1,
                   .min = 0, .max = APP_NTHEMES - 1, .step = 1, .type = UV_ENUM, .fmt = UVF_THEME,
                   .mode = UVM_WRAP, .width = 4, .ntab = APP_NTHEMES, .item = MI_THEME },
    [MI_BARGRAPH] = { .name = "bargraph", .tab = app_bar_name, .off = offsetof(app_t, bargraph),
                      .press = 1, .min = 0, .max = APP_NBAR - 1, .step = 1, .type = UV_ENUM,
                      .fmt = UVF_NAMES, .mode = UVM_WRAP, .width = 1, .ntab = APP_NBAR,
                      .item = MI_BARGRAPH },
    [MI_DIGITS] = { .name = "fixed_digits", .tab = uv_digits, .off = offsetof(app_t, fixed_digits),
                    .press = 1, .min = 0, .max = 1, .step = 1, .type = UV_BOOL, .fmt = UVF_NAMES,
                    .mode = UVM_TOGGLE, .width = 1, .ntab = 2, .item = MI_DIGITS },
    [MI_HIRES] = { .name = "hires", .tab = uv_hires, .off = offsetof(app_t, hires), .press = 1,
                   .min = 0, .max = 1, .step = 1, .type = UV_BOOL, .fmt = UVF_NAMES,
                   .mode = UVM_TOGGLE, .width = 1, .ntab = 2, .item = MI_HIRES },
    [MI_BATT_GAUGE] = { .name = "batt_gauge", .tab = uv_gauge, .off = offsetof(app_t, batt_gauge),
                        .press = 1, .min = 0, .max = APP_NGAUGE - 1, .step = 1, .type = UV_ENUM,
                        .fmt = UVF_NAMES, .mode = UVM_WRAP, .width = 1, .ntab = APP_NGAUGE,
                        .item = MI_BATT_GAUGE },
    [MI_LOWBATT_OFF] = { .name = "low_batt_off", .tab = uv_onoff, .off = offsetof(app_t, low_batt_off),
                         .press = 1, .min = 0, .max = 1, .step = 1, .type = UV_BOOL, .fmt = UVF_NAMES,
                         .mode = UVM_TOGGLE, .width = 1, .ntab = 2, .item = MI_LOWBATT_OFF },
    [MI_SPEED] = { .name = "speed", .tab = app_speed_name, .off = offsetof(app_t, rate), .press = 1,
                   .min = 0, .max = APP_NSPEED - 1, .step = 1, .type = UV_ENUM, .fmt = UVF_NAMES,
                   .mode = UVM_SPECIAL, .adjust = uv_adj_speed, .width = 1, .ntab = APP_NSPEED,
                   .item = MI_SPEED },
    [MI_F5_KEY] = { .name = "f5_key", .tab = uv_f5, .off = offsetof(app_t, f5_key), .press = 1,
                    .min = 0, .max = F5_N - 1, .step = 1, .type = UV_ENUM, .fmt = UVF_NAMES,
                    .mode = UVM_WRAP, .width = 4, .ntab = F5_N, .item = MI_F5_KEY },
    [MI_THRESHOLD] = { .name = "cont_threshold", .off = offsetof(app_t, cont_threshold), .press = 1,
                       .min = 1, .max = 1000, .step = 1, .type = UV_INT, .fmt = UVF_OHM,
                       .mode = UVM_SPECIAL, .adjust = uv_adj_threshold, .width = 2,
                       .item = MI_THRESHOLD },
    [MI_DIODE_TH] = { .name = "diode_threshold", .off = offsetof(app_t, diode_th_dv), .press = 1,
                      .min = APP_DIODE_TH_MIN, .max = APP_DIODE_TH_MAX, .step = 1, .type = UV_INT,
                      .fmt = UVF_DEC1_V, .mode = UVM_CLAMP, .width = 1, .item = MI_DIODE_TH },
    [MI_TEMP_UNIT] = { .name = "temp_unit", .tab = uv_tunit, .off = offsetof(app_t, temp_unit),
                       .press = 1, .min = 0, .max = 2, .step = 1, .type = UV_ENUM, .fmt = UVF_NAMES,
                       .mode = UVM_WRAP, .width = 4, .ntab = 3, .item = MI_TEMP_UNIT },
    [MI_RTD_LEADS] = { .name = "rtd_leads", .off = offsetof(app_t, rtd_lead_mohm),
                       .press = APP_RTD_LEAD_STEP, .min = 0, .max = APP_RTD_LEAD_MAX_MOHM,
                       .step = APP_RTD_LEAD_STEP, .type = UV_INT, .fmt = UVF_DEC2_OHM,
                       .mode = UVM_CLAMP, .width = 2, .item = MI_RTD_LEADS },
    [MI_CJ_OFFSET] = { .name = "cj_offset", .off = offsetof(app_t, cj_offset_dc), .press = 1,
                       .min = -APP_CJ_OFFSET_MAX, .max = APP_CJ_OFFSET_MAX, .step = 1, .type = UV_INT,
                       .fmt = UVF_DEC1_C, .mode = UVM_CLAMP, .width = 1, .sgn = 1,
                       .item = MI_CJ_OFFSET },
    [MI_DBM_REF] = { .name = "dbm_ref", .tab = meas_dbm_rref, .off = offsetof(app_t, rref_idx),
                     .press = 1, .min = 0, .max = MEAS_NRREF - 1, .step = 1, .type = UV_ENUM,
                     .fmt = UVF_OHM16, .mode = UVM_CLAMP, .width = 4, .ntab = MEAS_NRREF,
                     .item = MI_DBM_REF },
    [MI_DB_REF] = { .name = "db_ref", .off = offsetof(app_t, db_ref_centi), .press = 100,
                    .min = -APP_DB_REF_MAX_CENTI, .max = APP_DB_REF_MAX_CENTI, .step = 1,
                    .type = UV_INT, .fmt = UVF_DEC2_DBM, .mode = UVM_CLAMP, .width = 4, .sgn = 1,
                    .item = MI_DB_REF },
    [MI_DB_REF_FINE] = { .off = offsetof(app_t, db_ref_centi), .press = 1,
                         .min = -APP_DB_REF_MAX_CENTI, .max = APP_DB_REF_MAX_CENTI, .step = 1,
                         .type = UV_INT, .fmt = UVF_DEC2_DBM, .mode = UVM_CLAMP, .width = 4, .sgn = 1,
                         .item = MI_DB_REF_FINE },
    [MI_BEEPER] = { .name = "beeper", .tab = uv_onoff, .off = offsetof(app_t, beeper), .press = 1,
                    .min = 0, .max = 1, .step = 1, .type = UV_BOOL, .fmt = UVF_NAMES,
                    .mode = UVM_TOGGLE, .width = 1, .ntab = 2, .item = MI_BEEPER },
    [MI_BEEP_PITCH] = { .name = "beep_pitch", .off = offsetof(sound_t, pitch_hz), .press = 10,
                        .min = SND_PITCH_MIN, .max = SND_PITCH_MAX, .step = 10, .type = UV_INT,
                        .fmt = UVF_HZ, .mode = UVM_SPECIAL, .adjust = uv_adj_pitch,
                        .flags = UVF_SND, .width = 2, .item = MI_BEEP_PITCH },
    [MI_BEEP_VOL] = { .name = "beep_volume", .off = offsetof(sound_t, volume),
                      .press = SND_VOL_STEP, .min = SND_VOL_MIN, .max = 100, .step = SND_VOL_STEP,
                      .type = UV_INT, .fmt = UVF_PCT, .mode = UVM_CLAMP,
                      .flags = UVF_SOUND | UVF_SND, .width = 1, .aux = SND_TEST, .item = MI_BEEP_VOL },
    [MI_BEEP_STYLE] = { .name = "beep_style", .tab = snd_style_name, .off = offsetof(sound_t, style),
                        .press = 1, .min = 0, .max = SND_NSTYLE - 1, .step = 1, .type = UV_ENUM,
                        .fmt = UVF_NAMES, .mode = UVM_SPECIAL, .adjust = uv_adj_style,
                        .flags = UVF_SND | UVF_STYLE, .width = 4, .ntab = SND_NSTYLE,
                        .item = MI_BEEP_STYLE },
    [MI_BEEP_ATTACK] = { .name = "beep_attack", .off = offsetof(sound_t, attack_ms), .press = 1,
                         .min = 0, .max = 50, .step = 1, .type = UV_INT, .fmt = UVF_MS,
                         .mode = UVM_SPECIAL, .adjust = uv_adj_sound,
                         .flags = UVF_SND | UVF_CUSTOM, .width = 1, .aux = 0, .item = MI_BEEP_ATTACK },
    [MI_BEEP_RELEASE] = { .name = "beep_release", .off = offsetof(sound_t, release_ms), .press = 1,
                          .min = 0, .max = 300, .step = 1, .type = UV_INT, .fmt = UVF_MS,
                          .mode = UVM_SPECIAL, .adjust = uv_adj_sound,
                          .flags = UVF_SND | UVF_CUSTOM, .width = 2, .aux = 1, .item = MI_BEEP_RELEASE },
    [MI_BEEP_GLIDE] = { .name = "beep_glide", .off = offsetof(sound_t, glide_pct), .press = 1,
                        .min = -50, .max = 50, .step = 1, .type = UV_INT, .fmt = UVF_PCTSIGN,
                        .mode = UVM_SPECIAL, .adjust = uv_adj_sound,
                        .flags = UVF_SND | UVF_CUSTOM, .width = 1, .sgn = 1, .aux = 2,
                        .item = MI_BEEP_GLIDE },
    [MI_BEEP_PATTERN] = { .name = "beep_pattern", .tab = snd_pat_name,
                          .off = offsetof(sound_t, pattern), .press = 1, .min = 0, .max = SND_NPAT - 1,
                          .step = 1, .type = UV_ENUM, .fmt = UVF_NAMES, .mode = UVM_SPECIAL,
                          .adjust = uv_adj_sound, .flags = UVF_SND | UVF_CUSTOM, .width = 4,
                          .ntab = SND_NPAT, .aux = 4, .item = MI_BEEP_PATTERN },
    [MI_CLICK_LEN] = { .name = "click_len", .off = offsetof(sound_t, click_ms), .press = 1,
                       .min = 10, .max = 80, .step = 1, .type = UV_INT, .fmt = UVF_MS,
                       .mode = UVM_SPECIAL, .adjust = uv_adj_sound, .flags = UVF_SND, .width = 1,
                       .aux = 3, .item = MI_CLICK_LEN },
    [MI_CLICK_VOL] = { .name = "click_volume", .off = offsetof(sound_t, click_vol),
                       .press = SND_VOL_STEP, .min = 0, .max = 100, .step = SND_VOL_STEP,
                       .type = UV_INT, .fmt = UVF_PCTOFF, .mode = UVM_CLAMP,
                       .flags = UVF_SOUND | UVF_SND | UVF_MIN10, .width = 1, .aux = SND_CLICK,
                       .item = MI_CLICK_VOL },
    [MI_WIFI] = { .name = "wifi", .tab = uv_onoff, .off = offsetof(app_t, wifi_on), .press = 1,
                   .min = 0, .max = 1, .step = 1, .type = UV_BOOL, .fmt = UVF_NAMES,
                   .mode = UVM_TOGGLE, .width = 1, .ntab = 2, .item = MI_WIFI },
    [MI_WIFI_SETUP] = { .name = "wifi_setup", .text = uv_text_wifi, .press = 1, .min = 0, .max = 1,
                        .step = 1, .type = UV_ACTION, .fmt = UVF_SPECIAL, .mode = UVM_SPECIAL,
                        .adjust = uv_adj_wifi, .item = MI_WIFI_SETUP },
    [MI_BAUD] = { .name = "baud", .tab = menu_baud, .off = offsetof(app_t, baud_idx), .press = 1,
                  .min = 0, .max = MENU_NBAUD - 1, .step = 1, .type = UV_ENUM, .fmt = UVF_NUMS32,
                  .mode = UVM_CLAMP, .width = 1, .ntab = MENU_NBAUD, .item = MI_BAUD },
    [MI_TERMINAL] = { .name = "terminal", .tab = uv_onoff, .off = offsetof(app_t, terminal),
                      .press = 1, .min = 0, .max = 1, .step = 1, .type = UV_BOOL, .fmt = UVF_NAMES,
                      .mode = UVM_TOGGLE, .width = 1, .ntab = 2, .item = MI_TERMINAL },
    [MI_POWER_OFF] = { .name = "power_off", .text = uv_text_power_off, .press = 1, .min = 0, .max = 1,
                       .step = 1, .type = UV_ACTION, .fmt = UVF_SPECIAL, .mode = UVM_SPECIAL,
                       .adjust = uv_adj_power_off, .item = MI_POWER_OFF },
    [MI_DEFAULTS] = { .name = "defaults", .text = uv_text_defaults, .press = 1, .min = 0, .max = 1,
                      .step = 1, .type = UV_ACTION, .fmt = UVF_SPECIAL, .mode = UVM_SPECIAL,
                      .adjust = uv_adj_defaults, .item = MI_DEFAULTS },
    [MI_VERSION] = { .name = "version", .tab = APP_VERSION, .min = 0, .max = 0, .step = 0,
                      .type = UV_TEXT, .fmt = UVF_CONST, .mode = UVM_NONE, .item = MI_VERSION },
    [MI_MODEL] = { .name = "model", .text = uv_text_model, .min = 0, .max = 0, .step = 0,
                    .type = UV_TEXT, .fmt = UVF_SPECIAL, .mode = UVM_NONE, .item = MI_MODEL },
    [MI_CLOCK] = { .name = "clock", .text = uv_text_clock, .min = 0, .max = 0, .step = 0,
                   .type = UV_TEXT, .fmt = UVF_SPECIAL, .mode = UVM_NONE, .item = MI_CLOCK },
    [MI_SERIAL] = { .name = "serial", .text = uv_text_serial, .min = 0, .max = 0, .step = 0,
                    .type = UV_TEXT, .fmt = UVF_SPECIAL, .mode = UVM_NONE, .item = MI_SERIAL },
    [MI_SERIAL_SHOW] = { .name = "serial_show", .tab = app_serial_show,
                         .off = offsetof(app_t, serial_show), .press = 1, .min = 0,
                         .max = APP_NSERIAL - 1, .step = 1, .type = UV_ENUM, .fmt = UVF_NAMES,
                         .mode = UVM_WRAP, .width = 1, .ntab = APP_NSERIAL, .item = MI_SERIAL_SHOW },
    [MI_CAL] = { .name = "cal", .text = uv_text_cal, .press = 1, .min = 0, .max = 0, .step = 0,
                 .type = UV_TEXT, .fmt = UVF_SPECIAL, .mode = UVM_SPECIAL, .adjust = uv_adj_cal,
                 .item = MI_CAL },
    [MI_BATTERY] = { .name = "battery", .text = uv_text_battery, .min = 0, .max = 0, .step = 0,
                     .type = UV_TEXT, .fmt = UVF_SPECIAL, .mode = UVM_NONE, .item = MI_BATTERY },
};

/* ---- the value -------------------------------------------------------------- */

/* The value of a row, as a number. */
static int uv_raw(const app_t *a, const uivalue_t *u)
{
    const uint8_t *p = (u->flags & UVF_SND) ? (const uint8_t *)&a->snd : (const uint8_t *)a;
    switch (u->width) {
    case 1: return u->sgn ? (int)*(const int8_t *)(p + u->off) : (int)p[u->off];
    case 2: { uint16_t v; memcpy(&v, p + u->off, 2); return u->sgn ? (int)(int16_t)v : (int)v; }
    default: { int32_t v; memcpy(&v, p + u->off, 4); return (int)v; }
    }
}

static void uv_write(app_t *a, const uivalue_t *u, int v)
{
    uint8_t *p = (u->flags & UVF_SND) ? (uint8_t *)&a->snd : (uint8_t *)a;
    switch (u->width) {
    case 1: p[u->off] = (uint8_t)v; break;
    case 2: { uint16_t w = (uint16_t)v; memcpy(p + u->off, &w, 2); break; }
    default: { int32_t w = (int32_t)v; memcpy(p + u->off, &w, 4); break; }
    }
}

int uivalue_get(const app_t *a, int item)
{
    const uivalue_t *u = &uivalues[item];
    if (u->type == UV_TEXT || u->type == UV_ACTION) return 0;
    return uv_raw(a, u);
}

/* ---- the text --------------------------------------------------------------- */

void uivalue_text_of(const app_t *a, int item, int value, char *out, size_t cap)
{
    const uivalue_t *u = &uivalues[item];
    out[0] = 0;
    switch (u->fmt) {
    case UVF_NAMES: {
        const char *const *n = (const char *const *)u->tab;
        int i = value < 0 ? 0 : (value >= u->ntab ? u->ntab - 1 : value);
        snprintf(out, cap, "%s", n[i]);
        break;
    }
    case UVF_NUMS16: {
        const uint16_t *v = (const uint16_t *)u->tab;
        int i = value < 0 ? 0 : (value >= u->ntab ? u->ntab - 1 : value);
        snprintf(out, cap, "%u", v[i]);
        break;
    }
    case UVF_NUMS32: {
        const uint32_t *v = (const uint32_t *)u->tab;
        int i = value < 0 ? 0 : (value >= u->ntab ? u->ntab - 1 : value);
        snprintf(out, cap, "%lu", (unsigned long)v[i]);
        break;
    }
    case UVF_PCT:    snprintf(out, cap, "%u%%", (unsigned)value); break;
    case UVF_PCTOFF: snprintf(out, cap, value ? "%u%%" : "OFF", (unsigned)value); break;
    case UVF_PCTSIGN:
        snprintf(out, cap, value ? "%+d%%" : "OFF", value);
        break;
    case UVF_MS:     snprintf(out, cap, "%u ms", (unsigned)value); break;
    case UVF_HZ:     snprintf(out, cap, "%u Hz", (unsigned)value); break;
    case UVF_OHM:    snprintf(out, cap, "%u \xCE\xA9", (unsigned)value); break;
    case UVF_OHM16: {
        const uint16_t *v = (const uint16_t *)u->tab;
        int i = value < 0 ? 0 : (value >= u->ntab ? u->ntab - 1 : value);
        snprintf(out, cap, "%u \xCE\xA9", v[i]);
        break;
    }
    case UVF_DEC1_V: snprintf(out, cap, "%u.%u V", (unsigned)value / 10u, (unsigned)value % 10u); break;
    case UVF_DEC1_C: {
        int av = value < 0 ? -value : value;
        snprintf(out, cap, "%s%d.%d \xC2\xB0" "C", value < 0 ? "-" : "+", av / 10, av % 10);
        break;
    }
    case UVF_DEC2_OHM:
        snprintf(out, cap, "%u.%02u \xCE\xA9", (unsigned)value / 1000u,
                 ((unsigned)value % 1000u) / 10u);
        break;
    case UVF_DEC2_DBM: {
        int av = value < 0 ? -value : value;
        snprintf(out, cap, "%s%d.%02d dBm", value < 0 ? "-" : "", av / 100, av % 100);
        break;
    }
    case UVF_THEME: {
        int i = value < 0 ? 0 : (value >= APP_NTHEMES ? APP_NTHEMES - 1 : value);
        snprintf(out, cap, "%s", app_themes[i]->name);
        break;
    }
    case UVF_MIN16: {
        const uint16_t *v = (const uint16_t *)u->tab;
        int i = value < 0 ? 0 : (value >= u->ntab ? u->ntab - 1 : value);
        if (!v[i]) snprintf(out, cap, "NEVER");
        else snprintf(out, cap, "%u min", v[i] / 60u);
        break;
    }
    case UVF_MIN8: {
        const uint8_t *v = (const uint8_t *)u->tab;
        int i = value < 0 ? 0 : (value >= u->ntab ? u->ntab - 1 : value);
        if (!v[i]) snprintf(out, cap, "NEVER");
        else snprintf(out, cap, "%u min", v[i]);
        break;
    }
    case UVF_CONST: snprintf(out, cap, "%s", (const char *)u->tab); break;
    default: if (u->text) u->text(a, out, cap); break;
    }
}

void uivalue_text(const app_t *a, int item, char *out, size_t cap)
{
    uivalue_text_of(a, item, uivalue_get(a, item), out, cap);
}

/* ---- changing the value ----------------------------------------------------- */

void uivalue_adjust(app_t *a, int item, int dir)
{
    const uivalue_t *u = &uivalues[item];
    dir = dir > 0 ? 1 : -1;
    switch (u->mode) {
    case UVM_NONE:
        return;
    case UVM_SPECIAL:
        if (u->adjust && u->adjust(a, dir, u->aux)) app_apply_prefs(a);
        return;
    case UVM_TOGGLE:
        uv_write(a, u, uivalue_get(a, item) ? 0 : 1);
        break;
    case UVM_WRAP: {
        int span = u->max - u->min + 1;
        int v = uivalue_get(a, item) + dir * (u->press ? u->press : 1);
        while (v > u->max) v -= span;
        while (v < u->min) v += span;
        uv_write(a, u, v);
        break;
    }
    default: {
        int press = u->press ? u->press : 1;
        int v = uivalue_get(a, item) + dir * press;
        if (v < u->min) v = u->min;
        if (v > u->max) v = u->max;
        if (u->flags & UVF_SNAP) v = (v / press) * press;
        uv_write(a, u, v);
        break;
    }
    }
    if (u->flags & UVF_SOUND) app_sound(a, (snd_event_t)u->aux);
    app_apply_prefs(a);
}

/* ---- setting the value (SCPI) ----------------------------------------------- */

int uivalue_set(app_t *a, int item, int v)
{
    const uivalue_t *u = &uivalues[item];
    if (u->type == UV_TEXT) return SCPI_E_SETTINGS;
    if (u->type == UV_ACTION) {
        if (item == MI_POWER_OFF) {                    /* B48 */
            if (!a->p->power_off) return SCPI_E_SETTINGS;
            pwr_request(&a->pwr);
        } else if (item == MI_DEFAULTS) app_factory_defaults(a);
        else if (item == MI_WIFI_SETUP) a->wifi_setup_req++;   /* the ESP32 sees setup= change */
        a->dirty = true;
        return 0;
    }
    if (v < u->min || v > u->max) return SCPI_E_RANGE;
    if ((u->flags & UVF_MIN10) && v && v < SND_VOL_MIN) return SCPI_E_RANGE;   /* OFF or 10-100 */
    if (u->flags & UVF_STYLE) sound_style(&a->snd, (snd_style_t)v);
    else {
        uv_write(a, u, v);
        if (u->flags & UVF_CUSTOM) a->snd.style = SND_CUSTOM;
    }
    app_apply_prefs(a);
    return 0;
}

/* ---- the choices (SCPI) ----------------------------------------------------- */

size_t uivalue_options(const app_t *a, int item, char *out, size_t cap)
{
    const uivalue_t *u = &uivalues[item];
    size_t n = 0;
    if (!cap) return 0;
    out[0] = 0;
    if (u->type == UV_INT) {
        int k = snprintf(out, cap, "%d/%d/%d", u->min, u->max, u->step);
        return k > 0 ? (size_t)k : 0;
    }
    if (u->type != UV_ENUM) return 0;
    for (int i = u->min; i <= u->max; i++) {
        char t[24];
        uivalue_text_of(a, item, i, t, sizeof t);
        int k = snprintf(out + n, cap - n, "%s%s", i > u->min ? "/" : "", t);
        if (k < 0 || (size_t)k >= cap - n) break;
        n += (size_t)k;
    }
    return n;
}
