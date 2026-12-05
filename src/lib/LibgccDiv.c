/* libgcc2.c (GCC 3.3.3) unsigned 64 bit division, as linked at retail 0x163544 (object 447): __udivdi3 with
   __udivmoddi4 inlined, for a 32 bit MIPS target without a hardware double word divide
   (longlong.h: umul_ppmm is multu, udiv_qrnnd is the generic C routine and the divisor must be
   normalised, count_leading_zeros goes through __clz_tab). */

typedef unsigned int UWtype;
typedef unsigned long long UDWtype;
typedef unsigned int USItype;
#define W_TYPE_SIZE 32
#define __BITS4 (W_TYPE_SIZE / 4)
#define __ll_B ((UWtype)1 << (W_TYPE_SIZE / 2))
#define __ll_lowpart(t) ((UWtype)(t) & (__ll_B - 1))
#define __ll_highpart(t) ((UWtype)(t) >> (W_TYPE_SIZE / 2))

extern const unsigned char __clz_tab[];

typedef struct {
    UWtype low, high;
} DWstruct;
typedef union {
    DWstruct s;
    UDWtype ll;
} DWunion;

#define umul_ppmm(w1, w0, u, v) \
    __asm__("multu %2,%3" : "=l"((USItype)(w0)), "=h"((USItype)(w1)) : "d"((USItype)(u)), "d"((USItype)(v)))

#define sub_ddmmss(sh, sl, ah, al, bh, bl) \
    do { \
        UWtype __x; \
        __x = (al) - (bl); \
        (sh) = (ah) - (bh) - (__x > (al)); \
        (sl) = __x; \
    } while (0)

#define count_leading_zeros(count, x) \
    do { \
        UWtype __xr = (x); \
        UWtype __a; \
        __a = __xr < ((UWtype)1 << 2 * __BITS4) \
                  ? (__xr < ((UWtype)1 << __BITS4) ? 0 : __BITS4) \
                  : (__xr < ((UWtype)1 << 3 * __BITS4) ? 2 * __BITS4 : 3 * __BITS4); \
        (count) = W_TYPE_SIZE - (__clz_tab[__xr >> __a] + __a); \
    } while (0)

#define __udiv_qrnnd_c(q, r, n1, n0, d) \
    do { \
        UWtype __d1, __d0, __q1, __q0; \
        UWtype __r1, __r0, __m; \
        __d1 = __ll_highpart(d); \
        __d0 = __ll_lowpart(d); \
\
        __r1 = (n1) % __d1; \
        __q1 = (n1) / __d1; \
        __m = (UWtype)__q1 * __d0; \
        __r1 = __r1 * __ll_B | __ll_highpart(n0); \
        if (__r1 < __m) { \
            __q1--, __r1 += (d); \
            if (__r1 >= (d)) \
                if (__r1 < __m) \
                    __q1--, __r1 += (d); \
        } \
        __r1 -= __m; \
\
        __r0 = __r1 % __d1; \
        __q0 = __r1 / __d1; \
        __m = (UWtype)__q0 * __d0; \
        __r0 = __r0 * __ll_B | __ll_lowpart(n0); \
        if (__r0 < __m) { \
            __q0--, __r0 += (d); \
            if (__r0 >= (d)) \
                if (__r0 < __m) \
                    __q0--, __r0 += (d); \
        } \
        __r0 -= __m; \
\
        (q) = (UWtype)__q1 * __ll_B | __q0; \
        (r) = __r0; \
    } while (0)
#define udiv_qrnnd __udiv_qrnnd_c

static inline __attribute__((always_inline)) UDWtype __udivmoddi4(UDWtype n, UDWtype d, UDWtype *rp)
{
    DWunion ww;
    DWunion nn, dd;
    DWunion rr;
    UWtype d0, d1, n0, n1, n2;
    UWtype q0, q1;
    UWtype b, bm;

    nn.ll = n;
    dd.ll = d;

    d0 = dd.s.low;
    d1 = dd.s.high;
    n0 = nn.s.low;
    n1 = nn.s.high;

    if (d1 == 0) {
        if (d0 > n1) {
            count_leading_zeros(bm, d0);

            if (bm != 0) {
                d0 = d0 << bm;
                n1 = (n1 << bm) | (n0 >> (W_TYPE_SIZE - bm));
                n0 = n0 << bm;
            }

            udiv_qrnnd(q0, n0, n1, n0, d0);
            q1 = 0;
        } else {
            if (d0 == 0)
                d0 = 1 / d0;

            count_leading_zeros(bm, d0);

            if (bm == 0) {
                n1 -= d0;
                q1 = 1;
            } else {
                b = W_TYPE_SIZE - bm;

                d0 = d0 << bm;
                n2 = n1 >> b;
                n1 = (n1 << bm) | (n0 >> b);
                n0 = n0 << bm;

                udiv_qrnnd(q1, n1, n2, n1, d0);
            }

            udiv_qrnnd(q0, n0, n1, n0, d0);
        }

        if (rp != 0) {
            rr.s.low = n0 >> bm;
            rr.s.high = 0;
            *rp = rr.ll;
        }
    } else {
        if (d1 > n1) {
            q0 = 0;
            q1 = 0;
            if (rp != 0) {
                rr.s.low = n0;
                rr.s.high = n1;
                *rp = rr.ll;
            }
        } else {
            count_leading_zeros(bm, d1);
            if (bm == 0) {
                if (n1 > d1 || n0 >= d0) {
                    q0 = 1;
                    sub_ddmmss(n1, n0, n1, n0, d1, d0);
                } else
                    q0 = 0;

                q1 = 0;

                if (rp != 0) {
                    rr.s.low = n0;
                    rr.s.high = n1;
                    *rp = rr.ll;
                }
            } else {
                UWtype m1, m0;

                b = W_TYPE_SIZE - bm;

                d1 = (d1 << bm) | (d0 >> b);
                d0 = d0 << bm;
                n2 = n1 >> b;
                n1 = (n1 << bm) | (n0 >> b);
                n0 = n0 << bm;

                udiv_qrnnd(q0, n1, n2, n1, d1);
                umul_ppmm(m1, m0, q0, d0);

                if (m1 > n1 || (m1 == n1 && m0 > n0)) {
                    q0--;
                    sub_ddmmss(m1, m0, m1, m0, d1, d0);
                }

                q1 = 0;

                if (rp != 0) {
                    sub_ddmmss(n1, n0, n1, n0, m1, m0);
                    rr.s.low = (n1 << b) | (n0 >> bm);
                    rr.s.high = n1 >> bm;
                    *rp = rr.ll;
                }
            }
        }
    }

    ww.s.low = q0;
    ww.s.high = q1;
    return ww.ll;
}

/* @draft 0x163544 us __udivdi3
   WHAT IT DOES: 64 bit unsigned division n / d.
   HOW: libgcc2.c __udivmoddi4 with no remainder wanted (normalised long division by the
   generic udiv_qrnnd), inlined.
   WAITS: no
   entry: a0:a1 = n, a2:a3 = d; exit: v0:v1 = quotient */
/* Remaining difference: retail is 1360 bytes, compiled 1328. In retail the bm != 0 path's first udiv_qrnnd copies its divisor halves out of the registers the shared second udiv_qrnnd uses (move t3,t0; move s1,s0) and the function saves s0/s1; ours keeps one pseudo for both and needs no saved register. Cause (what makes gcse keep two copies) not named. */
UDWtype __udivdi3(UDWtype n, UDWtype d)
{
    return __udivmoddi4(n, d, (UDWtype *)0);
}

/* @draft 0x163a94 us __umoddi3
   WHAT IT DOES: 64 bit unsigned remainder u % v.
   HOW: libgcc2.c __udivmoddi4 with the remainder wanted, inlined.
   WAITS: no
   entry: a0:a1 = u, a2:a3 = v; exit: v0:v1 = remainder */
UDWtype __umoddi3(UDWtype u, UDWtype v)
{
    UDWtype w;

    (void)__udivmoddi4(u, v, &w);

    return w;
}
