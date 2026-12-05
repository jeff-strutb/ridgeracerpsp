/* libgcc's software double precision float support (fp-bit.c, retail 0x1691f8): the compare of two
   unpacked numbers, shared by the double compare entry points. */

typedef enum { CLASS_SNAN, CLASS_QNAN, CLASS_ZERO, CLASS_NUMBER, CLASS_INFINITY } fp_class_type;
typedef struct {
    fp_class_type class;
    unsigned int sign;
    int normal_exp;
    union {
        unsigned long long ll;
        unsigned int l[2];
    } fraction;
} fp_number_type;

#define isnan(x) ((x)->class == CLASS_SNAN || (x)->class == CLASS_QNAN)
#define isinf(x) ((x)->class == CLASS_INFINITY)
#define iszero(x) ((x)->class == CLASS_ZERO)


/* @draft 0x1691f8 us __fpcmp_parts_d
   WHAT IT DOES: compares two unpacked doubles: -1, 0 or 1 for a < b, a == b, a > b (1 when either is a NaN)
   HOW: orders the classes first (NaN, infinities, zeros), then the signs, the exponents and the 64-bit fractions
   WAITS: no
   entry/exit: see the C signature. */
int __fpcmp_parts_d(fp_number_type *a, fp_number_type *b) {
    if (isnan(a) || isnan(b)) return 1;
    if (isinf(a) && isinf(b)) return b->sign - a->sign;
    if (isinf(a)) return a->sign ? -1 : 1;
    if (isinf(b)) return b->sign ? 1 : -1;
    if (iszero(a)) {
        if (iszero(b)) return 0;
        return b->sign ? 1 : -1;
    }
    if (iszero(b)) return a->sign ? -1 : 1;
    if (a->sign != b->sign) return a->sign ? -1 : 1;
    if (a->normal_exp > b->normal_exp) return a->sign ? -1 : 1;
    if (a->normal_exp < b->normal_exp) return a->sign ? 1 : -1;
    if (a->fraction.ll > b->fraction.ll) return a->sign ? -1 : 1;
    if (a->fraction.ll < b->fraction.ll) return a->sign ? 1 : -1;
    return 0;
}
