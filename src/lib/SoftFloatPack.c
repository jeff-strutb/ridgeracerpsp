/* libgcc's software float support (fp-bit.c, retail 0x168e40 and 0x169348): the two functions that
   pack an unpacked number back into IEEE format, with round to nearest even. The double
   version has a 52-bit fraction and 8 guard bits in the 64-bit fraction word; the float
   version a 23-bit fraction with 7 guard bits in 32. */

typedef enum {
    CLASS_SNAN,
    CLASS_QNAN,
    CLASS_ZERO,
    CLASS_NUMBER,
    CLASS_INFINITY
} fp_class_type;

typedef struct {
    fp_class_type class;
    unsigned int sign;
    int normal_exp;
    union {
        unsigned long long ll;
        unsigned int l[2];
    } fraction;
} __attribute__((aligned(16))) fp_number_type;

typedef union {
    double value;
    unsigned long long value_raw;
    struct {
        unsigned long long fraction : 52 __attribute__((packed));
        unsigned int exp : 11 __attribute__((packed));
        unsigned int sign : 1 __attribute__((packed));
    } bits;
} __attribute__((aligned(16))) FLO_union_type;

#define isnan(x) ((x)->class == CLASS_SNAN || (x)->class == CLASS_QNAN)

static inline int iszero(fp_number_type *x)
{
    return x->class == CLASS_ZERO;
}

static inline int isinf(fp_number_type *x)
{
    return x->class == CLASS_INFINITY;
}

typedef unsigned long long fractype;

#define FRACBITS 52
#define EXPBITS 11
#define EXPBIAS 1023
#define EXPMAX 2047
#define NGARDS 8
#define GARDROUND 0x7f
#define GARDMASK 0xff
#define GARDMSB 0x80
#define FRAC_NBITS 64
#define NORMAL_EXPMIN (-1022)
#define IMPLICIT_1 ((fractype)1 << (FRACBITS + NGARDS))
#define IMPLICIT_2 ((fractype)1 << (FRACBITS + 1 + NGARDS))
#define QUIET_NAN ((fractype)1 << (FRACBITS - 1))

/* @implements 0x168e40 us __pack_d
   WHAT IT DOES: packs an unpacked double (class, sign, exponent, 64-bit fraction) into IEEE format
   HOW: NaN and infinity get the all-ones exponent, a zero fraction the zero exponent; a number below the normal range is shifted into a denormal; the guard bits are rounded to nearest even
   WAITS: no
   entry: a0 = the unpacked number; exit: v0:v1 = the double */
double __pack_d(fp_number_type *src)
{
    FLO_union_type dst;
    fractype fraction = src->fraction.ll;
    int sign = src->sign;
    int exp = 0;

    if (isnan(src)) {
        exp = EXPMAX;
        fraction |= QUIET_NAN;
    } else if (isinf(src)) {
        exp = EXPMAX;
        fraction = 0;
    } else if (iszero(src)) {
        exp = 0;
        fraction = 0;
    } else if (fraction == 0) {
        exp = 0;
    } else {
        if (src->normal_exp < NORMAL_EXPMIN) {
            int shift = NORMAL_EXPMIN - src->normal_exp;

            exp = 0;
            if (shift > FRAC_NBITS - NGARDS) {
                fraction = 0;
            } else {
                int lowbit = (fraction & (((fractype)1 << shift) - 1)) ? 1 : 0;
                fraction = (fraction >> shift) | lowbit;
            }
            if ((fraction & GARDMASK) == GARDMSB) {
                if ((fraction & (1 << NGARDS)))
                    fraction += GARDROUND + 1;
            } else {
                fraction += GARDROUND;
            }
            if (fraction >= IMPLICIT_1) {
                exp += 1;
            }
            fraction >>= NGARDS;
        } else if (src->normal_exp > EXPBIAS) {
            exp = EXPMAX;
            fraction = 0;
        } else {
            exp = src->normal_exp + EXPBIAS;
            if ((fraction & GARDMASK) == GARDMSB) {
                if (fraction & (1 << NGARDS))
                    fraction += GARDROUND + 1;
            } else {
                fraction += GARDROUND;
            }
            if (fraction >= IMPLICIT_2) {
                fraction >>= 1;
                exp += 1;
            }
            fraction >>= NGARDS;
        }
    }

    dst.bits.fraction = fraction;
    dst.bits.exp = exp;
    dst.bits.sign = sign;
    return dst.value;
}

typedef struct {
    fp_class_type class;
    unsigned int sign;
    int normal_exp;
    union {
        unsigned int ll;
        unsigned int l[2];
    } fraction;
} fp_number_type_f;

typedef union {
    float value;
    unsigned int value_raw;
    struct {
        unsigned int fraction : 23 __attribute__((packed));
        unsigned int exp : 8 __attribute__((packed));
        unsigned int sign : 1 __attribute__((packed));
    } bits;
} FLO_union_type_f;

static inline int f_iszero(fp_number_type_f *x)
{
    return x->class == CLASS_ZERO;
}

static inline int f_isinf(fp_number_type_f *x)
{
    return x->class == CLASS_INFINITY;
}

#define F_isnan(x) ((x)->class == CLASS_SNAN || (x)->class == CLASS_QNAN)

/* @implements 0x169348 us __pack_f
   WHAT IT DOES: packs an unpacked float (class, sign, exponent, 32-bit fraction) into IEEE format
   HOW: the same steps as __pack_d with a 23-bit fraction and 7 guard bits; the quiet NaN bit is libgcc's 0x100000
   WAITS: no
   entry: a0 = the unpacked number; exit: f0 = the float */
float __pack_f(fp_number_type_f *src)
{
    FLO_union_type_f dst;
    unsigned int fraction = src->fraction.ll;
    int sign = src->sign;
    int exp = 0;

    if (F_isnan(src)) {
        exp = 255;
        fraction |= 0x100000L;
    } else if (f_isinf(src)) {
        exp = 255;
        fraction = 0;
    } else if (f_iszero(src)) {
        exp = 0;
        fraction = 0;
    } else if (fraction == 0) {
        exp = 0;
    } else {
        if (src->normal_exp < -126) {
            int shift = -126 - src->normal_exp;

            exp = 0;
            if (shift > 32 - 7) {
                fraction = 0;
            } else {
                int lowbit = (fraction & (((unsigned int)1 << shift) - 1)) ? 1 : 0;
                fraction = (fraction >> shift) | lowbit;
            }
            if ((fraction & 0x7f) == 0x40) {
                if ((fraction & (1 << 7)))
                    fraction += 0x3f + 1;
            } else {
                fraction += 0x3f;
            }
            if (fraction >= ((unsigned int)1 << 30)) {
                exp += 1;
            }
            fraction >>= 7;
        } else if (src->normal_exp > 127) {
            exp = 255;
            fraction = 0;
        } else {
            exp = src->normal_exp + 127;
            if ((fraction & 0x7f) == 0x40) {
                if (fraction & (1 << 7))
                    fraction += 0x3f + 1;
            } else {
                fraction += 0x3f;
            }
            if (fraction >= ((unsigned int)1 << 31)) {
                fraction >>= 1;
                exp += 1;
            }
            fraction >>= 7;
        }
    }

    dst.bits.fraction = fraction;
    dst.bits.exp = exp;
    dst.bits.sign = sign;
    return dst.value;
}
