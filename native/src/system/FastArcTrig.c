/* FastArcTrig.c: arc cosine and arc sine from tables of cubic pieces, 32 to the unit. From 0.75 on, where
 * the curve is too steep for them, twice the arc sine of sqrt((1 - |x|) / 2) is used. An |x| above 1 gives
 * a value that is not a number, as in the original.
 */
#include "math_int.h"

static float arc_step(const float (*table)[4], float a)
{
    int32_t i = rr_f2i(a * 32.0f);
    float t = a - (float)i * 0.03125f;
    return cubic(table[table_index(i, RR_COUNT(g_fastAcosTable))], t);
}

/* @from 0x09ab88
   In [0, pi]. */
float FastAcosTable(float x)
{
    float a = x < 0.0f ? -x : x;
    if (a < 0.75f)
        a = arc_step(g_fastAcosTable, a);
    else {
        a = arc_step(g_fastAsinTable, sqrtf((1.0f - a) * 0.5f));
        a = a + a;
    }
    return x < 0.0f ? -PI_LO - a + PI_HI : a;
}

/* @from 0x09ad0c
   In [-pi / 2, pi / 2]. */
float FastAsinTable(float x)
{
    float a = x < 0.0f ? -x : x;
    if (a < 0.75f)
        a = arc_step(g_fastAsinTable, a);
    else {
        a = arc_step(g_fastAsinTable, sqrtf((1.0f - a) * 0.5f));
        a = -HALF_PI_LO - (a + a) + HALF_PI_HI;
    }
    return x < 0.0f ? -a : a;
}
