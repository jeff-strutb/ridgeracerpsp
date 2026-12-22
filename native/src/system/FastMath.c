/* FastMath.c: the fast trigonometry: angle wrapping, sines and cosines from tables of cubic pieces (64 or
 * 32 to the radian) and from polynomials, and arc tangents both ways. Angles are in radians. A name with
 * HalfTurn takes an angle already in [-pi, pi]. In the tables a piece's row is the truncated product.
 */
#include "math_int.h"

/* @from 0x099b98
   Wraps into (-pi, pi]. */
Angle *WrapAngleSplitTurn(Angle *p)
{
    wrap_angle(p);
    return p;
}

/* Sine of a in [0, pi], cosine of a in [0, pi], from the tables. */
static float sin_step(float a)
{
    int32_t i = rr_f2i(a * 64.0f);
    float t = a - (float)i * 0.015625f;
    return cubic(g_sinStepTable[table_index(i, RR_COUNT(g_sinStepTable))], t);
}
static float cos_step(float a)
{
    int32_t i = rr_f2i(a * 32.0f);
    float t = a - (float)i * 0.03125f;
    return cubic(g_cosStepTable[table_index(i, RR_COUNT(g_cosStepTable))], t);
}

/* @from 0x099c30 */
float SinTable(float x)
{
    int neg = 0;
    float r;
    if (x < 0.0f) {
        x = -x;
        neg = 1;
    }
    while (x > RR_PI)
        x = x - TWO_PI_HI + TWO_PI_LO;
    if (x < 0.0f) {
        x = -x;
        neg ^= 1;
    }
    r = sin_step(x);
    return neg ? -r : r;
}

/* @from 0x099d14 */
float SinTableHalfTurn(float x)
{
    float r = sin_step(x < 0.0f ? -x : x);
    return x < 0.0f ? -r : r;
}

/* @from 0x099da0 */
float CosTable(float x)
{
    if (x < 0.0f)
        x = -x;
    while (x > RR_PI)
        x = x - TWO_PI_HI + TWO_PI_LO;
    return cos_step(x < 0.0f ? -x : x);
}

/* @from 0x099e7c */
float CosTableHalfTurn(float x)
{
    return cos_step(x < 0.0f ? -x : x);
}

/* x less its nearest multiple n of pi. */
static float reduce_half_turn(float x, int32_t *n)
{
    float k = x * 0.318309873f;
    if (x >= 0.0f)
        k = k + 0.5f;
    else
        k = k + -0.5f;
    *n = rr_f2i(k);
    return x - (float)*n * PI_HI + (float)*n * PI_LO;
}

/* @from 0x099efc
   Any angle: reduced by the nearest multiple of pi, the sign turned for an odd one. */
float SinPolyReduced(float x)
{
    int32_t n;
    float p = sin_poly(reduce_half_turn(x, &n));
    return n & 1 ? -p : p;
}

/* @from 0x099fc4
   Past a quarter turn the angle is mirrored. */
float SinPolyHalfTurn(float x)
{
    float a = x < 0.0f ? -x : x;
    float p;
    if (a > RR_HALF_PI)
        a = PI_HI - a - PI_LO;
    p = sin_poly(a);
    return x < 0.0f ? -p : p;
}

/* @from 0x09a07c */
float CosPolyReduced(float x)
{
    int32_t n;
    float p = cos_poly(reduce_half_turn(x, &n));
    return n & 1 ? -p : p;
}

/* @from 0x09a154 */
float CosPolyHalfTurn(float x)
{
    float a, p;
    if (x < 0.0f)
        x = -x;
    a = x;
    if (x > RR_HALF_PI)
        a = PI_HI - x - PI_LO;
    p = cos_poly(a);
    return x > RR_HALF_PI ? -p : p;
}

/* @from 0x09a218
   Reduced by the nearest multiple of a quarter turn, then a ratio of polynomials; for an odd multiple minus
   the reciprocal, and the largest float where that has no value. */
float TanPoly(float x)
{
    float k = x * 0.636619747f;
    int32_t n;
    float fn, q;
    if (x >= 0.0f)
        k = k + 0.5f;
    else
        k = k + -0.5f;
    n = rr_f2i(k);
    fn = (float)n;
    x = x - fn * HALF_PI_HI + fn * HALF_PI_LO;
    q = tan_ratio(x);
    if (!(n & 1))
        return x / (1.0f - q);
    if (fabsf(x) > 1.1920929e-07f)
        return (q - 1.0f) / x;
    return 3.40282347e+38f;
}

/* @from 0x09a308
   Arc tangent of x in [0, 1], from four quintic pieces and one for 1 itself. */
float AtanTableUnit(float x)
{
    int32_t i = rr_f2i(x * 4.0f);
    float t = x - (float)i * 0.25f;
    return quintic(g_atanStepTable[table_index(i, RR_COUNT(g_atanStepTable))], t);
}

/* @from 0x09a38c */
float AtanStepTable(float x)
{
    return atan_any(AtanTableUnit, x);
}

/* @from 0x09a420
   The angle of the point (x, y), in (-pi, pi]. The origin has none: not a number. */
float Atan2StepTable(float y, float x)
{
    return atan2_octant(AtanTableUnit, y, x);
}

/* Both within a float's epsilon of zero. */
static bool near_origin(float y, float x)
{
    return fabsf(x) < 1.1920929e-07f && fabsf(y) < 1.1920929e-07f;
}

/* @from 0x09a590
   The same, 0 at the origin. */
float Atan2TableChecked(float y, float x)
{
    return near_origin(y, x) ? 0.0f : atan2_octant(AtanTableUnit, y, x);
}

/* @from 0x09a73c
   Arc tangent of x in [0, 1] by a polynomial of degree 9; not quite 0 at 0. */
float AtanPolyUnit(float x)
{
    return ((((((((x * -0.0235559866f + 0.0950712338f) * x + -0.102869205f) * x + -0.0914973021f) * x
               + 0.256714284f) * x + -0.0179185495f) * x + -0.330302447f) * x + -0.000251847727f) * x
            + 1.00000799f) * x + -4.15739372e-08f;
}

/* @from 0x09a7d8 */
float AtanPoly(float x)
{
    return atan_any(AtanPolyUnit, x);
}

/* @from 0x09a86c
   As Atan2StepTable, by the polynomial. */
float Atan2PolyUnchecked(float y, float x)
{
    return atan2_octant(AtanPolyUnit, y, x);
}

/* @from 0x09a9dc */
float Atan2Poly(float y, float x)
{
    return near_origin(y, x) ? 0.0f : atan2_octant(AtanPolyUnit, y, x);
}
