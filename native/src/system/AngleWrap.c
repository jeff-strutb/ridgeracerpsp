/* AngleWrap.c: differences and values brought into one period. The course is a ring, and these periods are its
 * length: in points of the road as a float and as an integer, and in segments of the run-off areas.
 */
#include "race/PolySetQuery.h"
#include "rr/rr_math.h"

/* Set by CourseAreas_Setup when a course is loaded. */
float g_fullTurn, g_halfTurn;
int32_t g_intPeriod, g_intHalfPeriod, g_intPeriod2, g_intHalfPeriod2;

/* @from 0x0af380
   *a - *b, within half a period of 0 either way. */
float AngleDiffWrap(const float *a, const float *b)
{
    float d = *a - *b;
    if (d < -g_halfTurn) {
        do
            d += g_fullTurn;
        while (d < -g_halfTurn);
    } else if (g_halfTurn < d) {
        do
            d -= g_fullTurn;
        while (g_halfTurn < d);
    }
    return d;
}

/* @from 0x0af3fc
   The same function again. */
float AngleDiffWrapReverse(const float *a, const float *b) { return AngleDiffWrap(a, b); }

/* @from 0x0af478
   Into [0, period). */
float AngleWrapTurn(const float *a)
{
    float d = *a;
    if (d < 0.0f) {
        do
            d += g_fullTurn;
        while (d < 0.0f);
    } else if (g_fullTurn <= d) {
        do
            d -= g_fullTurn;
        while (g_fullTurn <= d);
    }
    return d;
}

/* @from 0x0af4e0 */
int32_t IntAngleDiffWrap(const int32_t *a, const int32_t *b)
{
    int32_t d = *a - *b;
    if (d < -g_intHalfPeriod) {
        do
            d += g_intPeriod;
        while (d < -g_intHalfPeriod);
    } else if (g_intHalfPeriod < d) {
        do
            d -= g_intPeriod;
        while (g_intHalfPeriod < d);
    }
    return d;
}

static int32_t wrap_int(int32_t v, int32_t period)
{
    if (v < 0) {
        do
            v += period;
        while (v < 0);
    } else if (v >= period) {
        do
            v -= period;
        while (v >= period);
    }
    return v;
}

/* @from 0x0af550 */
int32_t IntWrapPeriod(const int32_t *a) { return wrap_int(*a, g_intPeriod); }

/* @from 0x0af59c */
int32_t IntWrapPeriod2(const int32_t *a) { return wrap_int(*a, g_intPeriod2); }

/* @from 0x0af5e8
   The value for a polygon's number: listB holds, in rising order, the first number each value of listA is
   for. -1 for the number 0xffff, no polygon. */
int32_t LookupStepTable(const PolySet *t, const uint16_t *key)
{
    if (*key == POLYSET_NONE)
        return -1;
    if (t->nLists == 1)
        return t->listA[0];
    for (int i = 1; i < t->nLists; i++)
        if (*key < t->listB[i])
            return t->listA[i - 1];
    return t->listA[t->nLists - 1];
}
