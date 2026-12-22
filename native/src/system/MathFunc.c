/* MathFunc.c: a second set of fast functions, which the views and lenses use. Where FastMath.c truncates to
 * find a table's piece, these round to the nearest: a piece serves both sides of its middle, and its table
 * is another one. Angles are in radians.
 */
#include "math_int.h"

/* @from 0x0ccaec
   Wraps into (-pi, pi]. */
Angle *WrapAngle(Angle *p)
{
    wrap_angle(p);
    return p;
}

/* @from 0x0ccb84
   For x in [-pi, pi]. */
float SinPoly(float x)
{
    float a = fabsf(x);
    float p;
    if (a > RR_HALF_PI)
        a = PI_HI - a - PI_LO;
    p = sin_poly(a);
    return x < 0.0f ? -p : p;
}

/* @from 0x0ccc24
   For x in [-pi, pi]. */
float CosPoly(float x)
{
    float a = fabsf(x);
    float p = cos_poly(a > RR_HALF_PI ? PI_HI - a - PI_LO : a);
    return a > RR_HALF_PI ? -p : p;
}

/* @from 0x0cccd8
   The tangent's series to the 11th power: good for small angles only. */
float TanSeries(float x)
{
    float a = fabsf(x);
    float z, p;
    if (a > RR_TWO_PI)
        a = PI_HI - a - PI_LO;
    z = a * a;
    p = ((((z * 0.00886323582f + 0.021869488f) * z + -0.0539682545f) * z + 0.13333334f) * z + 0.333333343f)
        * z * a + a;
    return x < 0.0f ? -p : p;
}

/* @from 0x0ccd78
   The arc sine's series to the 11th power. */
float AsinSeries(float x)
{
    float a = fabsf(x);
    float z, p;
    if (a > 1.0f)
        a = a - 1.0f;
    z = a * a;
    p = a * (((((z * 0.0223721582f + 0.030381944f) * z + 0.0446428582f) * z + 0.075000003f) * z
              + 0.166666672f) * z + 1.0f);
    return x < 0.0f ? -p : p;
}

/* @from 0x0cce04
   pi / 2 less that series. For a negative x the original only turns the sign, which is not the arc cosine. */
float AcosSeries(float x)
{
    float a = fabsf(x);
    float z, p;
    if (a > 1.0f)
        a = a - 1.0f;
    z = a * a;
    p = ((((z * -0.0223721582f + -0.030381944f) * z + -0.0446428582f) * z + -0.075000003f) * z
         + -0.166666672f) * z * a - a + RR_HALF_PI;
    return x < 0.0f ? -p : p;
}

static float arc_step(const float (*table)[4], float a)
{
    int32_t i = rr_round(a * 32.0f);
    float t = a - (float)i * 0.03125f;
    return cubic(table[table_index(i, RR_COUNT(g_acosTable))], t);
}

/* @from 0x0cce9c
   As FastAcosTable. */
float AcosTable(float x)
{
    float a = fabsf(x);
    if (a < 0.75f)
        a = arc_step(g_acosTable, a);
    else {
        a = arc_step(g_asinTable, sqrtf((1.0f - a) * 0.5f));
        a = a + a;
    }
    return x < 0.0f ? -PI_LO - a + PI_HI : a;
}

/* @from 0x0ccfe0
   As FastAsinTable. */
float AsinTable(float x)
{
    float a = fabsf(x);
    if (a < 0.75f)
        a = arc_step(g_asinTable, a);
    else {
        a = arc_step(g_asinTable, sqrtf((1.0f - a) * 0.5f));
        a = -HALF_PI_LO - (a + a) + HALF_PI_HI;
    }
    return x < 0.0f ? -a : a;
}

/* @from 0x0cd12c */
float AtanTable(float x)
{
    return atan_any(AtanKernel, x);
}

/* @from 0x0cd1b0
   Arc tangent of t in [0, 1]. */
float AtanKernel(float t)
{
    int32_t i = rr_round(t * 4.0f);
    t = t - (float)i * 0.25f;
    return quintic(g_atanTable[table_index(i, RR_COUNT(g_atanTable))], t);
}

/* @from 0x0cd238
   The angle of the point (x, y), in (-pi, pi]; 0 for the origin. */
float Atan2Table(float y, float x)
{
    return x == 0.0f && y == 0.0f ? 0.0f : atan2_octant(AtanKernel, y, x);
}

/* @from 0x0cd3cc
   As TanPoly. The half is added and the sum then rounded, not truncated, so the multiple of pi / 2 taken
   away can be one too many: the ratio is still good there. */
float TanRational(float x)
{
    float k = x * 0.636619747f;
    int32_t n = rr_round(x >= 0.0f ? k + 0.5f : k + -0.5f);
    float fn = (float)n;
    float r = x - fn * HALF_PI_HI + fn * HALF_PI_LO;
    float q = tan_ratio(r);
    if ((n & 1) == 0)
        return r / (1.0f - q);
    if (r == 0.0f)
        return 3.40282347e+38f;
    return (q - 1.0f) / r;
}
