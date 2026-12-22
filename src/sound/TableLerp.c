/* The table interpolation (retail 0x0c801c to 0x0c80a8, the object file before the engine
   sound): a 128-entry float table sampled every 10 units, read with linear interpolation. */

/* @draft 0x0c801c us f_0c801c
   WHAT IT DOES: The value of table t at x, interpolated between its entries every 10 units;
   x below 0 gives the first entry, x at or past the last step the last (entry 127).
   DRAFT: 6 words: retail loads t[i] into f3, the register of lo, after both subtractions; here into f4,
   ahead of them. With t[i] put in lo it takes f3, but the conversions change order: 12 words. */
float f_0c801c(void *unused, int x, float *t)
{
    int i = x / 10;
    float lo, d, w;

    if (i >= 127)
        return t[127];
    if (x < 0)
        return t[0];
    lo = (float)(i * 10);
    d = (float)x - lo;
    w = (float)(i * 10 + 10) - lo;
    return d * (t[i + 1] - t[i]) / w + t[i];
}
