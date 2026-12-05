/* The unpacked number of libgcc's fp-bit.c (soft float), as GCC 3.3.3 lays it out for this target. */
#ifndef FPBIT_H
#define FPBIT_H

typedef enum {
    CLASS_SNAN,
    CLASS_QNAN,
    CLASS_ZERO,
    CLASS_NUMBER,
    CLASS_INFINITY
} fp_class_type;

typedef unsigned int USItype;
typedef unsigned long long UDItype;

typedef struct {
    fp_class_type class;
    unsigned int sign;
    int normal_exp;

    union {
        UDItype ll;
        USItype l[2];
    } fraction;
} fp_number_type;

typedef union {
    double value;
    struct {
        unsigned int lsw;
        unsigned int msw;
    } bits;
    unsigned int words[4]; /* the retail frames lay these out 16 bytes apart */
} FLO_union_type;

/* The single precision variant: a 32 bit fraction. */
typedef struct {
    fp_class_type class;
    unsigned int sign;
    int normal_exp;

    union {
        USItype ll;
        USItype l[1];
    } fraction;
} sf_number_type;

extern float __pack_f(const sf_number_type *);
extern void __unpack_f(void *, sf_number_type *);

typedef union {
    float value;
    USItype bits;
} SFLO_union_type;

extern double __pack_d(const fp_number_type *);
extern void __unpack_d(FLO_union_type *, fp_number_type *);

extern double __make_dp(fp_class_type, int, int, UDItype);

#endif
