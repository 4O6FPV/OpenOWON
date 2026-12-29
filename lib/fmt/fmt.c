/* Decimal formatting without the C library's floating point printf.

   See fmt.h for what this is for and what it promises.

   A double is a dyadic rational: m * 2^e with m an integer.  Its decimal
   expansion is therefore exact, and this file generates it digit by digit:
   the integer part comes from m >> e, and each fraction digit is
   floor(10 * rem / 2^k) with rem the remainder.  Nothing is rounded until
   the last digit, and then it is round half to even, which is what newlib
   (the meter's C library) and the host's C library both do.

   The remainder of the fraction needs up to 127 bits, so the arithmetic
   is done in a small 128 bit integer of four 32 bit limbs. */

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "fmt.h"

/* ---- a 128 bit unsigned integer, four 32 bit limbs ---- */

typedef struct {
    uint32_t l[4];
} u128;

static void u128_set(u128 *a, uint64_t v)
{
    a->l[0] = (uint32_t)v;
    a->l[1] = (uint32_t)(v >> 32);
    a->l[2] = 0;
    a->l[3] = 0;
}

static int u128_zero(const u128 *a)
{
    return (a->l[0] | a->l[1] | a->l[2] | a->l[3]) == 0;
}

static void u128_shl(u128 *a, int bits)
{
    int words = bits >> 5, sh = bits & 31, i;

    if (words) {
        for (i = 3; i >= 0; i--) a->l[i] = (i >= words) ? a->l[i - words] : 0;
    }
    if (sh) {
        uint32_t carry = 0;
        for (i = 0; i < 4; i++) {
            uint32_t v = a->l[i];
            a->l[i] = (v << sh) | carry;
            carry = v >> (32 - sh);
        }
    }
}

static void u128_shr(u128 *a, int bits)
{
    int words = bits >> 5, sh = bits & 31, i;

    if (words) {
        for (i = 0; i < 4; i++) a->l[i] = (i + words < 4) ? a->l[i + words] : 0;
    }
    if (sh) {
        uint32_t carry = 0;
        for (i = 3; i >= 0; i--) {
            uint32_t v = a->l[i];
            a->l[i] = (v >> sh) | carry;
            carry = v << (32 - sh);
        }
    }
}

/* count bits starting at `start`; count is at most 32 */
static uint32_t u128_bits(const u128 *a, int start, int count)
{
    uint32_t v = 0;
    int i;

    for (i = 0; i < count; i++) {
        int b = start + i;
        if (b >= 128) break;
        v |= ((a->l[b >> 5] >> (b & 31)) & 1u) << i;
    }
    return v;
}

/* keep only the low k bits */
static void u128_mask(u128 *a, int k)
{
    int i;

    for (i = 0; i < 4; i++) {
        int bits = k - (i << 5);
        if (bits >= 32) continue;
        if (bits <= 0) a->l[i] = 0;
        else a->l[i] &= (1u << bits) - 1u;
    }
}

static void u128_mul10(const u128 *a, u128 *out)
{
    uint64_t carry = 0;
    int i;

    for (i = 0; i < 4; i++) {
        uint64_t t = (uint64_t)a->l[i] * 10u + carry;
        out->l[i] = (uint32_t)t;
        carry = t >> 32;
    }
}

static void u128_divmod10(u128 *a, uint32_t *rem)
{
    uint64_t r = 0;
    int i;

    for (i = 3; i >= 0; i--) {
        uint64_t cur = (r << 32) | a->l[i];
        a->l[i] = (uint32_t)(cur / 10u);
        r = cur % 10u;
    }
    *rem = (uint32_t)r;
}

/* the decimal digits, most significant first; returns their number */
static int u128_to_dec(u128 a, char *out)
{
    char tmp[48];
    int n = 0, i;

    if (u128_zero(&a)) {
        out[0] = '0';
        out[1] = 0;
        return 1;
    }
    while (!u128_zero(&a)) {
        uint32_t r;
        u128_divmod10(&a, &r);
        tmp[n++] = (char)('0' + r);
    }
    for (i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
    out[n] = 0;
    return n;
}

/* ---- the double itself ---- */

typedef union {
    double d;
    uint64_t u;
} dbits;

static void decompose(double v, uint64_t *m, int *e, int *neg)
{
    dbits b;
    uint64_t frac;
    int exp;

    b.d = v;
    *neg = (int)(b.u >> 63);
    frac = b.u & 0x000fffffffffffffULL;
    exp = (int)((b.u >> 52) & 0x7ff);
    if (exp == 0) {                  /* zero or denormal */
        *m = frac;
        *e = -1074;
    } else {
        *m = frac | (1ULL << 52);
        *e = exp - 1075;
    }
}

/* ---- the digits of a value ---- */

typedef struct {
    char  d[96];        /* the integer digits, then the fraction digits */
    int   nint;
    int   nfrac;
    u128  rem;          /* the fraction's numerator over 2^k */
    int   k;            /* the fraction's denominator is 2^k */
    int   neg;
    int   out;          /* the value is outside the range below */
} stream_t;

/* The digit machinery holds a fraction whose denominator is up to 2^124 and
   an integer part below 2^127.  A value outside that (below 2e-22, above
   3.8e22 for the fixed form) is scaled into [1,10) in floating point, which
   is right to about 13 places: more than any format here prints. */
#define FRAC_MAX_K   124
#define INT_MAX_E    74

/* is the value outside the range the digits can be taken from? */
static int value_outside(double v)
{
    uint64_t m;
    int e, neg;

    decompose(v, &m, &e, &neg);
    if (m == 0) return 0;
    if (e >= 0) return e > INT_MAX_E;
    return (-e) > FRAC_MAX_K;
}

/* the value scaled into [1,10); the exponent it lost is in *adj */
static double scale_to_unit(double v, int *adj)
{
    double w = v < 0 ? -v : v;
    int n = 0;

    while (w >= 10.0) { w /= 10.0; n++; }
    while (w < 1.0) { w *= 10.0; n--; }
    *adj = n;
    return (v < 0) ? -w : w;
}

static void stream_init(stream_t *s, double v)
{
    uint64_t m;
    int e;
    u128 a;

    decompose(v, &m, &e, &s->neg);
    s->nfrac = 0;
    s->out = 0;
    if (e >= 0) {                    /* the value is a whole number */
        u128_set(&a, m);
        if (e > INT_MAX_E) {          /* too big for the digits: out of range */
            s->out = 1;
            s->k = 0;
            u128_set(&s->rem, 0);
            s->nint = u128_to_dec(a, s->d);
        } else {
            u128_shl(&a, e);
            s->k = 0;
            u128_set(&s->rem, 0);
            s->nint = u128_to_dec(a, s->d);
        }
    } else {
        int k = -e;
        if (k > FRAC_MAX_K) {         /* too small for the digits: out of range */
            s->out = 1;
            k = FRAC_MAX_K;
            u128_set(&s->rem, 0);
        } else {
            u128_set(&s->rem, m);
            u128_mask(&s->rem, k);
        }
        s->k = k;
        u128_set(&a, m);
        u128_shr(&a, k);
        s->nint = u128_to_dec(a, s->d);
    }
}

/* the next digit after the point; the fraction's remainder follows it */
static int stream_next_frac(stream_t *s)
{
    u128 t;
    int d;

    u128_mul10(&s->rem, &t);
    if (s->k <= 0) {
        d = 0;
    } else {
        d = (int)u128_bits(&t, s->k, 4);
        u128_mask(&t, s->k);
        s->rem = t;
    }
    if (s->nint + s->nfrac < (int)sizeof s->d) s->d[s->nint + s->nfrac] = (char)('0' + d);
    s->nfrac++;
    return d;
}

/* The significant digits of |v|, rounded to `sig` of them, and the
   exponent: the value is 0.<digits> * 10^(exp10 + 1).  Returns the number
   of digits written (sig, or sig + 1 when a carry added one). */
static int sig_digits(double v, int sig, char *out, int *exp10)
{
    stream_t s;
    int i, first = -1, n = 0, guard, up, rest;

    int adj = 0;

    if (sig < 1) sig = 1;
    if (sig > 40) sig = 40;
    if (value_outside(v)) v = scale_to_unit(v, &adj);
    stream_init(&s, v);

    for (i = 0; i < s.nint; i++) {
        if (s.d[i] != '0') { first = i; break; }
    }
    while (first < 0) {              /* the value is below one: skip the zeros */
        if (u128_zero(&s.rem)) break;  /* the fraction is zero: the value is zero */
        if (stream_next_frac(&s)) { first = s.nint + s.nfrac - 1; break; }
        if (s.nfrac > 60) break;
    }
    if (first < 0) {                 /* the value is zero */
        memset(out, '0', (size_t)sig);
        out[sig] = 0;
        *exp10 = 0;
        return sig;
    }
    if (first < s.nint) *exp10 = s.nint - 1;
    else *exp10 = -(first - s.nint + 1);
    *exp10 += adj;

    /* the digits of the guard as well */
    while (s.nint + s.nfrac < first + sig + 1) {
        if (u128_zero(&s.rem)) break;
        stream_next_frac(&s);
    }

    for (i = 0; i < sig; i++) {
        int idx = first + i;
        out[n++] = (idx < s.nint + s.nfrac) ? s.d[idx] : '0';
    }
    {
        int idx = first + sig;
        guard = (idx < s.nint + s.nfrac) ? s.d[idx] : '0';
    }
    /* is anything after the guard?  (only asked when the guard is a 5) */
    rest = 0;
    for (i = first + sig + 1; i < s.nint; i++) {
        if (s.d[i] != '0') { rest = 1; break; }
    }
    if (!u128_zero(&s.rem)) rest = 1;

    if (guard > '5') up = 1;
    else if (guard < '5') up = 0;
    else up = rest ? 1 : ((out[sig - 1] - '0') & 1);

    if (up) {
        int j = n - 1;
        while (j >= 0 && out[j] == '9') { out[j] = '0'; j--; }
        if (j < 0) {                 /* 999 -> 1000 */
            memmove(out + 1, out, (size_t)n);
            out[0] = '1';
            n++;
            (*exp10)++;
        } else {
            out[j]++;
        }
    }
    out[n] = 0;
    return n;
}

/* ---- putting it together ---- */

/* the result, padded on the left to `width` columns */
static int emit(char *out, size_t cap, const char *s, int len, int width)
{
    int pad = (width > len) ? width - len : 0;
    int total = len + pad;
    int i, p = 0;

    if (cap == 0) return total;
    for (i = 0; i < pad; i++) {
        if ((size_t)p < cap) out[p] = ' ';
        p++;
    }
    for (i = 0; i < len; i++) {
        if ((size_t)p < cap) out[p] = s[i];
        p++;
    }
    if ((size_t)p < cap) out[p] = 0;
    else out[cap - 1] = 0;
    return total;
}

/* the exponent of the scientific form: E+00, E-07, E+123 */
static int put_exponent(char *out, int exp10, char c)
{
    int p = 0, e = exp10;

    out[p++] = c;
    out[p++] = (e < 0) ? '-' : '+';
    if (e < 0) e = -e;
    if (e > 99) {
        char tmp[8];
        int n = 0;
        while (e) { tmp[n++] = (char)('0' + e % 10); e /= 10; }
        while (n) out[p++] = tmp[--n];
    } else {
        out[p++] = (char)('0' + e / 10);
        out[p++] = (char)('0' + e % 10);
    }
    out[p] = 0;
    return p;
}

/* Infinity or not a number: "inf", "-inf", "nan", "-nan".  The C library
 * prints them in lower case for "%f" and "%g" and in upper case for "%E". */
static int put_special(char *out, size_t cap, double v, int width, char c)
{
    dbits b;
    char res[8];
    int len = 0;
    const char *w;

    b.d = v;
    w = (b.u & 0x000fffffffffffffULL) ? (c == 'E' ? "NAN" : "nan")
                                      : (c == 'E' ? "INF" : "inf");
    if (b.u >> 63) res[len++] = '-';
    res[len++] = w[0];
    res[len++] = w[1];
    res[len++] = w[2];
    res[len] = 0;
    return emit(out, cap, res, len, width);
}

int fmt_fixed(char *out, size_t cap, double v, int dec, int width)
{
    dbits b;
    stream_t s;
    char buf[64], res[96];
    int n = 0, nint, i, guard, up, rest, p = 0;

    if (dec < 0) dec = 0;
    if (dec > 12) dec = 12;

    b.d = v;
    if (((b.u >> 52) & 0x7ff) == 0x7ff) return put_special(out, cap, v, width, 'f');

    stream_init(&s, v);
    nint = s.nint;
    if (s.out) {
        /* Out of range: the value is below 2e-22 (its digits do not fit the
           arithmetic) or above 3.8e22 (its integer part does not).  The
           meter has no such value; the fixed form of a value below 2e-22
           is zero at any number of decimals we print, and the fixed form of
           one above 3.8e22 is not a number we can hold. */
        if (s.neg) res[p++] = '-';
        res[p++] = '0';
        if (dec > 0) {
            res[p++] = '.';
            for (i = 0; i < dec; i++) res[p++] = '0';
        }
        res[p] = 0;
        return emit(out, cap, res, p, width);
    }
    for (i = 0; i < nint; i++) buf[n++] = s.d[i];
    for (i = 0; i < dec; i++) buf[n++] = (char)('0' + stream_next_frac(&s));
    guard = (char)('0' + stream_next_frac(&s));
    rest = !u128_zero(&s.rem);

    if (guard > '5') up = 1;
    else if (guard < '5') up = 0;
    else up = rest ? 1 : ((n > 0 && (buf[n - 1] - '0') & 1));

    if (up) {
        int j = n - 1;
        while (j >= 0 && buf[j] == '9') { buf[j] = '0'; j--; }
        if (j < 0) {                 /* 9.99 -> 10.00 */
            memmove(buf + 1, buf, (size_t)n);
            buf[0] = '1';
            n++;
            nint++;
        } else {
            buf[j]++;
        }
    }

    if (s.neg) res[p++] = '-';
    for (i = 0; i < nint; i++) res[p++] = buf[i];
    if (dec > 0) {
        res[p++] = '.';
        for (i = nint; i < n; i++) res[p++] = buf[i];
    }
    res[p] = 0;
    return emit(out, cap, res, p, width);
}

/* the fixed form of a run of significant digits: the point goes after
   exp10 + 1 of them */
static int put_fixed_sig(char *out, const char *sig, int n, int exp10, int dec, int point)
{
    int p = 0, j, idx, intdigits = exp10 + 1;

    if (intdigits <= 0) {
        out[p++] = '0';
    } else {
        for (j = 0; j < intdigits; j++) out[p++] = (j < n) ? sig[j] : '0';
    }
    if (dec > 0 || point) {
        out[p++] = '.';
        for (j = 0; j < dec; j++) {
            idx = intdigits + j;
            out[p++] = (idx >= 0 && idx < n) ? sig[idx] : '0';
        }
    }
    out[p] = 0;
    return p;
}

int fmt_sci(char *out, size_t cap, double v, int dec, int width)
{
    dbits b;
    char sig[48], res[96];
    int n, exp10, p = 0, i;

    if (dec < 0) dec = 0;
    if (dec > 12) dec = 12;

    b.d = v;
    if (((b.u >> 52) & 0x7ff) == 0x7ff) return put_special(out, cap, v, width, 'E');

    n = sig_digits(v, dec + 1, sig, &exp10);
    if (b.u >> 63) res[p++] = '-';
    res[p++] = sig[0];
    if (dec > 0) {
        res[p++] = '.';
        for (i = 1; i < dec + 1 && i < n; i++) res[p++] = sig[i];
        for (; i < dec + 1; i++) res[p++] = '0';
    }
    p += put_exponent(res + p, exp10, 'E');
    res[p] = 0;
    return emit(out, cap, res, p, width);
}

/* the trailing zeros of the fraction go; the integer part keeps its own */
static void strip_fraction_zeros(char *mant, int *mp)
{
    int dot = -1, q;

    for (q = 0; q < *mp; q++) {
        if (mant[q] == '.') { dot = q; break; }
    }
    if (dot < 0) return;
    q = *mp;
    while (q > dot + 1 && mant[q - 1] == '0') q--;
    if (q == dot + 1) q = dot;          /* the fraction was all zeros: drop the point */
    *mp = q;
}

int fmt_g(char *out, size_t cap, double v, int prec, int alt, int width)
{
    dbits b;
    char sig[48], mant[64], res[128];
    int n, exp10, p = 0, i, mp = 0, sci;

    if (prec < 1) prec = 1;
    if (prec > 40) prec = 40;

    b.d = v;
    if (((b.u >> 52) & 0x7ff) == 0x7ff) return put_special(out, cap, v, width, 'g');

    n = sig_digits(v, prec, sig, &exp10);
    sci = (exp10 <= -5 || exp10 >= prec);

    if (sci) {                          /* the scientific form: prec - 1 decimals */
        mant[mp++] = sig[0];
        mant[mp++] = '.';
        for (i = 1; i < prec && i < n; i++) mant[mp++] = sig[i];
        for (; i < prec; i++) mant[mp++] = '0';
    } else {                             /* the fixed form: prec - 1 - exp10 decimals */
        mp = put_fixed_sig(mant, sig, n, exp10, prec - 1 - exp10, alt);
    }
    mant[mp] = 0;
    if (!alt) strip_fraction_zeros(mant, &mp);

    if (b.u >> 63) res[p++] = '-';
    memcpy(res + p, mant, (size_t)mp);
    p += mp;
    if (sci) p += put_exponent(res + p, exp10, 'e');
    res[p] = 0;
    return emit(out, cap, res, p, width);
}
