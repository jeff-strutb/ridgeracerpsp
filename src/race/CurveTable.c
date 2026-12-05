/* The response curves (retail 0x0e40b8 to 0x0e428c): cubic Bezier curves given as four x
   control values followed by four y control values. A lookup steps the curve parameter from
   0 to 1 in 1/256 steps until the curve's x reaches the input, and returns the curve's y
   there, kept within its end values. Four fixed curves are looked up through wrappers. */

/* A curve: the x and y control values. */
struct Curve {
    float x[4];
    float y[4];
};

/* The four response curves of a firework burst (src/race/Fireworks.cpp), indexed by the
   burst's age from 0 to 1: the spark size, a second one whose value is not used, the colour
   mix and the dimming. */
extern struct Curve g_burstCurves[4];

/* @implements 0x0e40b8 us BezierCoordinate
   WHAT IT DOES: One coordinate of a cubic Bezier curve at parameter t. */
float BezierCoordinate(float t, const float *p)
{
    float u = 1.0f - t;
    float w[4];

    w[0] = u * u * u;
    w[1] = 3.0f * u * u * t;
    w[2] = 3.0f * u * t * t;
    w[3] = t * t * t;
    return p[0] * w[0] + p[1] * w[1] + p[2] * w[2] + p[3] * w[3];
}

/* @implements 0x0e4128 us LookupCurve
   Compiler choice (handbook rule 1): BezierCoordinate takes (t, p), so the call emits the $f12 move
   before the $a0 move. In the loop call sched1 puts $f12 first anyway (that move has the extra
   dependent, the later t update, and so more depend_count); in the found call the two moves tie
   and keep emission order, which gives retail's $f12 move in the bc1t delay slot.
   WHAT IT DOES: The curve's y where its x first reaches the input (its last y if never),
   kept to its end values when it leaves 0..1. */
float LookupCurve(struct Curve *c, float x)
{
    float t;

    for (t = 0; t < 1.0f; t += 0.00390625f) {
        if (x <= BezierCoordinate(t, c->x)) {
            float y = BezierCoordinate(t, c->y);

            if (y < 0)
                y = c->y[0];
            if (1.0f < y)
                y = c->y[3];
            return y;
        }
    }
    return c->y[3];
}

/* @implements 0x0e420c us LookupSizeCurve
   WHAT IT DOES: Looks up the spark size curve. */
float LookupSizeCurve(float x)
{
    return LookupCurve(&g_burstCurves[0], x);
}

/* @implements 0x0e422c us LookupUnusedBurstCurve
   WHAT IT DOES: Looks up the second fixed curve. */
float LookupUnusedBurstCurve(float x)
{
    return LookupCurve(&g_burstCurves[1], x);
}

/* @implements 0x0e424c us LookupColorMixCurve
   WHAT IT DOES: Looks up the colour mix curve. */
float LookupColorMixCurve(float x)
{
    return LookupCurve(&g_burstCurves[2], x);
}

/* @implements 0x0e426c us LookupDimCurve
   WHAT IT DOES: Looks up the dimming curve. */
float LookupDimCurve(float x)
{
    return LookupCurve(&g_burstCurves[3], x);
}
