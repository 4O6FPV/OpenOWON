/* Decimal formatting without the C library's floating point printf.

   The C library's %f pulls in about 4.4 KB of the image: the dtoa
   conversion, the float half of printf and the float helpers
   (docs/flash-budget.md).  The meter prints a handful of numbers, so
   they are printed here instead.

   The output is byte for byte what the C library gives:

     fmt_fixed()  "%.<dec>f"      1.25 -> "1.250000"
     fmt_sci()    "%.<dec>E"      1.25 -> "1.250000E+00"
     fmt_g()      "%.<prec>g"     1.25 -> "1.25"
                  "%#.<prec>g"    1.25 -> "1.25000"

   The digits of a double are exact - a double is a dyadic rational, so
   its decimal expansion is generated digit by digit, with no rounding
   until the last step - and the rounding is round half to even, which
   is what newlib (the meter's C library) and the host's C library both
   do.  The test in test/test_fmt compares this against snprintf() over
   thousands of values, ties included.

   Values below 3e-23 (a double with more than 127 bits of denominator)
   print as zero: the meter has no such value. */

#ifndef FMT_H
#define FMT_H

#include <stddef.h>

/* dec digits after the point, fixed notation.  A negative width means no
   padding; a positive one right-aligns the number in that many columns. */
int fmt_fixed(char *out, size_t cap, double v, int dec, int width);

/* dec digits after the point, an uppercase E and a signed exponent of at
   least two digits: 1.25 -> "1.250000E+00". */
int fmt_sci(char *out, size_t cap, double v, int dec, int width);

/* prec significant digits, the trailing zeros dropped unless alt is set:
   "%g" and "%#g". */
int fmt_g(char *out, size_t cap, double v, int prec, int alt, int width);

#endif /* FMT_H */
