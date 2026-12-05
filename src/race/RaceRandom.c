/* @cflags: -fno-cse-skip-blocks */
/* The race random numbers and angle helpers (retail 0x0c2a40 to 0x0c2f24): two linear
   congruential generators (multiplier 0x41c64e6d, increment 12345, the top 16 bits taken)
   with their seeds, their results scaled to 0..1, a generator over a caller's own state, the
   wrap of an angle difference into -pi..pi and an absolute value. */

extern unsigned int g_random1Seed;   /* the seed the first generator is restarted from */
extern unsigned int g_random1State;   /* the first generator's state */
extern unsigned int g_random2State;   /* the second generator's state */

/* @implements 0x0c2a40 us SeedRandom2
   WHAT IT DOES: Seeds the second generator.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: unsigned int seed; exit: none */
void SeedRandom2(unsigned int seed)
{
    g_random2State = seed;
}

/* @implements 0x0c2a4c us RestartRandom1
   WHAT IT DOES: Restarts the first generator from its saved seed.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: void; exit: none */
void RestartRandom1(void)
{
    g_random1State = g_random1Seed;
}

/* @implements 0x0c2a60 us Random1
   WHAT IT DOES: Steps the first generator; returns its top 16 bits.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: void; exit: returns unsigned int */
unsigned int Random1(void)
{
    g_random1State = g_random1State * 0x41c64e6d + 12345;
    return g_random1State >> 16;
}

/* @implements 0x0c2a88 us Random2
   WHAT IT DOES: Steps the second generator; returns its top 16 bits.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: void; exit: returns unsigned int */
unsigned int Random2(void)
{
    g_random2State = g_random2State * 0x41c64e6d + 12345;
    return g_random2State >> 16;
}

/* @implements 0x0c2ab0 us Random1Float
   WHAT IT DOES: The first generator scaled to 0..1.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: void; exit: returns float */
float Random1Float(void)
{
    return (float)Random1() / 65535.0f;
}

/* @implements 0x0c2b04 us Random2Float
   WHAT IT DOES: The second generator scaled to 0..1.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: void; exit: returns float */
float Random2Float(void)
{
    return (float)Random2() / 65535.0f;
}

/* @implements 0x0c2b58 us RandomStep
   WHAT IT DOES: Steps a generator whose state the caller holds; returns its top 16 bits.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: unsigned int *state; exit: returns unsigned int */
unsigned int RandomStep(unsigned int *state)
{
    *state = *state * 0x41c64e6d + 12345;
    return *state >> 16;
}

/* @implements 0x0c2b7c us RandomStepFloat
   WHAT IT DOES: A caller's generator scaled to 0..1.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: unsigned int *state; exit: returns float */
float RandomStepFloat(unsigned int *state)
{
    return (float)RandomStep(state) / 65535.0f;
}

/* @implements 0x0c2bd0 us AngleDifference
   WHAT IT DOES: The difference of two angles wrapped into -pi..pi.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: float a, float b; exit: returns float */
float AngleDifference(float a, float b)
{
    float d = a - b;

    if (d > 3.14159274f)
        d -= 6.28318548f;
    else if (d < -3.14159274f)
        d += 6.28318548f;
    return d;
}

/* @implements 0x0c2c24 us FloatAbs
   WHAT IT DOES: The absolute value.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: float x; exit: returns float */
float FloatAbs(float x)
{
    float r;

    if (0 <= x)
        r = x;
    else
        r = -x;
    return r;
}

extern char *g_raceInfo;  /* the race manager; its +72 field is the rank-table index 1..3 */
extern float g_fullTurn;  /* full turn (2 pi), the scale of the lap counter */

/* @implements 0x0c2c44 us ApplyRubberBand
   WHAT IT DOES: Rubber-banding for car `me` among the `n` cars at `cars` (stride 10144). A
   car's progress is (float)lap * g_fullTurn + position (lap at +2212, position at +2144). Finds
   the leader's progress and the gap to `me`. The manager's +72 field (1..3) picks a column of
   the per-rank tables. A float at me+9948 is eased by 1/60 per call: up toward 100 while `me`
   is the leader or level (gap <= 0), down toward -100 while it trails. The float at me+9920 is
   then set to 1.0 + factor * (blend * scale + offset), where blend is the gap beyond the dead
   zone as a fraction of its span clamped to 0..1, and factor is 1 - ease/limit (leading) or
   |ease|/limit (trailing), each capped at 1. An index outside 1..3, or no leader found, just
   sets me+9920 to 1.0; no cars returns without writing. File flag: -fno-cse-skip-blocks.
   HOW: linear congruential step (multiplier 0x41c64e6d, increment 12345) and top 16 bits, scaled for the float forms; the angle and abs helpers are plain float compares
   WAITS: no
   entry: int n, char *me, char *cars; exit: none */
void ApplyRubberBand(int n, char *me, char *cars)
{
    float dead[4] = {0.0f, 5.0f, 0.0f, 0.0f};
    float span[4] = {100.0f, 60.0f, 80.0f, 100.0f};
    float off[4] = {0.0f, 0.0f, 0.0f, 0.02f};
    float scale[4] = {0.0f, 0.1f, 0.14f, 0.19f};
    float lim[4] = {1.0f / 60.0f, 1.0f / 60.0f, 1.0f / 60.0f, 1.5f};
    int k = *(int *)(g_raceInfo + 72);
    float g2, e, s, best, v, gap, ease, ratio, blend;
    int lead, i;

    if (k > 0)
        if (k < 4) {
            if (n <= 0)
                return;
            best = -1000000.0f;
            lead = -1;
            for (i = 0; i < n; i++) {
                v = (float)*(int *)(cars + i * 10144 + 2212) * g_fullTurn
                    + *(float *)(cars + i * 10144 + 2144);
                if (best < v) {
                    best = v;
                    lead = i;
                }
            }
            if (lead >= 0)
                if (lead < n)
                    goto main;
        }
    *(float *)(me + 9920) = 1.0f;
    return;
main:
    v = (float)*(int *)(me + 2212) * g_fullTurn + *(float *)(me + 2144);
    gap = best - v;
    g2 = gap - dead[k];
    if (gap <= 0.0f) {
        e = *(float *)(me + 9948);
        ease = 0.0f;
        if (0.0f < e)
            ease = e;
        s = ease + 0.016666667f;
        *(float *)(me + 9948) = ease;
        if (!(s < 100.0f))
            s = 100.0f;
        *(float *)(me + 9948) = s;
        ratio = s < lim[k] ? s / lim[k] : 1.0f;
        ratio = 1.0f - ratio;
    } else {
        e = *(float *)(me + 9948);
        ease = 0.0f;
        if (e < 0.0f)
            ease = e;
        *(float *)(me + 9948) = ease;
        s = ease - 0.016666667f;
        ease = s > -100.0f ? s : -100.0f;
        *(float *)(me + 9948) = ease;
        ratio = -ease < lim[k] ? -ease / lim[k] : 1.0f;
    }
    if (g2 < 0.0f)
        blend = 0.0f;
    else if (span[k] <= g2)
        blend = 1.0f;
    else
        blend = g2 / span[k];
    blend = blend * scale[k];
    blend = blend + off[k];
    *(float *)(me + 9920) = ratio * blend + 1.0f;
}
