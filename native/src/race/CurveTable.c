/* CurveTable.c: cubic Bezier curves looked up by their x, and the four of a firework's burst. */
#include "race/CurveTable.h"

/* @from 0x0e40b8
   One coordinate of the curve at t. */
float BezierCoordinate(float t, const float p[4])
{
    float u = 1.0f - t;
    float w[4];
    w[0] = u * u * u;
    w[1] = 3.0f * u * u * t;
    w[2] = 3.0f * u * t * t;
    w[3] = t * t * t;
    return p[0] * w[0] + p[1] * w[1] + p[2] * w[2] + p[3] * w[3];
}

/* @from 0x0e4128
   The curve's y where its x first reaches the argument, in 256 steps; its last y if it never does. A y
   outside 0..1 becomes the end's on that side. */
float LookupCurve(const Curve *c, float x)
{
    for (float t = 0.0f; t < 1.0f; t += 0.00390625f) {
        if (x <= BezierCoordinate(t, c->x)) {
            float y = BezierCoordinate(t, c->y);
            if (y < 0.0f)
                y = c->y[0];
            if (1.0f < y)
                y = c->y[3];
            return y;
        }
    }
    return c->y[3];
}

/* @from 0x0e420c
   The sparks' size. */
float LookupSizeCurve(float x) { return LookupCurve(&g_burstCurves[0], x); }

/* @from 0x0e422c
   Its value is not used. */
float LookupUnusedBurstCurve(float x) { return LookupCurve(&g_burstCurves[1], x); }

/* @from 0x0e424c
   How far from the first colour to the second. */
float LookupColorMixCurve(float x) { return LookupCurve(&g_burstCurves[2], x); }

/* @from 0x0e426c
   The dimming. */
float LookupDimCurve(float x) { return LookupCurve(&g_burstCurves[3], x); }
