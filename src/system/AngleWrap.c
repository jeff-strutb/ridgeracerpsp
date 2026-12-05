/* Angle and period wrapping helpers (retail 0x0af380 to 0x0af678;
   0x0af340/0x0af360 are CarPhysics.cpp's _GLOBAL__I/_D). The periods are
   globals set at start up elsewhere: a full turn and a half turn in radians, and integer
   periods with their halves. */

extern float g_fullTurn; /* full turn (2 pi) */
extern float g_halfTurn; /* half turn (pi) */
extern int g_intPeriod;   /* integer period */
extern int g_intHalfPeriod;   /* half of the integer period */
extern int g_intPeriod2;   /* a second integer period */

/* @implements 0x0af380 us AngleDiffWrap
   WHAT IT DOES: Returns *a - *b wrapped into the half-open range around zero by adding or
   subtracting full turns until it lies within plus or minus a half turn.
   HOW: compare against the period globals and add or subtract periods in a loop
   WAITS: no
   entry: const float *a, const float *b; exit: returns float */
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

/* @implements 0x0af3fc us AngleDiffWrapReverse
   WHAT IT DOES: The same wrap of *a - *b, with *b read first.
   HOW: compare against the period globals and add or subtract periods in a loop
   WAITS: no
   entry: const float *a, const float *b; exit: returns float */
float AngleDiffWrapReverse(const float *a, const float *b)
{
    float t = *b;
    float d = *a - t;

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

/* @implements 0x0af478 us AngleWrapTurn
   WHAT IT DOES: Wraps *a into [0, full turn).
   HOW: compare against the period globals and add or subtract periods in a loop
   WAITS: no
   entry: const float *a; exit: returns float */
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

/* @implements 0x0af4e0 us IntAngleDiffWrap
   WHAT IT DOES: Integer form of the difference wrap: *a - *b brought within plus or minus
   half the integer period.
   HOW: compare against the period globals and add or subtract periods in a loop
   WAITS: no
   entry: const int *a, const int *b; exit: returns int */
int IntAngleDiffWrap(const int *a, const int *b)
{
    int d = *a - *b;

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

/* @implements 0x0af550 us IntWrapPeriod
   WHAT IT DOES: Wraps *a into [0, integer period).
   HOW: compare against the period globals and add or subtract periods in a loop
   WAITS: no
   entry: const int *a; exit: returns int */
int IntWrapPeriod(const int *a)
{
    int v = *a;

    if (v < 0) {
        do
            v += g_intPeriod;
        while (v < 0);
    } else if (v >= g_intPeriod) {
        do
            v -= g_intPeriod;
        while (v >= g_intPeriod);
    }
    return v;
}

/* @implements 0x0af59c us IntWrapPeriod2
   WHAT IT DOES: Wraps *a into [0, second integer period).
   HOW: compare against the period globals and add or subtract periods in a loop
   WAITS: no
   entry: const int *a; exit: returns int */
int IntWrapPeriod2(const int *a)
{
    int v = *a;

    if (v < 0) {
        do
            v += g_intPeriod2;
        while (v < 0);
    } else if (v >= g_intPeriod2) {
        do
            v -= g_intPeriod2;
        while (v >= g_intPeriod2);
    }
    return v;
}

/* A step table: n ascending keys and the value that applies from each key on. */
struct StepTable {
    char pad[48];
    int n;
    int *vals;
    int *keys;
};

/* @implements 0x0af5e8 us LookupStepTable
   WHAT IT DOES: Looks a 16-bit key up in a step table: -1 for the 0xffff "none" key, the
   only value of a one-entry table, else the value of the last step whose key is not above
   the given key (the final value when the key is past every step).
   HOW: compare against the period globals and add or subtract periods in a loop
   WAITS: no
   entry: struct StepTable *t, const unsigned short *key; exit: returns int */
int LookupStepTable(struct StepTable *t, const unsigned short *key)
{
    int i;

    if (*key == 0xffff)
        return -1;
    if (t->n == 1)
        return t->vals[0];
    for (i = 1; i < t->n; i++)
        if (*key < t->keys[i])
            return t->vals[i - 1];
    return t->vals[t->n - 1];
}
