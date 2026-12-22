/* CurveTable.h: cubic Bezier curves looked up by their x, and the four that shape a firework's burst over its
 * age, 0 to 1.
 */
#ifndef RACE_CURVETABLE_H
#define RACE_CURVETABLE_H

#include "rr/rr_types.h"

typedef struct Curve {
    float x[4];
    float y[4];
} Curve;
RR_SIZE32(Curve, 0x20);

extern const Curve g_burstCurves[4] RR_DATA(0x1d54bc);

float BezierCoordinate(float t, const float p[4]);
float LookupCurve(const Curve *c, float x);
float LookupSizeCurve(float x);
float LookupUnusedBurstCurve(float x);
float LookupColorMixCurve(float x);
float LookupDimCurve(float x);

#endif
