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
/* Remaining difference: retail returns every case through one exit with the value in a0 and keeps a copy of a in a3 (324 against 336 bytes, 78/84 words) */
int __fpcmp_parts_d(fp_number_type *a, fp_number_type *b) {
    int r;
    if (isnan(a) || isnan(b)) r = 1;
    else if (isinf(a) && isinf(b)) r = b->sign - a->sign;
    else if (isinf(a)) r = a->sign ? -1 : 1;
    else if (isinf(b)) r = b->sign ? 1 : -1;
    else if (iszero(a)) {
        if (iszero(b)) r = 0;
        else r = b->sign ? 1 : -1;
    } else if (iszero(b)) r = a->sign ? -1 : 1;
    else if (a->sign != b->sign) r = a->sign ? -1 : 1;
    else if (a->normal_exp > b->normal_exp) r = a->sign ? -1 : 1;
    else if (a->normal_exp < b->normal_exp) r = a->sign ? 1 : -1;
    else if (a->fraction.ll > b->fraction.ll) r = a->sign ? -1 : 1;
    else if (a->fraction.ll < b->fraction.ll) r = a->sign ? 1 : -1;
    else r = 0;
    return r;
}
