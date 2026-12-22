/* The table interpolation (retail 0x0c801c to 0x0c80a8, the object file before the engine
   sound): a 128-entry float table sampled every 10 units, read with linear interpolation. */

/* @implements 0x0c801c us EngineTableLerp
   WHAT IT DOES: The value of table t at x, interpolated between its entries every 10 units;
   x below 0 gives the first entry, x at or past the last step the last (entry 127). */
float EngineTableLerp(void *unused, int x, float *t)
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
