/* Soft-float double comparisons and conversions (retail 0x164a28 to 0x165068, libgcc fp-bit.c):
   the six comparison entry points (__eqdf2 to __ledf2), the double to int and double to float
   conversions. Each unpacks its operands with __unpack_d into the number record below. */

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
    unsigned long long ll;
} __attribute__((aligned(16))) FLO_union_type;

extern void __unpack_d(FLO_union_type *, fp_number_type *);
extern int __fpcmp_parts_d(fp_number_type *, fp_number_type *);
extern float __make_fp(fp_class_type, unsigned int, int, unsigned int);

#define isnan(x) ((x)->class == CLASS_SNAN || (x)->class == CLASS_QNAN)

static inline int iszero(fp_number_type *x)
{
    return x->class == CLASS_ZERO;
}

static inline int isinf(fp_number_type *x)
{
    return x->class == CLASS_INFINITY;
}

/* @implements 0x164a28 us __eqdf2
   WHAT IT DOES: double equality compare: 0 when equal, non-zero otherwise (1 for a NaN).
   HOW: unpacks both operands and compares the parts.
   WAITS: no
   entry: the two doubles; exit: the comparison result */
int __eqdf2(double arg_a, double arg_b)
{
    fp_number_type a, b;
    FLO_union_type au, bu;
    au.value = arg_a;
    bu.value = arg_b;
    __unpack_d(&au, &a);
    __unpack_d(&bu, &b);
    if (isnan(&a) || isnan(&b))
        return 1;
    return __fpcmp_parts_d(&a, &b);
}

/* @implements 0x164ab0 us __nedf2
   WHAT IT DOES: double not-equal compare: non-zero when different (1 for a NaN). */
int __nedf2(double arg_a, double arg_b)
{
    fp_number_type a, b;
    FLO_union_type au, bu;
    au.value = arg_a;
    bu.value = arg_b;
    __unpack_d(&au, &a);
    __unpack_d(&bu, &b);
    if (isnan(&a) || isnan(&b))
        return 1;
    return __fpcmp_parts_d(&a, &b);
}

/* @implements 0x164b38 us __gtdf2
   WHAT IT DOES: double greater-than compare: positive when a > b (-1 for a NaN). */
int __gtdf2(double arg_a, double arg_b)
{
    fp_number_type a, b;
    FLO_union_type au, bu;
    au.value = arg_a;
    bu.value = arg_b;
    __unpack_d(&au, &a);
    __unpack_d(&bu, &b);
    if (isnan(&a) || isnan(&b))
        return -1;
    return __fpcmp_parts_d(&a, &b);
}

/* @implements 0x164bc0 us df_compare_nan_false_neg
   WHAT IT DOES: the fp-bit.c double compare whose NaN answer is -1: __gedf2 by libgcc's object
   order (eq, ne, gt, ge, lt, le) and its NaN constants, byte identical to __gtdf2. config/us/
   symbols.csv names this address __ltdf2 from a call site; the two cannot both hold (a `<`
   compare must answer 1 for a NaN), so the neutral name stays until that is settled. */
int df_compare_nan_false_neg(double arg_a, double arg_b)
{
    fp_number_type a, b;
    FLO_union_type au, bu;
    au.value = arg_a;
    bu.value = arg_b;
    __unpack_d(&au, &a);
    __unpack_d(&bu, &b);
    if (isnan(&a) || isnan(&b))
        return -1;
    return __fpcmp_parts_d(&a, &b);
}

/* @implements 0x164c48 us df_compare_nan_false_pos
   WHAT IT DOES: the fp-bit.c double compare whose NaN answer is 1: __ltdf2 by libgcc's object
   order and its NaN constants, byte identical to __ledf2. config/us/symbols.csv names this
   address __gedf2 from a call site (see df_compare_nan_false_neg). */
int df_compare_nan_false_pos(double arg_a, double arg_b)
{
    fp_number_type a, b;
    FLO_union_type au, bu;
    au.value = arg_a;
    bu.value = arg_b;
    __unpack_d(&au, &a);
    __unpack_d(&bu, &b);
    if (isnan(&a) || isnan(&b))
        return 1;
    return __fpcmp_parts_d(&a, &b);
}

/* @implements 0x164cd0 us __ledf2
   WHAT IT DOES: double less-or-equal compare: not positive when a <= b (1 for a NaN). */
int __ledf2(double arg_a, double arg_b)
{
    fp_number_type a, b;
    FLO_union_type au, bu;
    au.value = arg_a;
    bu.value = arg_b;
    __unpack_d(&au, &a);
    __unpack_d(&bu, &b);
    if (isnan(&a) || isnan(&b))
        return 1;
    return __fpcmp_parts_d(&a, &b);
}

/* @implements 0x164e34 us __fixdfsi
   WHAT IT DOES: converts a double to a signed 32-bit integer, truncating: 0 for zero, a NaN or
   a magnitude below 1, and the most positive or negative integer for an infinity or a magnitude
   of 2^31 and over.
   HOW: unpacks the double and shifts the fraction (60 fraction and guard bits) down by the
   exponent.
   WAITS: no
   entry: the double; exit: the integer */
int __fixdfsi(double arg_a)
{
    fp_number_type a;
    FLO_union_type au;
    int tmp;
    au.value = arg_a;
    __unpack_d(&au, &a);
    if (iszero(&a))
        return 0;
    if (isnan(&a))
        return 0;
    if (isinf(&a))
        return a.sign ? (-0x7fffffff - 1) : 0x7fffffff;
    if (a.normal_exp < 0)
        return 0;
    if (a.normal_exp > 30)
        return a.sign ? (-0x7fffffff - 1) : 0x7fffffff;
    tmp = a.fraction.ll >> (60 - a.normal_exp);
    return a.sign ? (-tmp) : (tmp);
}

/* @implements 0x164f7c us __truncdfsf2
   WHAT IT DOES: converts a double to a single float.
   HOW: unpacks the double, keeps the top fraction bits (shifted down by 30) and sets the lowest
   guard bit when any discarded bit was set, then packs the result with __make_fp.
   WAITS: no
   entry: the double; exit: the float */
float __truncdfsf2(double arg_a)
{
    fp_number_type in;
    FLO_union_type au;
    unsigned int sffrac;
    au.value = arg_a;
    __unpack_d(&au, &in);
    sffrac = in.fraction.ll >> 30;
    if ((in.fraction.ll & (((unsigned long long)1 << 30) - 1)) != 0)
        sffrac |= 1;
    return __make_fp(in.class, in.sign, in.normal_exp, sffrac);
}
