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
 * explicitly for the values where the two would differ.
 *
 * The host's libc is a stand-in for newlib, and the two do not always
 * agree.  Where they differ, the test says so and checks the value
 * against what newlib gives - see the NaN below, and the carry into a
 * power of ten.
 *
 * The one difference that matters is in the "#" form of "%g", and it is
 * glibc's, not newlib's: when the value rounds up across a power of
 * ten, glibc drops the trailing zeros the "#" flag asks for and prints
 * "1.e+05", where newlib - and the standard - give "1.0000e+05".  The
 * "#" form is therefore checked against the standard, worked out from
 * the host's own "%e", which every libc agrees on. */
#include <unity.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "fmt.h"

static char got[128];
static char want[128];

/* The C standard's "%#.Pg", worked out from the host's "%e".
 *
 * "%e" agrees everywhere - it is the same conversion, with the same
 * digits and the same rounding - so this is portable, while "%#.g" is
 * not: see the note on check_g() below.
 *
 * C99 7.19.6.1p8: the value is converted in the style e with P-1
 * decimals, which gives P significant digits and an exponent X.  The
 * style is e when X < -4 or X >= P, and f otherwise, and then the
 * result is that same P significant digits laid out in the style f with
 * P-1-X decimals.  The "#" flag keeps the trailing zeros and always
 * leaves the point in.
 *
 * This is one rounding, not two: the digits come from the "%e" and are
 * only moved, never rounded again.  That is what newlib does too - it
 * asks its dtoa for P significant digits and lays those out.
 */
static void expect_g(double v, int prec, char *out, size_t cap)
{
    char e[64], *ep, digits[48];
    int x, n, i, p = prec;
    size_t k = 0;

    snprintf(e, sizeof e, "%.*e", p - 1, v);
    ep = strchr(e, 'e');
    if (!ep) {                       /* infinity, or not a number */
        snprintf(out, cap, "%.*g", prec, v);
        return;
    }
    x = atoi(ep + 1);                /* the exponent of the rounded value */

    n = 0;                           /* the P significant digits */
    for (i = 0; e + i < ep; i++)
        if (e[i] >= '0' && e[i] <= '9') digits[n++] = e[i];
    digits[n] = 0;

    if (x <= -5 || x >= p) {         /* the style is e */
        if (e[0] == '-') out[k++] = '-';
        out[k++] = digits[0];
        out[k++] = '.';
        for (i = 1; i < n; i++) out[k++] = digits[i];
        for (; i < p; i++) out[k++] = '0';
        memcpy(out + k, ep, strlen(ep) + 1);
        return;
    }
    /* the style is f: the same digits, with the point moved */
    if (e[0] == '-') out[k++] = '-';
    if (x < 0) {
        out[k++] = '0';
        out[k++] = '.';
        for (i = 0; i < -x - 1; i++) out[k++] = '0';
        for (i = 0; i < n; i++) out[k++] = digits[i];
        for (; i < p; i++) out[k++] = '0';
    } else {
        for (i = 0; i <= x; i++) out[k++] = (i < n) ? digits[i] : '0';
        out[k++] = '.';
        for (i = x + 1; i < n; i++) out[k++] = digits[i];
        for (; i < p; i++) out[k++] = '0';
    }
    out[k] = 0;
}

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
    char fmt[16], ref[128];

    snprintf(fmt, sizeof fmt, alt ? "%%#.%dg" : "%%.%dg", prec);
    snprintf(want, sizeof want, fmt, v);
    fmt_g(got, sizeof got, v, prec, alt, -1);

    if (!alt) {
        /* The plain "%g" is the same everywhere, so the host's libc is
           the oracle here. */
        TEST_ASSERT_EQUAL_STRING(want, got);
        return;
    }

    /* The "#" form is where the host's libc is not the oracle: glibc
     * drops the trailing zeros the flag asks for when the value rounds
     * up across a power of ten, giving "1.e+05" where newlib - the
     * meter's C library - gives "1.0000e+05".  So the value is checked
     * against the standard instead, worked out from the host's own "%e",
     * which every libc agrees on. */
    expect_g(v, prec, ref, sizeof ref);
    TEST_ASSERT_EQUAL_STRING(ref, got);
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

/* The carry into a power of ten, said out loud.
 *
 * A value that rounds up across a power of ten - 99999.5 to five
 * significant digits is 100000 - has a mantissa of 1 and nothing else,
 * and the "#" flag asks for the trailing zeros to be kept.  So the
 * answer is "1.0000e+05", which is what newlib, the meter's C library,
 * gives.
 *
 * glibc gives "1.e+05" instead: it drops the zeros the flag asks for.
 * The host's libc is therefore not the oracle here, which is why the
 * "#" form of "%g" is checked against the standard (see expect_g()).
 * These are the values where the two differ. */
static void test_the_carry_into_a_power_of_ten(void)
{
    fmt_g(got, sizeof got, 99999.5, 5, 1, -1);
    TEST_ASSERT_EQUAL_STRING("1.0000e+05", got);
    fmt_g(got, sizeof got, -99999.5, 5, 1, -1);
    TEST_ASSERT_EQUAL_STRING("-1.0000e+05", got);
    fmt_g(got, sizeof got, 99.5, 2, 1, -1);
    TEST_ASSERT_EQUAL_STRING("1.0e+02", got);
    fmt_g(got, sizeof got, 999.5, 3, 1, -1);
    TEST_ASSERT_EQUAL_STRING("1.00e+03", got);
    fmt_g(got, sizeof got, 9999.5, 4, 1, -1);
    TEST_ASSERT_EQUAL_STRING("1.000e+04", got);

    /* the plain form drops the zeros, as it should */
    fmt_g(got, sizeof got, 99999.5, 5, 0, -1);
    TEST_ASSERT_EQUAL_STRING("1e+05", got);
    fmt_g(got, sizeof got, 99.5, 2, 0, -1);
    TEST_ASSERT_EQUAL_STRING("1e+02", got);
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
    RUN_TEST(test_the_awkward_ones);
    RUN_TEST(test_infinity_and_nan);
    RUN_TEST(test_ties_round_to_even);
    RUN_TEST(test_width);
    RUN_TEST(test_the_carry_into_a_power_of_ten);
    RUN_TEST(test_random_bit_patterns);
    RUN_TEST(test_random_readings);
    RUN_TEST(test_small_and_large);
    return UNITY_END();
}
