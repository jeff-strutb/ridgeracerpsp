/* A fast power function object file (retail 0x0fa7f0 to 0x0fa900): x to the power 0.7 by a
   logarithm series and a Pade exponential, used by the sound code at 0x0bdc3c. */

/* The bits of a float variable. */
#define BITS(f) (*(int *)&(f))

/* @implements 0x0fa7f0 us Pow07
   WHAT IT DOES: Returns x to the power 0.7 (0 for x <= 0): splits x into a power of two and a
   mantissa in [0.5, 1), takes the natural logarithm from the series 2(t + t^3/3) with
   t = (m - 1)/(m + 1), scales it by 0.7, and rebuilds the power as 2^n times the Pade
   approximation (12 + 6y + y^2)/(12 - 6y + y^2) of e^y for the remainder y. */
float Pow07(float x)
{
    float t, y, b, m;
    int n;

    if (x <= 0.0f)
        return 0.0f;
    m = x;
    n = (BITS(m) >> 23) - 126;
    BITS(m) = 0x3f800000 - (n << 23);
    x = x * m;
    x = (x - 1.0f) / (x + 1.0f);
    t = x * x;
    y = x;
    x = x * t;
    y = y + x * 0.33333334f;
    x = (float)n * 0.6931472f + 2.0f * y;
    x = x * 0.7f;
    n = (int)(x * 1.442695f + (x >= 0.0f ? 0.5f : -0.5f));
    x = x - (float)n * 0.6931472f;
    t = x * x + 12.0f;
    b = x * 6.0f;
    y = (t + b) / (t - b);
    BITS(m) = BITS(y) + (n << 23);
    return m;
}
