/* RaceRandom.c: the race's random numbers: two generators, and a step for a generator whose state somebody else
 * keeps. Also the difference of two angles, and the rubber band that holds the field together.
 */
#include "race/RaceRandom.h"
#include "rr/rr_math.h"
#include "sequence/InfoBase.h"

uint32_t g_random1Seed;
uint32_t g_random1State;
uint32_t g_random2State;

/* @from 0x0c2a40 */
void SeedRandom2(uint32_t seed) { g_random2State = seed; }

/* @from 0x0c2a4c */
void RestartRandom1(void) { g_random1State = g_random1Seed; }

/* @from 0x0c2a60 */
uint32_t Random1(void) { return RandomStep(&g_random1State); }

/* @from 0x0c2a88 */
uint32_t Random2(void) { return RandomStep(&g_random2State); }

/* @from 0x0c2ab0 */
float Random1Float(void) { return (float)Random1() / 65535.0f; }

/* @from 0x0c2b04 */
float Random2Float(void) { return (float)Random2() / 65535.0f; }

/* @from 0x0c2b58
   A linear congruential step; the upper sixteen bits are the number. */
uint32_t RandomStep(uint32_t *state)
{
    *state = *state * 0x41c64e6du + 12345u;
    return *state >> 16;
}

/* @from 0x0c2b7c */
float RandomStepFloat(uint32_t *state) { return (float)RandomStep(state) / 65535.0f; }

/* @from 0x0c2bd0
   a - b brought into -pi to pi by one turn at most. */
float AngleDifference(float a, float b)
{
    float d = a - b;
    if (d > RR_PI)
        d -= RR_TWO_PI;
    else if (d < -RR_PI)
        d += RR_TWO_PI;
    return d;
}

/* @from 0x0c2c24 */
float FloatAbs(float x) { return 0.0f <= x ? x : -x; }

/* How far a car has come since the start, in points of the course. */
static float progress(const CRidgeCar *car) { return (float)car->base.course.lap * g_fullTurn + car->base.course.courseT; }

/* The seconds the car has been ahead (above 0) or behind (below 0), at most 100. */
#define EASE_STEP       0.016666667f
#define EASE_MAX        100.0f

/* The further a car is behind another that has come as far as best, the faster its time runs, at a strength of 1 to
   3; at any other strength it runs as it is. The effect grows with the time the car has been behind, and fades with the
   time it has been ahead. Once a tick. */
void RubberBandCar(CRidgeCar *me, int k, float best)
{
    /* by strength: points behind the leader before it begins, those over which it grows, its size at the start
       and what the growth adds, and the seconds until it is all there */
    static const float dead[4] = { 0.0f, 5.0f, 0.0f, 0.0f };
    static const float span[4] = { 100.0f, 60.0f, 80.0f, 100.0f };
    static const float base[4] = { 0.0f, 0.0f, 0.0f, 0.02f };
    static const float scale[4] = { 0.0f, 0.1f, 0.14f, 0.19f };
    static const float limit[4] = { 1.0f / 60.0f, 1.0f / 60.0f, 1.0f / 60.0f, 1.5f };
    float gap, over, ease, ratio, blend;

    if (k < 1 || k > 3) {
        me->timeScaleBase = 1.0f;
        return;
    }
    gap = best - progress(me);
    over = gap - dead[k];
    ease = me->rubberBandEase;
    if (gap <= 0.0f) {
        ease = (0.0f < ease ? ease : 0.0f) + EASE_STEP;
        if (!(ease < EASE_MAX))
            ease = EASE_MAX;
        ratio = 1.0f - (ease < limit[k] ? ease / limit[k] : 1.0f);
    } else {
        ease = (ease < 0.0f ? ease : 0.0f) - EASE_STEP;
        if (!(ease > -EASE_MAX))
            ease = -EASE_MAX;
        ratio = -ease < limit[k] ? -ease / limit[k] : 1.0f;
    }
    me->rubberBandEase = ease;
    if (over < 0.0f)
        blend = 0.0f;
    else if (span[k] <= over)
        blend = 1.0f;
    else
        blend = over / span[k];
    blend = blend * scale[k];
    blend = blend + base[k];
    me->timeScaleBase = ratio * blend + 1.0f;
}

/* @from 0x0c2c44
   The player's car against the leader of the n others, at the race's strength; without a leader its time runs as it is. */
void ApplyRubberBand(int n, CRidgeMycar *me, CRidgeComcar *cars)
{
    int k = g_raceInfo->rubberBandLevel;
    float best = -1000000.0f;

    if (k > 0 && k < 4) {
        if (n <= 0)
            return;
        for (int i = 0; i < n; i++)
            best = rr_maxf(best, progress(&cars[i].base));
    }
    RubberBandCar(&me->base, k, best);
}
