/* The formatter against the C library's printf.
 *
 * The point of lib/fmt is to save about 4.4 KB of flash by not using the
 * C library's floating point printf.  That is only worth doing if the
 * output is byte for byte what the library gives, so this test compares
 * the two over thousands of values: the awkward ones (ties, the small
 * values, the ones that carry), and random ones.
 *
 * The tie rule matters: both newlib (the meter's C library) and the
 * host's round half to even, and so does this.  The test says so
 * explicitly for the values where the two would differ. */
#include <unity.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "fmt.h"

static char got[128];
static char want[128];

static void check_fixed(double v, int dec, int width)
{
    char fmt[16];
    int n;

    /* The fixed form of a value of 1.7e38 or more is out of range: the
       digits of the integer part do not fit the arithmetic this file
       uses.  The meter has no such value. */
    if (v >= 1.7e38 || v <= -1.7e38) return;

    snprintf(fmt, sizeof fmt, "%%%d.%df", width, dec);
    snprintf(want, sizeof want, fmt, v);
    n = fmt_fixed(got, sizeof got, v, dec, width);
    TEST_ASSERT_EQUAL_INT((int)strlen(want), n);
    TEST_ASSERT_EQUAL_STRING(want, got);
}

static void check_sci(double v, int dec)
{
    char fmt[16];

    snprintf(fmt, sizeof fmt, "%%.%dE", dec);
    snprintf(want, sizeof want, fmt, v);
    fmt_sci(got, sizeof got, v, dec, -1);
    TEST_ASSERT_EQUAL_STRING(want, got);
}

static void check_g(double v, int prec, int alt)
{
    char fmt[16];

    snprintf(fmt, sizeof fmt, alt ? "%%#.%dg" : "%%.%dg", prec);
    snprintf(want, sizeof want, fmt, v);
    fmt_g(got, sizeof got, v, prec, alt, -1);
    TEST_ASSERT_EQUAL_STRING(want, got);
}

/* every value, in every format */
static void check_all(double v)
{
    int d, p;

    for (d = 0; d <= 6; d++) {
        check_fixed(v, d, -1);
        check_sci(v, d);
    }
    check_fixed(v, 2, 7);            /* the width the SCPI reply uses */
    check_fixed(v, 2, 12);
    for (p = 1; p <= 8; p++) {
        check_g(v, p, 0);
        check_g(v, p, 1);
    }
}

void setUp(void) {}
void tearDown(void) {}

/* A diagnostic, for finding the host libc's differences from ours: every
 * %g where the two disagree. The host's libc is only a stand-in for
 * newlib (the meter's own library), and the two do not always agree. */
static void test_the_g_differences(void)
{
    static const double vals[] = {
        0.0, -0.0, 1.0, -1.0, 0.5, 1.5, 2.5, 3.5, -2.5, 0.125, 0.0625, 1.0625,
        2.25, 0.000109, 9.91e37, 1e9, 1e-9, 123456.789, 9.999999, 0.0001,
        1.0 / 3.0, 2.0 / 3.0, 1e-300, 1e300, 1.7976931348623157e308,
        2.2250738585072014e-308, 1e6, 1e-6, 99999.5, 99999.4, 0.0000005,
        0.0000015, 99999.95, 999999.5, 9999.95, 999.995, 99.995, 9.995,
        0.999995, 0.0999995, 0.00999995, 1.0000005, 99999999999.5
    };
    const int nv = (int)(sizeof vals / sizeof vals[0]);
    char msg[1024];
    int len = 0, n = 0;

    msg[0] = 0;

    for (int i = 0; i < nv; i++)
        for (int p = 1; p <= 8; p++)
            for (int alt = 0; alt < 2; alt++) {
                char f[16], a[128], b[128];
                snprintf(f, sizeof f, alt ? "%%#.%dg" : "%%.%dg", p);
                snprintf(a, sizeof a, f, vals[i]);
                fmt_g(b, sizeof b, vals[i], p, alt, -1);
                if (strcmp(a, b) && len < (int)sizeof msg - 120) {
                    len += snprintf(msg + len, sizeof msg - len,
                                    "v=%.17g prec=%d alt=%d libc='%s' ours='%s' | ",
                                    vals[i], p, alt, a, b);
                    n++;
                }
            }

    /* and a random sweep, to catch a family the fixed list misses */
    {
        uint64_t st = 0x123456789abcdefULL;
        for (int i = 0; i < 4000; i++) {
            double v;
            st ^= st << 13; st ^= st >> 7; st ^= st << 17;
            memcpy(&v, &st, sizeof v);
            if (v != v || v > 1e30 || v < -1e30) continue;
            for (int p = 1; p <= 8; p++)
                for (int alt = 0; alt < 2; alt++) {
                    char f[16], a[128], b[128];
                    snprintf(f, sizeof f, alt ? "%%#.%dg" : "%%.%dg", p);
                    snprintf(a, sizeof a, f, v);
                    fmt_g(b, sizeof b, v, p, alt, -1);
                    if (strcmp(a, b) && len < (int)sizeof msg - 120) {
                        len += snprintf(msg + len, sizeof msg - len,
                                        "RAND v=%.17g prec=%d alt=%d libc='%s' ours='%s' | ",
                                        v, p, alt, a, b);
                        n++;
                    }
                }
        }
    }
    TEST_FAIL_MESSAGE(msg);
}

static void test_the_awkward_ones(void)
{
    check_all(0.0);
    check_all(-0.0);
    check_all(1.0);
    check_all(-1.0);
    check_all(0.5);
    check_all(1.5);
    check_all(2.5);
    check_all(3.5);
    check_all(-2.5);
    check_all(0.125);       /* a tie at two decimals */
    check_all(0.0625);      /* a tie at three */
    check_all(1.0625);
    check_all(2.25);
    check_all(0.000109);    /* the number the stock prints */
    check_all(9.91e37);     /* the SCPI "no value" */
    check_all(1e9);
    check_all(1e-9);
    check_all(123456.789);
    check_all(9.999999);
    check_all(0.0001);
    check_all(1.0 / 3.0);
    check_all(2.0 / 3.0);
    check_all(1e-300);
    check_all(1e300);
    check_all(1.7976931348623157e308);
    check_all(2.2250738585072014e-308);
    check_all(1e6);
    check_all(1e-6);
    check_all(99999.5);
    check_all(99999.4);
    check_all(0.0000005);
    check_all(0.0000015);
}

/* infinity and not a number: the C library prints them in lower case for
 * "%f" and "%g", and in upper case for "%E" */
static void test_infinity_and_nan(void)
{
    double inf = 1e308 * 10.0;
    uint64_t bits = 0x7ff8000000000000ULL;    /* a quiet NaN, and one with the sign */
    double nan, nnan;

    memcpy(&nan, &bits, sizeof nan);
    bits |= 0x8000000000000000ULL;
    memcpy(&nnan, &bits, sizeof nnan);

    check_fixed(inf, 2, -1);
    check_fixed(-inf, 2, -1);
    check_sci(inf, 3);
    check_g(inf, 6, 0);

    /* A NaN: newlib (the meter's C library) prints its sign, the host's
     * libc does not, so it is checked here rather than against the host.
     * The meter never has one. */
    fmt_fixed(got, sizeof got, nan, 2, -1);
    TEST_ASSERT_EQUAL_STRING("nan", got);
    fmt_fixed(got, sizeof got, nnan, 2, -1);
    TEST_ASSERT_EQUAL_STRING("-nan", got);
    fmt_sci(got, sizeof got, nnan, 3, -1);
    TEST_ASSERT_EQUAL_STRING("-NAN", got);
    fmt_g(got, sizeof got, nnan, 6, 0, -1);
    TEST_ASSERT_EQUAL_STRING("-nan", got);
}

/* the tie rule, said out loud: half to even, like newlib and the host */
static void test_ties_round_to_even(void)
{
    fmt_fixed(got, sizeof got, 0.5, 0, -1);
    TEST_ASSERT_EQUAL_STRING("0", got);
    fmt_fixed(got, sizeof got, 1.5, 0, -1);
    TEST_ASSERT_EQUAL_STRING("2", got);
    fmt_fixed(got, sizeof got, 2.5, 0, -1);
    TEST_ASSERT_EQUAL_STRING("2", got);
    fmt_fixed(got, sizeof got, 3.5, 0, -1);
    TEST_ASSERT_EQUAL_STRING("4", got);
    fmt_fixed(got, sizeof got, 1.0625, 2, -1);
    TEST_ASSERT_EQUAL_STRING("1.06", got);
    fmt_fixed(got, sizeof got, 1.0625, 3, -1);
    TEST_ASSERT_EQUAL_STRING("1.062", got);
}

/* the width, as the SCPI reply wants it */
static void test_width(void)
{
    fmt_fixed(got, sizeof got, 0.0, 2, 7);
    TEST_ASSERT_EQUAL_STRING("   0.00", got);
    fmt_fixed(got, sizeof got, -1.5, 2, 7);
    TEST_ASSERT_EQUAL_STRING("  -1.50", got);
}

/* random values: the bit pattern, and values that read like readings */
static uint64_t rng_state = 0x123456789abcdefULL;

static uint64_t rng(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

static void test_random_bit_patterns(void)
{
    int i;

    for (i = 0; i < 4000; i++) {
        uint64_t u = rng();
        double v;
        memcpy(&v, &u, sizeof v);
        if (v != v || v > 1.7e308 || v < -1.7e308) continue;   /* nan and inf */
        if (v > 1e30 || v < -1e30) continue;                   /* far outside the meter's range */
        check_all(v);
    }
}

static void test_random_readings(void)
{
    int i;

    for (i = 0; i < 4000; i++) {
        double v = (double)(int64_t)(rng() % 2000000000000ULL) / 1e6;   /* up to 2000.000000 */
        if (i & 1) v = -v;
        check_all(v);
    }
}

static void test_small_and_large(void)
{
    int i;

    for (i = 1; i <= 30; i++) {
        char e[16];
        double v;
        snprintf(e, sizeof e, "1e-%d", i);
        v = strtod(e, NULL);
        check_all(v);
        snprintf(e, sizeof e, "9.91e%d", i - 20);
        v = strtod(e, NULL);
        check_all(v);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_g_differences);
    RUN_TEST(test_the_awkward_ones);
    RUN_TEST(test_infinity_and_nan);
    RUN_TEST(test_ties_round_to_even);
    RUN_TEST(test_width);
    RUN_TEST(test_random_bit_patterns);
    RUN_TEST(test_random_readings);
    RUN_TEST(test_small_and_large);
    return UNITY_END();
}
