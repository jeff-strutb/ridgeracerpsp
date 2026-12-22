/* The curve of an engine sound: ten control points (their places and values) joined by a uniform cubic
   B-spline, eight steps from one to the next. It is evaluated at a step, and inverted: the step
   whose place reaches an input is found by halving, and the value interpolated there. */
#include "sound/SoundEmitter.h"

float g_engineCurvePoints[2][10];

/* @from 0x0ca0bc
   Evaluates both rows of the curve at a step (eight steps to a control point):
   the control points around it, held at the ends, weighted by w. */
void EvaluateEngineCurve(int step, float *a, float *b)
{
    static const float w[32] = {
        0.000325521f, 0.002604167f, 0.008789063f, 0.020833332f, 0.040690105f, 0.0703125f, 0.11165365f, 0.16666667f,
        0.23600261f, 0.31510416f, 0.39811197f, 0.47916666f, 0.5524089f, 0.6119792f, 0.65201825f, 0.6666667f,
        0.65201825f, 0.6119792f, 0.5524089f, 0.47916666f, 0.39811197f, 0.31510416f, 0.23600261f, 0.16666667f,
        0.11165365f, 0.0703125f, 0.040690105f, 0.020833332f, 0.008789063f, 0.002604167f, 0.000325521f, 0.0f,
    };
    int i = step / 8 - 1;
    int j = step - i * 8 + 15;

    *a = 0;
    *b = 0;
    while (j >= 0) {
        int k = i++;

        if (k < 0)
            k = 0;
        else if (k >= 10)
            k = 9;
        *a += g_engineCurvePoints[0][k] * w[j];
        *b += g_engineCurvePoints[1][k] * w[j];
        j = step - i * 8 + 15;
    }
}

/* @from 0x0ca1a8
   Inverts the curve. Loads the ten control points of both rows from two int16_t
   arrays, then finds the segment (1..9) and the sub-step (1..8) whose first value reaches x
   by halving, evaluating the curve at each probe, and linearly interpolates the second value
   between the two surrounding samples. Inputs at or below the first sample or at or above
   the last return the end values. */
#define PROBE(i) EvaluateEngineCurve((i), &r1[(i)], &r2[(i)])

float InvertEngineCurve(int xi, const int16_t *a, const int16_t *b)
{
    float r1[76];
    float r2[76];
    float x = xi;
    int i, base, n;

    for (i = 0; i < 10; i++) {
        g_engineCurvePoints[0][i] = a[i];
        g_engineCurvePoints[1][i] = b[i];
    }
    EvaluateEngineCurve(-8, &r1[0], &r2[0]);
    if (x <= r1[0])
        return r2[0];
    EvaluateEngineCurve(80, &r1[72], &r2[72]);
    if (r1[72] <= x)
        return r2[72];
    PROBE(32);
    if (r1[32] < x) {
        PROBE(48);
        if (r1[48] < x) {
            PROBE(56);
            if (r1[56] < x) {
                PROBE(64);
                i = r1[64] < x ? 9 : 8;
            } else
                i = 7;
        } else {
            PROBE(40);
            i = r1[40] < x ? 6 : 5;
        }
    } else {
        PROBE(16);
        if (r1[16] < x) {
            PROBE(24);
            i = r1[24] < x ? 4 : 3;
        } else {
            PROBE(8);
            i = r1[8] < x ? 2 : 1;
        }
    }
    i--;
    base = i * 8;
    i = base + 4;
    EvaluateEngineCurve(i, &r1[i], &r2[i]);
    if (r1[i] < x) {
        i = base + 6;
        EvaluateEngineCurve(i, &r1[i], &r2[i]);
        if (r1[i] < x) {
            i = base + 7;
            EvaluateEngineCurve(i, &r1[i], &r2[i]);
            n = r1[i] < x ? 8 : 7;
        } else {
            i = base + 5;
            EvaluateEngineCurve(i, &r1[i], &r2[i]);
            n = r1[i] < x ? 6 : 5;
        }
    } else {
        i = base + 2;
        EvaluateEngineCurve(i, &r1[i], &r2[i]);
        if (r1[i] < x) {
            i = base + 3;
            EvaluateEngineCurve(i, &r1[i], &r2[i]);
            n = r1[i] < x ? 4 : 3;
        } else {
            i = base + 1;
            EvaluateEngineCurve(i, &r1[i], &r2[i]);
            n = r1[i] < x ? 2 : 1;
        }
    }
    n--;
    i = base + n;
    return (x - r1[i]) * (r2[i + 1] - r2[i]) / (r1[i + 1] - r1[i]) + r2[i];
}
