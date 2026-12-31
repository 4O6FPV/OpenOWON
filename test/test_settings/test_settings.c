/* What a boot does with the settings in flash.
 *
 * The record is versioned and grows: it was 56 bytes of preferences, then
 * 232 (the old eight-shelf layout, now skipped by length), and now it is the
 * 56 preferences plus the shared fields allocated in
 * lib/app/settings_record.map.  Two things have to hold as it grows:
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

/* The layouts do not see each other's records equally, and that is what
 * makes the boot read the old layout first. */
static void test_the_layouts_do_not_see_each_other_equally(void)
{
    uint8_t pay[SETTINGS_MAX_LEN];
    memset(pay, 0x5A, sizeof pay);

    /* A record written in the 128 byte layout sits at the start of a page,
     * so the 256 byte layout's scan finds it too - as a 56 byte record. */
    sim_flash_reset();
    store_t a;
    store_open_sized(&a, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, 128);
    TEST_ASSERT_EQUAL_INT(0, store_save(&a, pay, 56, SETTINGS_VERSION));
    store_t w;
    TEST_ASSERT_TRUE(store_open_sized(&w, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, 256));
    TEST_ASSERT_TRUE(w.have);

    /* The second slot of the 128 byte layout is not a slot boundary in the
     * 256 byte layout, so the 256 byte scan walks straight past it: the
     * record is there, but the scan does not look there. */
    sim_flash_reset();
    store_t b;
    store_open_sized(&b, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, 128);
    TEST_ASSERT_EQUAL_INT(0, store_save(&b, pay, 56, SETTINGS_VERSION));
    TEST_ASSERT_EQUAL_INT(0, store_save(&b, pay, 56, SETTINGS_VERSION));
    store_t w2;
    TEST_ASSERT_TRUE(store_open_sized(&w2, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, 256));
    uint8_t got[SETTINGS_MAX_LEN];
    uint16_t ver = 0;
    /* The 256 byte scan finds the *first* record (slot 0 is a boundary in
     * both layouts) but not the second. */
    TEST_ASSERT_EQUAL_INT(56, store_load(&w2, got, sizeof got, &ver));

    /* The same for the 256 byte layout's second slot against the 512 byte
     * layout's scan: 256 is not a 512 byte boundary. */
    sim_flash_reset();
    store_t c;
    store_open_sized(&c, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, 256);
    TEST_ASSERT_EQUAL_INT(0, store_save(&c, pay, 232, SETTINGS_VERSION));
    TEST_ASSERT_EQUAL_INT(0, store_save(&c, pay, 232, SETTINGS_VERSION));
    store_t big;
    TEST_ASSERT_TRUE(store_open_sized(&big, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, 512));
    uint8_t got2[SETTINGS_MAX_LEN];
    uint16_t ver2 = 0;
    TEST_ASSERT_EQUAL_INT(232, store_load(&big, got2, sizeof got2, &ver2));
}

/* The record cannot outgrow its slot: a payload longer than the slot's
 * capacity is not a record the store will accept. */
static void test_a_record_cannot_outgrow_its_slot(void)
{
    uint8_t pay[SETTINGS_MAX_LEN];
    memset(pay, 0x5A, sizeof pay);
    sim_flash_reset();

    store_t s;
    store_open_sized(&s, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, 256);
    /* 240 bytes is the most a 256 byte slot holds (16 of header). */
    TEST_ASSERT_EQUAL_INT(0, store_save(&s, pay, 240, SETTINGS_VERSION));
    /* 241 is one too many. */
    TEST_ASSERT_EQUAL_INT(-1, store_save(&s, pay, 241, SETTINGS_VERSION));
}

/* Going back to an older firmware loses the settings: its 128 byte scan
 * does not find a 256 byte record. The calibration is elsewhere in flash
 * and is not touched, so the meter keeps its accuracy - it just forgets
 * how the owner had it set up. */
static void test_an_old_firmware_cannot_read_a_new_record(void)
{
    uint8_t pay[SETTINGS_MAX_LEN];
    memset(pay, 0x5A, sizeof pay);
    sim_flash_reset();

    store_t n;
    store_open_sized(&n, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, 256);
    TEST_ASSERT_EQUAL_INT(0, store_save(&n, pay, 232, SETTINGS_VERSION));

    /* the old layout's scan: nothing */
    store_t old;
    store_open_sized(&old, &sim_flash_io, STORE_PAGE0, STORE_PAGE1, 128);
    TEST_ASSERT_FALSE(old.have);
    uint8_t got[SETTINGS_MAX_LEN];
    uint16_t ver = 0;
    TEST_ASSERT_EQUAL_INT(-1, store_load(&old, got, sizeof got, &ver));
}

/* The generated map accessors: bits across byte boundaries, descriptors
 * with arrays and signed values, and the bit helpers. */
static void test_record_map_accessors(void)
{
    uint8_t b[8];
    memset(b, 0, sizeof b);

    settings_bits_set(b, 5, 7, 0x5A);
    TEST_ASSERT_EQUAL_UINT32(0x5A, settings_bits_get(b, 5, 7));
    TEST_ASSERT_EQUAL_UINT32(0, settings_bits_get(b, 0, 4));       /* untouched */
    settings_bits_set(b, 5, 7, 0x33);
    TEST_ASSERT_EQUAL_UINT32(0x33, settings_bits_get(b, 5, 7));
    TEST_ASSERT_EQUAL_UINT32(0x33 & 0x1Fu, settings_bits_get(b, 5, 5));

    /* a 32-bit field at an unaligned bit offset, then cleared again */
    settings_bits_set(b, 7, 32, 0xDEADBEEFu);
    TEST_ASSERT_EQUAL_UINT32(0xDEADBEEFu, settings_bits_get(b, 7, 32));
    settings_bits_set(b, 7, 32, 0);
    TEST_ASSERT_EQUAL_UINT32(0, settings_bits_get(b, 7, 32));

    settings_bit_set(b, 13, true);
    TEST_ASSERT_TRUE(settings_bit_get(b, 13));
    TEST_ASSERT_FALSE(settings_bit_get(b, 12));
    settings_bit_set(b, 13, false);
    TEST_ASSERT_FALSE(settings_bit_get(b, 13));

    static const settings_field_t fields[] = {
        { .bit = 0, .bits = 1, .stride = 1, .count = 11, .flags = SETTINGS_FIELD_PER_FN },
        { .bit = 11, .bits = 2, .stride = 2, .count = 1, .flags = 0 },
        { .bit = 13, .bits = 7, .stride = 7, .count = 1, .flags = 0 },
        { .bit = 20, .bits = 8, .stride = 8, .count = 2, .flags = SETTINGS_FIELD_SIGNED },
    };
    settings_field_set(b, &fields[0], 3, 1);
    TEST_ASSERT_EQUAL_UINT32(1, settings_field_get(b, &fields[0], 3));
    TEST_ASSERT_EQUAL_UINT32(0, settings_field_get(b, &fields[0], 2));
    TEST_ASSERT_EQUAL_UINT32(0, settings_field_get(b, &fields[0], 11));   /* out of range */
    settings_field_set(b, &fields[1], 0, 2);
    TEST_ASSERT_EQUAL_UINT32(2, settings_field_get(b, &fields[1], 0));
    settings_field_set(b, &fields[2], 0, 100);
    TEST_ASSERT_EQUAL_UINT32(100, settings_field_get(b, &fields[2], 0));
    settings_field_set(b, &fields[3], 1, (uint32_t)-2);
    TEST_ASSERT_EQUAL_INT32(-2, settings_field_get_signed(b, &fields[3], 1));
    TEST_ASSERT_EQUAL_INT32(0, settings_field_get_signed(b, &fields[3], 0));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_newest_record_wins_even_when_it_is_short);
    RUN_TEST(test_the_layouts_do_not_see_each_other_equally);
    RUN_TEST(test_a_record_cannot_outgrow_its_slot);
    RUN_TEST(test_an_old_firmware_cannot_read_a_new_record);
    RUN_TEST(test_record_map_accessors);
    return UNITY_END();
}
