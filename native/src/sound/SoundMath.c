/* The sound library's helpers: giving a bus's effect to the mixer, and the maths the 3D sound object
   uses: cosine, arc cosine and arc tangent from piecewise polynomial tables, 3D vector difference,
   normalisation, cross and dot products, length, the listener view matrix and a transform by it.
   The arc cosine and arc tangent are those of the math library, over tables of their own. */
#include <math.h>

#include "rr/rr_audio.h"
#include "sound/SoundBus.h"
#include "sound/SoundMath.h"

/* The listener's view matrix, points on the left. */
static Mat44 g_sound3DViewMatrix;

/* Gives effect i's settings to the reverb: its type and how much is heard on either side. */
static int ApplyFx(uint8_t i)
{
    FxDef *d = GetFxDef(i);

    if (!d)
        return 0;
    aud_reverb_type(d->v.type - 1);
    aud_reverb_on(1, 1);
    aud_reverb_volume(d->v.volL, d->v.volR);
    return 0;
}

/* @from 0x11529c
   Mixes bus 1 up its chain and gives the first effect it sends to to the reverb. Returns the
   mix's error, else 0. */
int ApplyFirstBusFx(void)
{
    BusMix m;
    int r = MixBusChain(1, &m);

    if (r < 0)
        return r;
    return ApplyFx(m.fx[0]);
}

/* @from 0x115304
   Gives effect i to the reverb. Returns 0. */
int ApplyFxSlot(uint8_t i)
{
    return ApplyFx(i);
}

/* @from 0x115354
   The cosine of x radians, on the vector unit (which takes quarter turns). */
float Sound3DCos(float x)
{
    return rr_vcos(x * 0.63661975f);
}

/* @from 0x115380
   The arc cosine of x: a cubic per 1/32 of |x| below 0.75, and above it twice
   the arc sine of sqrt((1 - |x|) / 2) the same way; pi minus that for negative x (pi
   subtracted in two parts). */
float Sound3DAcos(float x)
{
    float a = fabsf(x);
    int i;
    const float *c;
    float r;

    if (a < 0.75f) {
        i = rr_round(a * 32.0f);
        a = a - (float)i * 0.03125f;
        c = g_sound3DAcosTable[i];
        a = ((c[0] * a + c[1]) * a + c[2]) * a + c[3];
        if (x < 0.0f)
            return -8.90890988e-06f - a + 3.14160156f;
        return a;
    }
    a = sqrtf((1.0f - a) * 0.5f);
    i = rr_round(a * 32.0f);
    a = a - (float)i * 0.03125f;
    c = g_sound3DAsinTable[i];
    r = ((c[0] * a + c[1]) * a + c[2]) * a + c[3];
    a = r + r;
    if (x < 0.0f)
        return -8.90890988e-06f - a + 3.14160156f;
    return a;
}

/* @from 0x1154c4
   Out = a - b (3D). Returns out. */
Vec4 *Sound3DVecSub(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
    return out;
}

/* @from 0x1154dc
   Out = a normalised (3D; out's w is kept). Returns out. */
Vec4 *Sound3DVecNormalize(Vec4 *out, const Vec4 *a)
{
    float s = rr_rsq(a->x * a->x + a->y * a->y + a->z * a->z);

    out->x = a->x * s;
    out->y = a->y * s;
    out->z = a->z * s;
    return out;
}

/* @from 0x1154fc
   Out = a x b. Returns out. */
Vec4 *Sound3DVecCross(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    Vec3 r = v3_cross(v3_from4(*a), v3_from4(*b));

    out->x = r.x;
    out->y = r.y;
    out->z = r.z;
    return out;
}

/* @from 0x115514
   The 3D dot product of a and b. */
float Sound3DVecDot(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* @from 0x115534
   The length of a 3D vector. */
float Sound3DVecLength(const Vec4 *a)
{
    return rr_vsqrt(a->x * a->x + a->y * a->y + a->z * a->z);
}

/* @from 0x115554
   Out = the point in (w = 1) transformed by the view matrix. Returns out. */
Vec4 *Sound3DTransformPoint(Vec4 *out, const Vec4 *in)
{
    *out = mat44_vec4(&g_sound3DViewMatrix, v4_make(in->x, in->y, in->z, 1.0f));
    return out;
}

/* @from 0x115570
   Builds the view matrix looking from eye towards at with the given up vector: the side, up and
   back axes as columns, the eye moved to the origin. */
void Sound3DLoadViewMatrix(const Vec4 *eye, const Vec4 *at, const Vec4 *up)
{
    Vec4 u, z, x;
    float *m = g_sound3DViewMatrix.f;

    Sound3DVecNormalize(&u, up);
    Sound3DVecSub(&z, eye, at);
    Sound3DVecNormalize(&z, &z);
    Sound3DVecCross(&x, &u, &z);
    Sound3DVecNormalize(&x, &x);
    Sound3DVecCross(&u, &z, &x);
    m[0] = x.x;
    m[4] = x.y;
    m[8] = x.z;
    m[1] = u.x;
    m[5] = u.y;
    m[9] = u.z;
    m[2] = z.x;
    m[6] = z.y;
    m[10] = z.z;
    m[3] = 0;
    m[7] = 0;
    m[11] = 0;
    m[12] = -Sound3DVecDot(&x, eye);
    m[13] = -Sound3DVecDot(&u, eye);
    m[14] = -Sound3DVecDot(&z, eye);
    m[15] = 1.0f;
}

/* @from 0x1156bc
   The arc tangent of x in 0..1: a quintic per quarter. */
float Sound3DAtanKernel(float x)
{
    int i = rr_round(x * 4.0f);
    const float *c;

    x = x - (float)i * 0.25f;
    c = g_sound3DAtanTable[i];
    return ((((c[0] * x + c[1]) * x + c[2]) * x + c[3]) * x + c[4]) * x + c[5];
}

/* @from 0x115744
   The arc tangent of x: from the table directly up to |x| = 1, as pi/2 minus
   the arc tangent of 1/|x| above it, negated for negative x. */
float Sound3DAtan(float x)
{
    float a = fabsf(x);
    float r;
    float t;

    if (a <= 1.0f)
        t = Sound3DAtanKernel(a);
    else
        t = -4.45445494e-06f - Sound3DAtanKernel(1.0f / a) + 1.57080078f;
    r = t;
    if (x < 0.0f)
        r = -r;
    return r;
}
