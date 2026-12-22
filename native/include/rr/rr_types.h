/* rr_types.h: the base types of the port, and the checks that a record matches the original. */
#ifndef RR_TYPES_H
#define RR_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* RR_SIZE32 and RR_OFF32 hold only where a pointer has 4 bytes: tools/layout32.sh compiles the
   headers for such a target, and each record must then have the PSP's own layout. */
#if defined(RR_LAYOUT32)
#define RR_SIZE32(T, n)     _Static_assert(sizeof(T) == (n), #T " size")
#define RR_OFF32(T, f, n)   _Static_assert(offsetof(T, f) == (n), #T "." #f " offset")
#else
#define RR_SIZE32(T, n)     _Static_assert(1, "")
#define RR_OFF32(T, f, n)   _Static_assert(1, "")
#endif

/* RR_DATA(addr): the table's values are lifted from BOOT.BIN at this image address
   (tools/liftdata.py reads the annotation). */
#if defined(RR_LIFT)
#define RR_DATA(addr)       __attribute__((annotate("rr_data:" #addr)))
#else
#define RR_DATA(addr)
#endif

#define RR_ALIGN(n)         _Alignas(n)
#define RR_COUNT(a)         ((int)(sizeof(a) / sizeof((a)[0])))

/* The bits of a float, and back. */
static inline uint32_t rr_f2bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static inline float rr_bits2f(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

/* A float to an int as the Allegrex's trunc.w.s gives it: truncated, out of range and NaN to
   0x7fffffff (negative overflow to 0x80000000). */
static inline int32_t rr_f2i(float f)
{
    if (f != f || f >= 2147483648.0f) return INT32_MAX;
    if (f < -2147483648.0f) return INT32_MIN;
    return (int32_t)f;
}

#endif
