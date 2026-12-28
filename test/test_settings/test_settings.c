/* What a boot does with the settings in flash.
 *
 * The record is versioned and grows: it was 56 bytes of preferences, then
 * 232 (the preferences plus the functions' own slots), and it will grow
 * again. Two things have to hold as it grows:
 *
 *  - a record written by an older firmware is a 128 byte slot, so the boot
 *    reads the old layout as well and carries it over;
 *  - a record that is shorter than the current one - but the newest one -
 *    is still applied, field by field, so the record can grow again without
 *    a migration. The old layout's record is in flash here too, so the
 *    newer record has to win.
 */
#include <unity.h>
#include <stdint.h>
#include <string.h>

#include "app.h"
#include "settings.h"
#include "sim_board.h"
#include "sim_flash.h"
#include "store.h"

void setUp(void)
{
    sim_board_init(NULL);
}

void tearDown(void)
{
}

/* The newest record wins, even when it is shorter than the full length. */
static void test_the_newest_record_wins_even_when_it_is_short(void)
{
    sim_flash_reset();

    uint8_t rec[SETTINGS_MAX_LEN];
    app_t seed;
    app_init(&seed, sim_board_platform());
    seed.backlight_pct = 42;
    seed.theme_idx = 3;
    size_t n = settings_pack(&seed, rec, sizeof rec);
    TEST_ASSERT_TRUE(n >= 56);

    /* an old record, in a 128 byte slot: the older settings */
    uint8_t old[SETTINGS_MAX_LEN];
    app_t older;
    app_init(&older, sim_board_platform());
    older.backlight_pct = 11;
    older.theme_idx = 1;
    settings_pack(&older, old, sizeof old);
    store_t s;
    store_open_sized(&s, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, 128);
    TEST_ASSERT_EQUAL_INT(0, store_save(&s, old, 56, SETTINGS_VERSION));

    /* and a shorter new-format record: the newer settings, but short */
    store_t w;
    store_open_sized(&w, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, SETTINGS_RECORD_SIZE);
    TEST_ASSERT_EQUAL_INT(0, store_save(&w, rec, 200, SETTINGS_VERSION));

    app_t fresh;
    app_init(&fresh, sim_board_platform());
    TEST_ASSERT_EQUAL_UINT8(42, fresh.backlight_pct);      /* the newer record */
    TEST_ASSERT_EQUAL_UINT8(3, fresh.theme_idx);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_newest_record_wins_even_when_it_is_short);
    return UNITY_END();
}
