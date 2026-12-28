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

   The one place the host's libc is not the oracle is the "#" form of
   "%g": when the value rounds up across a power of ten, glibc drops
   the trailing zeros the flag asks for and prints "1.e+05", where
   newlib and the C standard give "1.0000e+05".  The test checks that
   form against the standard, worked out from the host's own "%e",
   which every libc agrees on.  See docs/flash-budget.md.

   Two limits, both outside anything the meter prints:

   - The fixed form of a value of 3.8e22 (2^75) or more is out of range (the
     integer part's digits do not fit the arithmetic) and prints as zero.
     The scientific form of such a value is right, and so is the general
     form, which switches to it.
   - A value below 2e-22 is scaled into [1,10) in floating point, which is
     right to about 13 places: the digits past the 13th can differ from the
     C library's in the last one or two.  Every format here prints at most
     12 decimals or 8 significant digits, so they agree.

   Infinity and not a number print as "inf", "-inf", "nan" and "-nan"
   (upper case for the scientific form, as the C library does), and a NaN
   keeps its sign, as newlib does. */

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
