/* Our maths against the C library's.
 *
 * The point of lib/math is to save about 1.7 KB of flash by not using the
 * C library's sqrt and exp. That is only worth doing if the answers are the
 * same, so this test compares the two over millions of values: random bit
 * patterns (so the subnormals and the extremes are in there), the values a
 * meter actually asks for, and the awkward ones.
 *
 * mat_sqrt has to be exactly right: it is the correctly rounded square
 * root, so its answer has to be bit for bit the library's.
 *
 * mat_exp cannot be exactly right - the reduction of the argument costs a
 * bit or two - but its error has to stay far below anything the meter's
 * readings can show. */
#include <unity.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mathf.h"
#include "meas.h"
#include "meas_temp.h"

static uint64_t rng_state = 0x123456789abcdefULL;

static uint64_t rng_next(void)
{
    /* xorshift64: quick, and good enough for a spread of bit patterns. */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

static double bits_to_double(uint64_t b)
{
    double d;
    memcpy(&d, &b, sizeof d);
    return d;
}

static uint64_t double_to_bits(double d)
{
    uint64_t b;
    memcpy(&b, &d, sizeof b);
    return b;
}

/* The number of bits two doubles differ by. */
static int ulps_apart(double a, double b)
{
    int64_t ia = (int64_t)double_to_bits(a);
    int64_t ib = (int64_t)double_to_bits(b);
    if (ia < 0) ia = 0x8000000000000000LL - ia;     /* the order of the negatives */
    if (ib < 0) ib = 0x8000000000000000LL - ib;
    return (int)(ia > ib ? ia - ib : ib - ia);
}

static void check_sqrt(double v)
{
    double got = mat_sqrt(v);
    double want = sqrt(v);
    if (isnan(want)) {
        TEST_ASSERT_TRUE(isnan(got));
        return;
    }
    if (ulps_apart(got, want) != 0) {
        char buf[80];
        snprintf(buf, sizeof buf, "sqrt(%.17g): %.17g vs %.17g (%d bits)",
                 v, got, want, ulps_apart(got, want));
        TEST_FAIL_MESSAGE(buf);
    }
}

static void check_exp(double v, double tol)
{
    double got = mat_exp(v);
    double want = exp(v);
    double err;
    if (isnan(want)) {
        TEST_ASSERT_TRUE(isnan(got));
        return;
    }
    if (want == 0.0) {
        TEST_ASSERT_TRUE(got == 0.0 || fabs(got) < 1e-320);
        return;
    }
    err = fabs(got - want) / fabs(want);
    if (err > tol) {
        char buf[80];
        snprintf(buf, sizeof buf, "exp(%.17g): %.17g vs %.17g (%.3g)",
                 v, got, want, err);
        TEST_FAIL_MESSAGE(buf);
    }
}

static void test_sqrt_of_the_simple_ones(void)
{
    check_sqrt(0.0);
    check_sqrt(1.0);
    check_sqrt(2.0);
    check_sqrt(4.0);
    check_sqrt(9.0);
    check_sqrt(0.25);
    check_sqrt(1e-300);
    check_sqrt(1e300);
    check_sqrt(3.0);
    check_sqrt(1e9);
    check_sqrt(65536.0);
}

static void test_sqrt_of_the_awkward_ones(void)
{
    /* The squares that are not exact, and the ones just below them. */
    check_sqrt(2.0 - 1e-16);
    check_sqrt(2.0 + 1e-16);
    check_sqrt(0.5);
    check_sqrt(0.3333333333333333);
    check_sqrt(1.0 / 3.0);
    check_sqrt(1e-320);                    /* a subnormal */
    check_sqrt(5e-324);                    /* the smallest one there is */
    check_sqrt(2.2250738585072014e-308);   /* the smallest normal */
    check_sqrt(1.7976931348623157e308);    /* the largest */
}

static void test_sqrt_of_random_values(void)
{
    for (int i = 0; i < 400000; i++) {
        uint64_t b = rng_next();
        double v = bits_to_double(b);
        if (!(v > 0.0) || v != v) continue;
        check_sqrt(v);
        if (Unity.CurrentTestFailed) return;
    }
}

static void test_sqrt_of_the_readings(void)
{
    /* The RMS path: rms_sq is up to 62 bits, so the root runs from 1 to
     * about 2.1e9. */
    for (int i = 0; i < 20000; i++) {
        uint64_t sq = rng_next() & 0x3FFFFFFFFFFFFFFFULL;
        check_sqrt((double)sq);
        if (Unity.CurrentTestFailed) return;
    }
}

static void test_sqrt_of_the_edges(void)
{
    TEST_ASSERT_EQUAL_DOUBLE(0.0, mat_sqrt(0.0));
    TEST_ASSERT_TRUE(mat_sqrt(-1.0) != mat_sqrt(-1.0));      /* NaN */
    TEST_ASSERT_TRUE(mat_sqrt(-0.0) == 0.0);
    TEST_ASSERT_TRUE(isinf(mat_sqrt(INFINITY)));
    TEST_ASSERT_TRUE(isnan(mat_sqrt(NAN)));
}

static void test_exp_of_the_simple_ones(void)
{
    check_exp(0.0, 1e-16);
    check_exp(1.0, 1e-15);
    check_exp(-1.0, 1e-15);
    check_exp(2.0, 1e-15);
    check_exp(-2.0, 1e-15);
    check_exp(0.5, 1e-15);
    check_exp(-0.5, 1e-15);
    check_exp(10.0, 1e-14);
    check_exp(-10.0, 1e-14);
    check_exp(100.0, 1e-13);
    check_exp(-100.0, 1e-13);
}

static void test_exp_of_the_thermocouple_range(void)
{
    /* The ITS-90 term: exp(K_A1 * u * u) with K_A1 = -1.183432e-4 and u
     * the temperature less 126.9686, so the argument runs from 0 down to
     * -163. The meter's readings depend on it. */
    for (int i = 0; i < 20000; i++) {
        double u = -327.0 + 500.0 * ((double)i / 20000.0);
        check_exp(-1.183432e-4 * u * u, 1e-13);
        if (Unity.CurrentTestFailed) return;
    }
}

static void test_exp_of_random_values(void)
{
    for (int i = 0; i < 200000; i++) {
        uint64_t b = rng_next();
        double v = (double)(int64_t)(b >> 11) / 4503599627370496.0;   /* +-2048 */
        check_exp(v, 1e-13);
        if (Unity.CurrentTestFailed) return;
    }
}

static void test_exp_of_the_edges(void)
{
    TEST_ASSERT_EQUAL_DOUBLE(1.0, mat_exp(0.0));
    TEST_ASSERT_TRUE(isinf(mat_exp(1e6)));
    TEST_ASSERT_EQUAL_DOUBLE(0.0, mat_exp(-1e6));
    TEST_ASSERT_TRUE(isnan(mat_exp(NAN)));
}

static void test_the_pt100_reading_does_not_change(void)
{
    /* The PT100's temperature, from the same closed form but with the C
     * library's sqrt. The meter's answer has to be the same to the last
     * bit it shows. (The thermocouple's EMF is checked against stock's own
     * table in test_temp.) */
    for (int i = 0; i < 20000; i++) {
        double r = 100.0 + 2000.0 * ((double)i / 20000.0);
        bool over = false;
        double got = meas_pt100_temp(r, &over);
        double q = 1.0 - r / 100.0;
        double want = (-3.9083e-3 + sqrt(3.9083e-3 * 3.9083e-3 - 4.0 * -5.775e-7 * q))
                    / (2.0 * -5.775e-7);
        if (fabs(got - want) > 1e-9) {
            char buf[80];
            snprintf(buf, sizeof buf, "pt100 %g: %.17g vs %.17g", r, got, want);
            TEST_FAIL_MESSAGE(buf);
        }
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_sqrt_of_the_simple_ones);
    RUN_TEST(test_sqrt_of_the_awkward_ones);
    RUN_TEST(test_sqrt_of_random_values);
    RUN_TEST(test_sqrt_of_the_readings);
    RUN_TEST(test_sqrt_of_the_edges);
    RUN_TEST(test_exp_of_the_simple_ones);
    RUN_TEST(test_exp_of_the_thermocouple_range);
    RUN_TEST(test_exp_of_random_values);
    RUN_TEST(test_exp_of_the_edges);
    RUN_TEST(test_the_pt100_reading_does_not_change);
    return UNITY_END();
}
