/* The two functions of the C library's maths that the image cannot afford.
 *
 * The chip has no floating-point hardware, so every double operation is a
 * software one, and the C library's maths is large: sqrt and exp between
 * them are worth about 1.7 KB of the image, for a handful of calls a
 * second.
 *
 * mat_sqrt and mat_exp do the same work in a fraction of the space. They are
 * checked against the C library's own functions over millions of values
 * (test/test_math), and the readings they feed - the AC RMS reading and the
 * thermocouple - do not change.
 */
#ifndef MATHF_H
#define MATHF_H

/* The square root, correctly rounded (the same answer the C library gives,
 * for every input). */
double mat_sqrt(double x);

/* e to the power x. The error is a few times the last bit: the argument is
 * reduced with a two-part ln2, so the error grows with |x| (under 1e-15 for
 * |x| <= 2, which is the range the meter's thermocouple uses). */
double mat_exp(double x);

/* The larger of the two, the way the C library's fmax does it (a NaN loses
 * to a number). */
double mat_fmax(double a, double b);

/* The nearest whole number, halves away from zero: what the C library's
 * lround does. */
long mat_lround(double x);

#endif
