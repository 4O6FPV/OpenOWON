/* The two functions of the C library's maths that the image cannot afford.
 * See mathf.h for why. */
#include "mathf.h"

#include <stdint.h>
#include <string.h>

/* The double's bits, for the places where the arithmetic has to be exact
 * (the scale factors are powers of two, and the neighbours of a value are
 * one bit apart). */
static double from_bits(uint64_t b)
{
    double d;
    memcpy(&d, &b, sizeof d);
    return d;
}

static uint64_t to_bits(double d)
{
    uint64_t b;
    memcpy(&b, &d, sizeof b);
    return b;
}

/* 2 to the power k, exactly. */
static double pow2(int k)
{
    if (k >= -1022 && k <= 1023) return from_bits((uint64_t)(k + 1023) << 52);
    if (k > 1023) {
        double d = pow2(1023);
        while (k > 1023) { d *= 2.0; k--; }
        return d;
    }
    double d = pow2(-1022);
    while (k < -1022) { d *= 0.5; k++; }     /* down into the subnormals */
    return d;
}

/* The exact square of y, as the rounded product p and the error e, with
 * p + e == y*y exactly. The split is Dekker's: the halves are small enough
 * that their products are exact. */
static void two_sqr(double y, double *p, double *e)
{
    double c = 134217729.0 * y;              /* 2^27 + 1 */
    double hi = c - (c - y);                 /* the high part of y */
    double lo = y - hi;                      /* the low part of y */
    double pp = y * y;
    double err = ((hi * hi - pp) + (hi * lo + lo * hi)) + lo * lo;
    *p = pp;
    *e = err;
}

double mat_sqrt(double x)
{
    if (!(x > 0.0)) {
        if (x == 0.0) return x;                       /* +0 and -0 */
        if (x != x) return x;                        /* NaN */
        return from_bits(0x7ff8000000000000ULL);     /* below zero: NaN */
    }

    uint64_t b = to_bits(x);
    int e = (int)((b >> 52) & 0x7ff) - 1023;
    if (e >= 1024) return x;                         /* +infinity */

    int sub = 0;
    if (e < -1022) {                                 /* a subnormal: scale up */
        x *= 18014398509481984.0;                    /* 2^54, exactly */
        b = to_bits(x);
        e = (int)((b >> 52) & 0x7ff) - 1023;
        sub = 1;
    }

    /* x = m * 2^e, with m in [1,2) and e even: the root's scale is then
     * an exact power of two. */
    uint64_t frac = b & 0x000fffffffffffffULL;
    double m = (double)(frac | 0x0010000000000000ULL) * 2.220446049250313e-16;  /* 2^-52 */
    if (e & 1) { m *= 2.0; e -= 1; }

    /* Newton on the mantissa. The seed is within 1.6%, and each step
     * doubles the digits: four steps reach the last bit. */
    double y = 1.0 + (m - 1.0) * 0.5;
    for (int i = 0; i < 10; i++) {
        double ny = 0.5 * (y + m / y);
        if (ny == y) break;
        y = ny;
    }

    /* Newton stops within one bit of the root, so the root is one of y or
     * its neighbours. Which one is decided with the exact residual
     * m - y*y: the root is above the middle of the two when the residual
     * is more than half the step.
     *
     * The step below y and the step above it are not always the same: at
     * a power of two the one below is half the one above. So the two
     * distances are kept apart. */
    double p, err;
    two_sqr(y, &p, &err);
    double r = (m - p) - err;                       /* the exact m - y*y */
    double up = from_bits(to_bits(y) + 1);
    double dn = from_bits(to_bits(y) - 1);
    double half_up = 0.5 * (up - y);
    double half_dn = 0.5 * (y - dn);
    if (r > 0.0) {
        /* y is below the root: y or up */
        if (r > half_up * (2.0 * y + half_up)) y = up;
    } else if (r < 0.0) {
        /* y is above the root: y or dn */
        if (!(r > -half_dn * (2.0 * y - half_dn))) y = dn;
    }

    double res = y * pow2(e / 2);
    if (sub) res *= 7.450580596923828125e-09;       /* 2^-27 */
    return res;
}

double mat_exp(double x)
{
    if (x != x) return x;                            /* NaN */
    if (x > 709.78) return from_bits(0x7ff0000000000000ULL);   /* too big */
    if (x < -745.2) return 0.0;                      /* too small */

    /* x = k*ln2 + r, with |r| <= 0.3466 and k a whole number. The two
     * parts of ln2 (they add up to it exactly) keep the reduction right. */
    const double ln2_hi = 6.93147180369123816490e-01;
    const double ln2_lo = 1.90821492927058770002e-10;
    double kf = x * 1.4426950408889634;              /* x / ln2 */
    int k = (int)(kf >= 0.0 ? kf + 0.5 : kf - 0.5);
    double r = (x - (double)k * ln2_hi) - (double)k * ln2_lo;

    /* e^r, by the series: |r| <= 0.3466, so fourteen terms are past the
     * last bit. */
    double s = 1.0, term = 1.0;
    for (int i = 1; i <= 14; i++) {
        term = term * r / (double)i;
        s += term;
    }
    return s * pow2(k);
}

double mat_fmax(double a, double b)
{
    if (a != a) return b;          /* a is not a number */
    if (b != b) return a;          /* b is not a number */
    return a > b ? a : b;
}

long mat_lround(double x)
{
    /* Halves away from zero, which is what lround does. Every caller has
     * already checked the value's range, so the cast is always in range. */
    return (long)(x >= 0.0 ? x + 0.5 : x - 0.5);
}
