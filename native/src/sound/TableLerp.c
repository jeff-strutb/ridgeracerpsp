/* Reading a table of 128 values that stand 10 units apart. */
#include "sound/SoundMath.h"

/* @from 0x0c801c
   The value of table t at x, interpolated; x below 0 gives the first value, x at or past the last
   step the last. */
float EngineTableLerp(int x, const float *t)
{
    int i = x / 10;
    float lo, d, w, a;

    if (i >= 127)
        return t[127];
    if (x < 0)
        return t[0];
    lo = (float)(i * 10);
    d = (float)x - lo;
    w = (float)(i * 10 + 10) - lo;
    a = t[i];
    return d * (t[i + 1] - a) / w + a;
}
