/* A fast power function object file (retail 0x0fa7f0 to 0x0fa900): x to the power 0.7 by a
   logarithm series and a Pade exponential, used by the sound code at 0x0bdc3c. */

/* A float's bits. */
union Bits {
    float f;
    int i;
};

static __inline__ int FloatBits(float f)
{
    union Bits u;

    u.f = f;
    return u.i;
}

/* @draft 0x0fa7f0 us Pow07
   WHAT IT DOES: Returns x to the power 0.7 (0 for x <= 0): splits x into a power of two and a
   mantissa in [0.5, 1), takes the natural logarithm from the series 2(t + t^3/3) with
   t = (m - 1)/(m + 1), scales it by 0.7, and rebuilds the power as 2^n times the Pade
   approximation (12 + 6y + y^2)/(12 - 6y + y^2) of e^y for the remainder y.
   DRAFT: 6 words: retail reads the bits of x into v0 and those of the result into a0 (here v1 and v0),
   and copies the zero for the early return last before its branch. One shift variable for both
   uses of e << 23 puts e in v1 and is worse. */
float Pow07(float x)
{
    union Bits u;
    float t, y, b;
    int e, shift;

    e = (FloatBits(x) >> 23) - 126;
    u.i = 0x3f800000 - (e << 23);
    if (x <= 0.0f)
        return 0.0f;
    x = x * u.f;
    x = (x - 1.0f) / (x + 1.0f);
    t = x * x;
    y = x;
    x = x * t;
    y = y + x * 0.33333334f;
    x = (float)e * 0.6931472f + 2.0f * y;
    x = x * 0.7f;
    e = (int)(x * 1.442695f + (x >= 0.0f ? 0.5f : -0.5f));
    x = x - (float)e * 0.6931472f;
    t = x * x + 12.0f;
    b = x * 6.0f;
    y = (t + b) / (t - b);
    shift = e << 23;
    e = FloatBits(y);
    u.i = e + shift;
    return u.f;
}
