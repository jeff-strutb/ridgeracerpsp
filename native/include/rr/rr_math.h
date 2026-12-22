/* rr_math.h: vectors, angles, quaternions and matrices, and the game's whole math library.
 *
 * Matrices hold their basis vectors as rows, one after the other in memory, and the translation as
 * the fourth row. A point is a row vector on the left: p' = p.x * row0 + p.y * row1 + p.z * row2
 * + row3. gfx_matrix takes the same sixteen floats (Mat44.f).
 */
#ifndef RR_MATH_H
#define RR_MATH_H

#include <math.h>
#include "rr/rr_types.h"

/* The original keeps its Vec4 and Matrix on 16-byte boundaries. That only matters where a record's
   layout is compared with the original's; the port itself needs no more than a float's alignment. */
#if defined(RR_LAYOUT32) || defined(RR_LIFT)
#define RR_QUAD __attribute__((aligned(16)))
#else
#define RR_QUAD
#endif

/* ---- types ---- */
typedef struct Vec2 { float x, y; } Vec2;
typedef struct Vec3 { float x, y, z; } Vec3;
/* Vec4U is the same type as Vec4 for a field the original does not keep on a 16-byte boundary. */
typedef struct Vec4U { float x, y, z, w; } Vec4U;
typedef Vec4U Vec4 RR_QUAD;
typedef struct Quat { float x, y, z, w; } Quat;
typedef struct Angle { float a; } Angle;                /* radians */
typedef struct Euler { float a[3]; int32_t order; } Euler;  /* angles about x, y, z; axis order code */

typedef struct Mat33 {
    union { float m[3][3]; float f[9]; Vec3 r[3]; };
} Mat33;
typedef struct Mat34 {                                  /* a 3x3 matrix, rows padded to four floats */
    union { float m[3][4]; float f[12]; Vec4U r[3]; };
} Mat34;
typedef struct Mat43 {                                  /* rotation and translation, rows of three */
    union { float m[4][3]; float f[12]; Vec3 r[4]; struct { Mat33 rot; Vec3 t; }; };
} Mat43;
typedef struct Mat44 {
    union {
        float m[4][4]; float f[16]; Vec4U r[4];
        struct { Mat34 rot; Vec4U t; };
        struct { float xx, xy, xz, xw, yx, yy, yz, yw, zx, zy, zz, zw, tx, ty, tz, tw; };
    };
} Mat44;
typedef Mat44 Mat43p;           /* a Mat43 with rows padded to four floats: the pad is not kept */
typedef Mat44 Matrix RR_QUAD;   /* the same type as Mat44, on a 16-byte boundary */

RR_SIZE32(Vec3, 12);
RR_SIZE32(Vec4, 16);
RR_SIZE32(Quat, 16);
RR_SIZE32(Euler, 16);
RR_SIZE32(Mat33, 36);
RR_SIZE32(Mat34, 48);
RR_SIZE32(Mat43, 48);
RR_SIZE32(Mat44, 64);

/* A vector as the array of its components, and the first three components of a Vec4 as a Vec3. */
static inline float *v3_f(Vec3 *v) { return &v->x; }
static inline const float *v3_cf(const Vec3 *v) { return &v->x; }
static inline float *v4_f(Vec4 *v) { return &v->x; }
static inline const float *v4_cf(const Vec4 *v) { return &v->x; }
static inline Vec3 *v4_xyz(Vec4 *v) { return (Vec3 *)v; }
static inline const Vec3 *v4_cxyz(const Vec4 *v) { return (const Vec3 *)v; }

/* ---- constants ---- */
#define RR_PI           3.14159274f
#define RR_HALF_PI      1.57079637f
#define RR_TWO_PI       6.28318548f
#define RR_RAD_TO_QUARTER 0.636619772f  /* 2 / pi: radians to the vector unit's quarter turns */

/* ---- scalars ---- */
static inline float rr_absf(float x) { return fabsf(x); }
static inline float rr_minf(float a, float b) { return a < b ? a : b; }
static inline float rr_maxf(float a, float b) { return a > b ? a : b; }
static inline float rr_clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline int32_t rr_mini(int32_t a, int32_t b) { return a < b ? a : b; }
static inline int32_t rr_maxi(int32_t a, int32_t b) { return a > b ? a : b; }
static inline int32_t rr_clampi(int32_t x, int32_t lo, int32_t hi) { return x < lo ? lo : x > hi ? hi : x; }
/* Saturation to [0, 1] and [-1, 1] (vsat0, vsat1). */
static inline float rr_sat0(float x) { return rr_clampf(x, 0.0f, 1.0f); }
static inline float rr_sat1(float x) { return rr_clampf(x, -1.0f, 1.0f); }
/* 1 / x, 1 / sqrt(x) and sqrt(x) (vrcp, vrsq, vsqrt). The vector unit takes a number too small for a normal
   float as 0. */
static inline float rr_ftz(float x) { return fabsf(x) < 1.17549435e-38f ? x * 0.0f : x; }
static inline float rr_rcp(float x) { return 1.0f / rr_ftz(x); }
static inline float rr_rsq(float x) { return 1.0f / sqrtf(rr_ftz(x)); }
static inline float rr_vsqrt(float x) { return fabsf(sqrtf(rr_ftz(x))); }

/* A float to the nearest integer, halves to the even one (cvt.w.s in the default rounding mode);
   out of range as rr_f2i. */
static inline int32_t rr_round(float f)
{
    int32_t i;
    float d;
    if (!(fabsf(f) < 8388608.0f))
        return rr_f2i(f);
    i = (int32_t)f;
    d = f - (float)i;
    if (d > 0.5f || (d == 0.5f && (i & 1))) i++;
    else if (d < -0.5f || (d == -0.5f && (i & 1))) i--;
    return i;
}

/* The vector unit's sine and cosine (vsin, vcos, vrot): the angle is in quarter turns, taken as the unit
   takes it, in whole steps of 2^-23 of a quarter turn towards 0. Whole quarter turns give exactly 0 and 1,
   and the sine of -q is exactly minus that of q. */
static inline uint32_t rr_quarter_steps(float q)
{
    float a = fmodf(fabsf(q), 4.0f);
    return (uint32_t)rr_f2i(a * 8388608.0f) & 0x1ffffff;    /* 2^23 to the quarter turn */
}
double rr_sin(double x);            /* radians (system/rr_libm.c) */
static inline float rr_step_sine(uint32_t n)
{
    return n == 0x800000 ? 1.0f : (float)rr_sin((double)n * (1.57079632679489661923 / 8388608.0));
}
static inline float rr_vsin(float q)
{
    uint32_t n = rr_quarter_steps(q);
    bool neg = (q < 0.0f) != (n >= 0x1000000);
    if (!(fabsf(q) <= 3.40282347e+38f))
        return q - q;           /* not a number */
    n &= 0xffffff;
    if (n > 0x800000)
        n = 0x1000000 - n;
    return neg ? -rr_step_sine(n) : rr_step_sine(n);
}
static inline float rr_vcos(float q)
{
    uint32_t n = rr_quarter_steps(q);
    bool neg = n >= 0x1000000;
    if (!(fabsf(q) <= 3.40282347e+38f))
        return q - q;           /* not a number */
    n &= 0xffffff;
    if (n > 0x800000) {
        n = 0x1000000 - n;
        neg = !neg;
    }
    return neg ? -rr_step_sine(0x800000 - n) : rr_step_sine(0x800000 - n);
}

/* ---- the vector unit's operations on values ---- */
static inline Vec3 v3_make(float x, float y, float z) { Vec3 r = { x, y, z }; return r; }
static inline Vec3 v3_add(Vec3 a, Vec3 b) { return v3_make(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline Vec3 v3_sub(Vec3 a, Vec3 b) { return v3_make(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline Vec3 v3_mul(Vec3 a, Vec3 b) { return v3_make(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline Vec3 v3_scale(Vec3 a, float s) { return v3_make(a.x * s, a.y * s, a.z * s); }
static inline Vec3 v3_neg(Vec3 a) { return v3_make(-a.x, -a.y, -a.z); }
static inline float v3_dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline Vec3 v3_cross(Vec3 a, Vec3 b)
{
    return v3_make(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline float v3_len(Vec3 a) { return rr_vsqrt(v3_dot(a, a)); }
static inline Vec3 v3_norm(Vec3 a) { return v3_scale(a, rr_rsq(v3_dot(a, a))); }
static inline Vec3 v3_lerp(Vec3 a, Vec3 b, float t) { return v3_add(a, v3_scale(v3_sub(b, a), t)); }
static inline Vec3 v3_min(Vec3 a, Vec3 b)
{
    return v3_make(rr_minf(a.x, b.x), rr_minf(a.y, b.y), rr_minf(a.z, b.z));
}
static inline Vec3 v3_max(Vec3 a, Vec3 b)
{
    return v3_make(rr_maxf(a.x, b.x), rr_maxf(a.y, b.y), rr_maxf(a.z, b.z));
}

static inline Vec4 v4_make(float x, float y, float z, float w) { Vec4 r = { x, y, z, w }; return r; }
static inline Vec4 v4_from3(Vec3 a, float w) { return v4_make(a.x, a.y, a.z, w); }
static inline Vec3 v3_from4(Vec4 a) { return v3_make(a.x, a.y, a.z); }
static inline Vec4 v4_add(Vec4 a, Vec4 b) { return v4_make(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w); }
static inline Vec4 v4_sub(Vec4 a, Vec4 b) { return v4_make(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w); }
static inline Vec4 v4_mul(Vec4 a, Vec4 b) { return v4_make(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w); }
static inline Vec4 v4_scale(Vec4 a, float s) { return v4_make(a.x * s, a.y * s, a.z * s, a.w * s); }
static inline float v4_dot(Vec4 a, Vec4 b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }

static inline Mat44 mat44_identity(void)
{
    Mat44 r = { { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } } } };
    return r;
}
/* a then b: p * (a * b). "vmmul.q Md, Ma, Mb" on matrices loaded row by row into C.00, C.10... is
   mat44_mul(b, a). */
static inline Mat44 mat44_mul(const Mat44 *a, const Mat44 *b)
{
    Mat44 r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r.m[i][j] = a->m[i][0] * b->m[0][j] + a->m[i][1] * b->m[1][j] + a->m[i][2] * b->m[2][j]
                      + a->m[i][3] * b->m[3][j];
    return r;
}
/* The product of the upper left 3x3 parts (vmmul.t). The rest of the result is the identity's. */
static inline Mat44 mat44_mul3(const Mat44 *a, const Mat44 *b)
{
    Mat44 r = mat44_identity();
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            r.m[i][j] = a->m[i][0] * b->m[0][j] + a->m[i][1] * b->m[1][j] + a->m[i][2] * b->m[2][j];
    return r;
}
static inline Mat44 mat44_transpose(const Mat44 *a)
{
    Mat44 r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r.m[i][j] = a->m[j][i];
    return r;
}
/* v * m with all four components: "vtfm4.q d, E700, v" when M700 was loaded row by row. */
static inline Vec4 mat44_vec4(const Mat44 *m, Vec4 v)
{
    return v4_make(v.x * m->m[0][0] + v.y * m->m[1][0] + v.z * m->m[2][0] + v.w * m->m[3][0],
                   v.x * m->m[0][1] + v.y * m->m[1][1] + v.z * m->m[2][1] + v.w * m->m[3][1],
                   v.x * m->m[0][2] + v.y * m->m[1][2] + v.z * m->m[2][2] + v.w * m->m[3][2],
                   v.x * m->m[0][3] + v.y * m->m[1][3] + v.z * m->m[2][3] + v.w * m->m[3][3]);
}
/* The rows' dot products with v (the transposed product): "vtfm4.q d, M700, v". */
static inline Vec4 mat44_vec4_t(const Mat44 *m, Vec4 v)
{
    return v4_make(m->m[0][0] * v.x + m->m[0][1] * v.y + m->m[0][2] * v.z + m->m[0][3] * v.w,
                   m->m[1][0] * v.x + m->m[1][1] * v.y + m->m[1][2] * v.z + m->m[1][3] * v.w,
                   m->m[2][0] * v.x + m->m[2][1] * v.y + m->m[2][2] * v.z + m->m[2][3] * v.w,
                   m->m[3][0] * v.x + m->m[3][1] * v.y + m->m[3][2] * v.z + m->m[3][3] * v.w);
}
/* A direction through the 3x3 part ("vtfm3.t d, E700, v"), through its transpose ("vtfm3.t d,
   M700, v"), and a point with the translation added. */
static inline Vec3 mat44_dir(const Mat44 *m, Vec3 v)
{
    return v3_make(v.x * m->m[0][0] + v.y * m->m[1][0] + v.z * m->m[2][0],
                   v.x * m->m[0][1] + v.y * m->m[1][1] + v.z * m->m[2][1],
                   v.x * m->m[0][2] + v.y * m->m[1][2] + v.z * m->m[2][2]);
}
static inline Vec3 mat44_dir_t(const Mat44 *m, Vec3 v)
{
    return v3_make(m->m[0][0] * v.x + m->m[0][1] * v.y + m->m[0][2] * v.z,
                   m->m[1][0] * v.x + m->m[1][1] * v.y + m->m[1][2] * v.z,
                   m->m[2][0] * v.x + m->m[2][1] * v.y + m->m[2][2] * v.z);
}
static inline Vec3 mat44_point(const Mat44 *m, Vec3 v)
{
    return v3_make(v.x * m->m[0][0] + v.y * m->m[1][0] + v.z * m->m[2][0] + m->m[3][0],
                   v.x * m->m[0][1] + v.y * m->m[1][1] + v.z * m->m[2][1] + m->m[3][1],
                   v.x * m->m[0][2] + v.y * m->m[1][2] + v.z * m->m[2][2] + m->m[3][2]);
}

/* ======================================================================== */
/* The library itself. A function that takes a destination returns it. The three-component
   operations on Vec4 leave the destination's w alone (the original stores whatever the vector
   register held). */

/* ---- Vector.c: 0x027c84 to 0x0281d8 ---- */
Vec2 *Vec2Add(Vec2 *d, const Vec2 *a, const Vec2 *b);
Vec2 *Vec2AddScalar(Vec2 *d, const Vec2 *a, float s);
Vec2 *Vec2Sub(Vec2 *d, const Vec2 *a, const Vec2 *b);   /* always zero: subtracts a from a */
Vec2 *Vec2SubScalar(Vec2 *d, const Vec2 *a, float s);
Vec2 *Vec2Mul(Vec2 *d, const Vec2 *a, const Vec2 *b);   /* scales both by b's x */
Vec2 *Vec2Scale(Vec2 *d, const Vec2 *a, float s);
Vec2 *Vec2Div(Vec2 *d, const Vec2 *a, float s);
float Vec2Length(const Vec2 *a);
Vec2 *Vec2Normalize(Vec2 *d, const Vec2 *a);
Vec4 *Vec3Add(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3AddScalar(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec3Sub(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3SubScalar(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec3Mul(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3Scale(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec3Div(Vec4 *d, const Vec4 *a, float s);
float Vec3Dot(const Vec4 *a, const Vec4 *b);
Vec4 *Vec3Cross(Vec4 *d, const Vec4 *a, const Vec4 *b);
float Vec3Length(const Vec4 *a);
Vec4 *Vec3Normalize(Vec4 *d, const Vec4 *a);
Vec4 *Vec3TransformPoint(Vec4 *d, const Vec4 *a);       /* by the current transform, w = 1 */
Vec4 *Vec3TransformDirection(Vec4 *d, const Vec4 *a);
int Vec3Project(Vec4 *d, const Vec4 *a);                /* 0 when w comes out zero */
Vec4 *Vec4Add(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec4AddScalar(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec4Sub(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec4SubScalar(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec4Mul(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec4Scale(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec4Div(Vec4 *d, const Vec4 *a, float s);
float Vec4Dot(const Vec4 *a, const Vec4 *b);
float Vec4Length(const Vec4 *a);
Vec4 *Vec4Normalize(Vec4 *d, const Vec4 *a);
Vec4 *Vec4Transform(Vec4 *d, const Vec4 *a);
float Vec4DotAlias(const Vec4 *a, const Vec4 *b);
float PlaneDistance(const Vec4 *plane, const Vec4 *p);
Vec4 *PlaneFromPointNormal(Vec4 *d, const Vec4 *p, const float *n);

/* ---- Vector3.cpp: 0x09b394 to 0x09b6a0 ---- */
void RotatePair(Angle a, float *x, float *y);
Vec3 *Vec3_RotateAxis(Vec3 *v, Angle a, int axis);
Vec3 *Vec3_SetCross(Vec3 *v, const Vec3 *a, const Vec3 *b);
float Vec3_Distance(const Vec3 *v, const Vec3 *b);
Vec3 *Vec3_SetLerp(Vec3 *v, const Vec3 *a, const Vec3 *b, float t);
Vec4 *Vec4_TransformInPlace(Vec4 *v, const Mat44 *m);   /* rows dot v (mat44_vec4_t) */
Vec4 *Vec4_SetProduct(Vec4 *v, const Vec4 *a, const Mat44 *m);
Vec4 *Vec4_SetTransposedProduct(Vec4 *v, const Mat44 *m, const Vec4 *a);

/* ---- VectorInline.c: 0x0a5d48 to 0x0a6990 ---- */
/* Element (column i, row j): &m->m[j][i]. */
float *MatElementPtr(Mat44 *m, int i, int j);
float *MatElementPtr2(Mat44 *m, int i, int j);
float MatElement(const Mat44 *m, int i, int j);
float *MatElementPtr3(Mat44 *m, int i, int j);
Vec4 *Vec3NegateSelf(Vec4 *d);
Vec4 *Vec3AddSelf(Vec4 *d, const Vec4 *b);
Vec4 *Vec3SubSelf(Vec4 *d, const Vec4 *b);
Vec4 *Vec3MulSelf(Vec4 *d, const Vec4 *b);
Vec4 *Vec3ScaleSelf(Vec4 *d, float s);
Vec4 *Vec3DivSelf(Vec4 *d, float s);
Vec4 *Vec3AddInl(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3SubInl(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3ScaleInl(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec3DivInl(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec3ScaleInlRev(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec3MulInl(Vec4 *d, const Vec4 *a, const Vec4 *b);
float Vec3LengthSq(const Vec4 *a);
float Vec3DotInl(const Vec4 *a, const Vec4 *b);
Vec4 *Vec3CrossInl(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec4NegateSelf(Vec4 *d);
Vec4 *Vec4AddSelf(Vec4 *d, const Vec4 *b);
Vec4 *Vec4SubSelf(Vec4 *d, const Vec4 *b);
Vec4 *Vec4ScaleSelf(Vec4 *d, float s);
Vec4 *Vec4DivSelf(Vec4 *d, float s);
Vec4 *Vec4Negate(Vec4 *d, const Vec4 *a);
Vec4 *PointAdd(Vec4 *d, const Vec4 *a, const Vec4 *b);  /* the Point functions set w to 1 */
Vec4 *PointSub(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *PointScale(Vec4 *d, const Vec4 *a, float s);
Vec4 *PointDiv(Vec4 *d, const Vec4 *a, float s);
Vec4 *PointScaleRev(Vec4 *d, const Vec4 *a, float s);
Vec4 *PointSetOrigin(Vec4 *d);
Vec4 *Vec4NegateSelf2(Vec4 *d);
Vec4 *Vec3NegateSelf2(Vec4 *d);
Vec4 *Vec4AddSelfFp(Vec4 *d, const float *a);
Vec4 *Vec4SubSelfFp(Vec4 *d, const float *a);
Vec4 *Vec4ScaleSelfFp(Vec4 *d, float s);
Vec4 *Vec4DivSelfFp(Vec4 *d, float s);
float Vec4LengthSqFp(const Vec4 *a);
Vec4 *PointNegateXyz(Vec4 *d, const Vec4 *a);           /* keeps a's w */
Vec4 *Vec4Negate2(Vec4 *d, const Vec4 *a);
Vec4 *Vec4AddFp(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec4SubFp(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec4ScaleFp(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec4DivFp(Vec4 *d, const Vec4 *a, float s);
Vec4 *Vec4ScaleFp2(Vec4 *d, const Vec4 *a, float s);
_Noreturn void TrapUnreachable(void);
Vec4 *Vec3SetLength(Vec4 *d, float s);
Vec4 *Vec3NormalizeSelf(Vec4 *d);
/* A const Vec4 * named m is a rotation's three rows, or a matrix's four. */
Vec4 *Vec3RotateSelf(Vec4 *d, const Vec4 *m);           /* rows dot d */
float Vec3LengthInl(const Vec4 *a);
Vec4 *Vec3NormalizeInl(Vec4 *d, const Vec4 *a);
Vec4 *Vec3Rotate(Vec4 *d, const Vec4 *a, const Vec4 *m);            /* rows dot a */
Vec4 *Vec3RotateTranspose(Vec4 *d, const Vec4 *a, const Vec4 *m);   /* a * m */
float Vec3Distance(const Vec4 *a, const Vec4 *b);
void LookAtRows(const Vec4 *eye, const Vec4 *at, Vec4 *m);
void LookAtRowsUp(const Vec4 *eye, const Vec4 *at, const Vec4 *up, Vec4 *m);
Vec4 *Vec3Lerp(Vec4 *d, const Vec4 *a, const Vec4 *b, float t);     /* never writes d */
void PointDivideByW(Vec4 *d);
Vec4 *Vec4TransformSelf(Vec4 *d, const Vec4 *m);        /* rows dot d */
Vec4 *PointTransform(Vec4 *d, const Vec4 *a, const Vec4 *m);
Vec4 *OrthonormalizeRows(Vec4 *m, int k);
Vec4 *RotationMulSelf(Vec4 *d, const Vec4 *m);          /* d = m * d */
Vec4 *LookAlongRows(Vec4 *m, const Vec4 *dir);
Vec4 *LookAlongRowsUp(Vec4 *m, const Vec4 *dir, const Vec4 *u);

/* ---- AngleWrap.c: 0x0af380 to 0x0af678 ---- */
/* The periods, set when a course is loaded (race/CourseAreas.c): its length in points and in segments. */
extern float g_fullTurn, g_halfTurn;
extern int32_t g_intPeriod, g_intHalfPeriod, g_intPeriod2, g_intHalfPeriod2;
float AngleDiffWrap(const float *a, const float *b);
float AngleDiffWrapReverse(const float *a, const float *b);
float AngleWrapTurn(const float *a);
int32_t IntAngleDiffWrap(const int32_t *a, const int32_t *b);
int32_t IntWrapPeriod(const int32_t *a);
int32_t IntWrapPeriod2(const int32_t *a);
/* A step table is the value list of a course's polygon set (race area): -1 for the key 0xffff. */
struct PolySet;
int32_t LookupStepTable(const struct PolySet *t, const uint16_t *key);

/* ---- FastMath.c: 0x099b98 to 0x09ab88 ---- */
/* Cubic pieces ((c0 * t + c1) * t + c2) * t + c3, quintic ones for the arc tangent. */
extern const float g_sinStepTable[202][4] RR_DATA(0x1aa700);
extern const float g_cosStepTable[101][4] RR_DATA(0x1ab3a0);
extern const float g_atanStepTable[5][6] RR_DATA(0x1ab9f0);
Angle *WrapAngleSplitTurn(Angle *p);
float SinTable(float x);
float SinTableHalfTurn(float x);
float CosTable(float x);
float CosTableHalfTurn(float x);
float SinPolyReduced(float x);
float SinPolyHalfTurn(float x);
float CosPolyReduced(float x);
float CosPolyHalfTurn(float x);
float TanPoly(float x);
float AtanTableUnit(float x);
/* The original has AtanTable and Atan2Table twice; MathFunc.cpp's keep the names. */
float AtanStepTable(float x);                           /* 0x09a38c */
float Atan2StepTable(float y, float x);                 /* 0x09a420 */
float Atan2TableChecked(float y, float x);
float AtanPolyUnit(float x);
float AtanPoly(float x);
float Atan2PolyUnchecked(float y, float x);
float Atan2Poly(float y, float x);

/* ---- FastArcTrig.cpp: 0x09ab88 to 0x09ae9c ---- */
extern const float g_fastAcosTable[24][4] RR_DATA(0x1aba70);
extern const float g_fastAsinTable[24][4] RR_DATA(0x1abbf0);
float FastAcosTable(float x);
float FastAsinTable(float x);

/* ---- MathFunc.cpp: 0x0ccaec to 0x0cd4b4 ---- */
/* These round to the nearest piece, so an argument just under 0.75 takes the row after the 24th:
   in the original the next table's first row, kept here as a 25th. */
extern const float g_acosTable[25][4] RR_DATA(0x1ad730);
extern const float g_asinTable[25][4] RR_DATA(0x1ad8b0);
extern const float g_atanTable[5][6] RR_DATA(0x1ada30);
Angle *WrapAngle(Angle *p);
float SinPoly(float x);
float CosPoly(float x);
float TanSeries(float x);
float AsinSeries(float x);
float AcosSeries(float x);
float AcosTable(float x);
float AsinTable(float x);
float AtanTable(float x);                               /* 0x0cd12c */
float AtanKernel(float t);
float Atan2Table(float y, float x);                     /* 0x0cd238 */
float TanRational(float x);

/* ---- Mat44: Matrix44.cpp ---- */
Mat44 *Mat44_FromScale(Mat44 *m, float s);              /* diagonal s, all four */
Mat44 *Mat44_FromTransposed(Mat44 *m, const float (*src)[4]);
Mat44 *Mat44_FromMat33(Mat44 *m, const Mat33 *s);
Mat44 *Mat44_FromMat34(Mat44 *m, const Mat34 *s);
Mat44 *Mat44_FromMat43(Mat44 *m, const Mat43 *s);
Mat44 *Mat44_FromMat43p(Mat44 *m, const Mat43p *s);
Mat44 *Mat44_SetIdentity(Mat44 *m);
Mat44 *Mat44_Invert(Mat44 *m);
float Mat44_Determinant(const Mat44 *m);
Mat44 *Mat44_SetProduct(Mat44 *m, const Mat44 *a, const Mat44 *b);  /* mat44_mul(b, a) */
Vec3 *Mat44_Row(Mat44 *m, int i);
Vec3 *Mat44_XAxis(Mat44 *m);
Vec3 *Mat44_YAxis(Mat44 *m);
Vec3 *Mat44_ZAxis(Mat44 *m);
const Vec3 *Mat44_RowConst(const Mat44 *m, int i);
const Vec3 *Mat44_XAxisConst(const Mat44 *m);
const Vec3 *Mat44_YAxisConst(const Mat44 *m);
const Vec3 *Mat44_ZAxisConst(const Mat44 *m);

/* ---- Mat33: Matrix33.cpp ---- */
/* Row orders for the orthonormalisation: kept, made perpendicular, replaced by the cross product. */
extern const int8_t Orthonormalize33RowOrder[6][3] RR_DATA(0x1ac118);
extern const int8_t OrthonormalizeRowOrder[6][3] RR_DATA(0x1ac12c);
Mat33 *Mat33_FromScale(Mat33 *m, float s);
Mat33 *Mat33_FromTransposed(Mat33 *m, const float (*src)[3]);
Mat33 *Mat33_FromElements(Mat33 *m, float xx, float yx, float zx, float xy, float yy, float zy,
                          float xz, float yz, float zz);    /* column by column */
Mat33 *Mat33_FromRows(Mat33 *m, const Vec3 *r0, const Vec3 *r1, const Vec3 *r2);
Mat33 *Mat33_FromMat33(Mat33 *m, const Mat33 *s);
Mat33 *Mat33_FromMat34(Mat33 *m, const Mat34 *s);
Mat33 *Mat33_FromMat44(Mat33 *m, const Mat44 *s);
Mat33 *Mat33_FromVMatrix(Mat33 *m, const Matrix *s);
Mat33 *Mat33_SetIdentity(Mat33 *m);
/* The original also writes a 1.0 after the crossed row: over the next row's x, or past the matrix. */
Mat33 *Mat33_Orthonormalize(Mat33 *m, int order);
float Mat33_Determinant(const Mat33 *m);
Mat33 *Mat33_SetInverse(Mat33 *m, const Mat33 *s);
Mat33 *Mat33_Transpose(Mat33 *m);
Mat33 Mat33_Transposed(const Mat33 *m);
Mat33 *Mat33_RotatePlane(Mat33 *m, Angle a, int i, int j);
Mat33 *Mat33_RotateX(Mat33 *m, Angle a);
Mat33 *Mat33_RotateY(Mat33 *m, Angle a);
Mat33 *Mat33_RotateZ(Mat33 *m, Angle a);
Mat33 *Mat33LookDirection(Mat33 *out, const Vec4 *dir);
Mat33 *Mat33LookDirWithUp(Mat33 *out, Vec4 dir, Vec4 up);
void Mat33LookToward(const Vec3 *eye, const Vec3 *target, Mat33 *out);
void Mat33LookTowardUp(const Vec3 *eye, const Vec3 *target, Vec4 up, Mat33 *out);
Vec3 *Vec3_SetTransposedProduct33(Vec3 *v, const Mat33 *m, const Vec3 *a);      /* a * m */
Vec3 *Vec3_SetTransposedProductViaCall33(Vec3 *v, const Mat33 *m, const Vec3 *a);
Vec3 *Vec3_SetProduct33(Vec3 *v, const Mat33 *m, const Vec3 *a);                /* rows dot a */

/* ---- Mat34: Matrix34.cpp ---- */
Mat34 *Mat34_FromScale(Mat34 *m, float s);
Mat34 *Mat34_FromTransposed(Mat34 *m, const float (*src)[3]);
Mat34 *Mat34_FromElements(Mat34 *m, float xx, float yx, float zx, float xy, float yy, float zy,
                          float xz, float yz, float zz);
Mat34 *Mat34_FromRows(Mat34 *m, const Vec3 *r0, const Vec3 *r1, const Vec3 *r2);
Mat34 *Mat34_FromMat34(Mat34 *m, const Mat34 *s);
Mat34 *Mat34_FromMat33(Mat34 *m, const Mat33 *s);
Mat34 *Mat34_FromMat43(Mat34 *m, const Mat43 *s);
Mat34 *Mat34_FromMat44(Mat34 *m, const Mat44 *s);
Mat34 *Mat34_SetIdentity(Mat34 *m);
Mat34 *Mat34_Orthonormalize(Mat34 *m, int order);
float Mat34_Determinant(const Mat34 *m);
Mat34 *Mat34_SetInverse(Mat34 *m, const Mat34 *s);
Mat34 *Mat34_Transpose(Mat34 *m);
Mat34 Mat34_Transposed(const Mat34 *m);
Mat34 *Mat34_RotatePlane(Mat34 *m, Angle a, int i, int j);
Mat34 *Mat34_RotateX(Mat34 *m, Angle a);
Mat34 *Mat34_RotateY(Mat34 *m, Angle a);
Mat34 *Mat34_RotateZ(Mat34 *m, Angle a);
Mat34 *Mat34LookDirection(Mat34 *out, const Vec4 *dir);
Mat34 *Mat34LookDirWithUp(Mat34 *out, Vec4 dir, Vec4 up);
void Mat34LookToward(const Vec3 *eye, const Vec3 *target, Mat34 *out);
void Mat34LookTowardUp(const Vec3 *eye, const Vec3 *target, Vec4 up, Mat34 *out);
Vec3 *Vec3_SetTransposedProduct34(Vec3 *v, const Mat34 *m, const Vec3 *a);
Vec3 *Vec3_SetTransposedProductViaCall34(Vec3 *v, const Mat34 *m, const Vec3 *a);
Vec3 *Vec3_SetProduct34(Vec3 *v, const Mat34 *m, const Vec3 *a);

/* ---- Mat43: Matrix43.cpp ---- */
Mat43 *Mat43_FromScale(Mat43 *m, float s);
Mat43 *Mat43_FromElements(Mat43 *m, float xx, float yx, float zx, float tx, float xy, float yy,
                          float zy, float ty, float xz, float yz, float zz, float tz);
Mat43 *Mat43_FromMat44(Mat43 *m, const Mat44 *s);
Mat43 *Mat43_FromEuler(Mat43 *m, const Euler *e);
Mat43 *Mat43_FromRotationVector(Mat43 *m, const Vec3 *r);
Mat43 *Mat43_FromQuat(Mat43 *m, const Quat *q);
Mat43 *Mat43_FromMat33(Mat43 *m, const Mat33 *r);
Mat43 *Mat43_FromMat34(Mat43 *m, const Mat34 *r);
Mat43 *Mat43_FromMat33Pos(Mat43 *m, const Mat33 *r, const Vec3 *t);
Mat43 *Mat43_FromMat34Pos(Mat43 *m, const Mat34 *r, const Vec3 *t);
Mat43 *Mat43_FromMat43p(Mat43 *m, const Mat43p *s);
Vec3 *Mat43_Translation(Mat43 *m);
Mat33 *Mat43_Rotation(Mat43 *m);
const Vec3 *Mat43_TranslationConst(const Mat43 *m);
const Mat33 *Mat43_RotationConst(const Mat43 *m);
Vec3 *Mat43_Row(Mat43 *m, int i);
const Vec3 *Mat43_RowConst(const Mat43 *m, int i);
Mat43 *Mat43_SetIdentity(Mat43 *m);
Mat43 *Mat43_RotatePlane(Mat43 *m, Angle a, int i, int j);
Mat43 *Mat43_RotateX(Mat43 *m, Angle a);
Mat43 *Mat43_RotateY(Mat43 *m, Angle a);
Mat43 *Mat43_RotateZ(Mat43 *m, Angle a);
float Mat43_Determinant(const Mat43 *m);
Mat43 Mat43_Inverted(const Mat43 *m);
Mat43 *Mat43_Invert(Mat43 *m);
Vec3 *Vec3_SetTransformedPoint43(Vec3 *v, const Mat43 *m, const Vec3 *a);
Vec3 *Vec3_SetTransformedPointViaCall43(Vec3 *v, const Mat43 *m, const Vec3 *a);

/* ---- Mat43p: Matrix43p.cpp ---- */
Mat43p *Mat43p_FromScale(Mat43p *m, float s);
Mat43p *Mat43p_FromElements(Mat43p *m, float xx, float yx, float zx, float tx, float xy, float yy,
                            float zy, float ty, float xz, float yz, float zz, float tz);
Mat43p *Mat43p_FromMat44(Mat43p *m, const Mat44 *s);
Mat43p *Mat43p_FromEuler(Mat43p *m, const Euler *e);
Mat43p *Mat43p_FromRotationVector(Mat43p *m, const Vec3 *r);
Mat43p *Mat43p_FromQuat(Mat43p *m, const Quat *q);
Mat43p *Mat43p_FromMat33(Mat43p *m, const Mat33 *r);
Mat43p *Mat43p_FromMat34(Mat43p *m, const Mat34 *r);
Mat43p *Mat43p_FromMat33Pos(Mat43p *m, const Mat33 *r, const Vec3 *t);
Mat43p *Mat43p_FromMat34Pos(Mat43p *m, const Mat34 *r, const Vec3 *t);
Mat43p *Mat43p_FromMat43(Mat43p *m, const Mat43 *s);
Vec3 *Mat43p_Translation(Mat43p *m);
Mat34 *Mat43p_Rotation(Mat43p *m);
const Vec3 *Mat43p_TranslationConst(const Mat43p *m);
const Mat34 *Mat43p_RotationConst(const Mat43p *m);
Vec3 *Mat43p_Row(Mat43p *m, int i);
const Vec3 *Mat43p_RowConst(const Mat43p *m, int i);
Mat43p *Mat43p_SetIdentity(Mat43p *m);
Mat43p *Mat43p_RotatePlane(Mat43p *m, Angle a, int i, int j);
Mat43p *Mat43p_RotateX(Mat43p *m, Angle a);
Mat43p *Mat43p_RotateY(Mat43p *m, Angle a);
Mat43p *Mat43p_RotateZ(Mat43p *m, Angle a);
float Mat43p_Determinant(const Mat43p *m);
Vec3 *Vec3_SetTransformedPoint43p(Vec3 *v, const Mat43p *m, const Vec3 *a);
Vec3 *Vec3_SetTransformedPointViaCall43p(Vec3 *v, const Mat43p *m, const Vec3 *a);

/* ---- MatrixProduct.cpp and RotationMath.cpp: products between the shapes ---- */
/* MulDAB<how>: d[k][i] is a dot product of a's row or column i (first word) with b's row or
   column k (second word). */
Mat33 *MulMat33Mat33Mat33RowRow(Mat33 *d, const Mat33 *a, const Mat33 *b);
Mat33 *MulMat33Mat33Mat33RowCol(Mat33 *d, const Mat33 *a, const Mat33 *b);
Mat33 *MulMat33Mat33Mat33ColRow(Mat33 *d, const Mat33 *a, const Mat33 *b);
Mat33 *MulMat33Mat33Mat33ColCol(Mat33 *d, const Mat33 *a, const Mat33 *b);
Mat34 *MulMat34Mat33Mat34ColRow(Mat34 *d, const Mat33 *a, const Mat34 *b);
Mat34 *MulMat34Mat33Mat34RowRow(Mat34 *d, const Mat33 *a, const Mat34 *b);
Mat34 *MulMat34Mat33Mat34ColCol(Mat34 *d, const Mat33 *a, const Mat34 *b);
Mat34 *MulMat34Mat33Mat34RowCol(Mat34 *d, const Mat33 *a, const Mat34 *b);
Mat43 *MulMat43Mat33Mat43RowRow(Mat43 *d, const Mat33 *a, const Mat43 *b);
Mat43 *MulMat43Mat33Mat43ColRow(Mat43 *d, const Mat33 *a, const Mat43 *b);
Mat44 *MulMat44Mat33Mat44ColRow(Mat44 *d, const Mat33 *a, const Mat44 *b);
Mat44 *MulMat44Mat33Mat44RowRow(Mat44 *d, const Mat33 *a, const Mat44 *b);
Mat33 *MulMat33Mat44Mat33ColRow(Mat33 *d, const Mat44 *a, const Mat33 *b);
Mat33 *MulMat33Mat44Mat33ColCol(Mat33 *d, const Mat44 *a, const Mat33 *b);
Mat33 *MulMat33Mat44Mat33RowRow(Mat33 *d, const Mat44 *a, const Mat33 *b);
Mat33 *MulMat33Mat44Mat33RowCol(Mat33 *d, const Mat44 *a, const Mat33 *b);
Mat34 *MulMat34Mat44Mat34RowRow(Mat34 *d, const Mat44 *a, const Mat34 *b);
Mat34 *MulMat34Mat44Mat34RowCol(Mat34 *d, const Mat44 *a, const Mat34 *b);
Mat43 *MulMat43Mat44Mat43ColRow(Mat43 *d, const Mat44 *a, const Mat43 *b);
Mat43 *MulMat43Mat44Mat43RowRow(Mat43 *d, const Mat44 *a, const Mat43 *b);
Mat44 *MulMat44Mat44Mat44RowRow(Mat44 *d, const Mat44 *a, const Mat44 *b);
Mat44 *MulMat44Mat44Mat44ColRow3(Mat44 *d, const Mat44 *a, const Mat44 *b);
Mat44 *MulMat44Mat44Mat44ColRow4(Mat44 *d, const Mat44 *a, const Mat44 *b);
Mat44 *MulMat44Mat44Mat44ColCol3(Mat44 *d, const Mat44 *a, const Mat44 *b);
/* Affine: a's translation row is added to the last result row. */
Mat44 *MulMat44Mat44Mat44ColRowAffine(Mat44 *d, const Mat44 *a, const Mat44 *b);
Mat44 *MulMat44Mat43Mat44ColRowAffine(Mat44 *d, const Mat43 *a, const Mat44 *b);
Mat43 *MulMat43Mat44Mat43ColRowAffine(Mat43 *d, const Mat44 *a, const Mat43 *b);
Mat43 *MulMat43Mat43Mat43ColRowAffine(Mat43 *d, const Mat43 *a, const Mat43 *b);
void MulMat33EmptyHook(void);
void MulMat33EmptyHook2(void);
void MulMat34EmptyHook(void);
void MulMat34EmptyHook2(void);

/* ---- RotationMath.cpp: inverses and vector products ---- */
Mat33 *Mat33Invert(Mat33 *m);
Mat34 *Mat34Invert(Mat34 *m);
Mat43p *Mat43pInvert(Mat43p *m);
Mat43p *Mat43pInverse(Mat43p *d, const Mat43p *s);
Mat43 *Mat43InvertRigid(Mat43 *m);
Mat43p *Mat43pInvertRigid(Mat43p *m);
Mat43 *Mat43InverseRigid(Mat43 *d, const Mat43 *s);
Mat43p *Mat43pInverseRigid(Mat43p *d, const Mat43p *s);
Vec3 *Vec3MulMat33(Vec3 *d, const Vec3 *a, const Mat33 *m);             /* rows dot a */
Vec3 *Vec3MulMat34(Vec3 *d, const Vec3 *a, const Mat34 *m);
Vec3 *Vec3MulMat33Transposed(Vec3 *d, const Vec3 *a, const Mat33 *m);   /* a * m */
Vec3 *Vec3MulMat34Transposed(Vec3 *d, const Vec3 *a, const Mat34 *m);
Vec4 *Vec4MulMat33InPlace(Vec4 *v, const Mat33 *m);
Vec4 *Vec4MulMat34InPlace(Vec4 *v, const Mat34 *m);

/* ---- RotationMath.cpp: conversions ---- */
/* Axis triples per order code, 0 to 5; the code's low bit is the parity that negates. */
extern const int8_t EulerAxisOrderTable[6][3] RR_DATA(0x1abf6c);
/* The smallest cosine of the middle angle before the gimbal fallback, and the small angle limits
   of the rotation vectors, are plain constants beside the functions that use them. */
void EulerToMat33(Mat33 *d, const Euler *e);
void EulerToMat33Dup(Mat33 *d, const Euler *e);
void EulerToMat34(Mat34 *d, const Euler *e);
void EulerToMat34Dup(Mat34 *d, const Euler *e);
void EulerToQuat(Quat *d, const Euler *e);
void EulerToQuatDup(Quat *d, const Euler *e);
void EulerToRotationVector(Vec4 *d, const Euler *e);
void EulerToRotationVectorDup(Vec4 *d, const Euler *e);
void Mat33ToEuler(Euler *d, const Mat33 *m, int order);
void Mat33ToEulerDup(Euler *d, const Mat33 *m, int order);
void Mat34ToEuler(Euler *d, const Mat34 *m, int order);
void Mat34ToEulerDup(Euler *d, const Mat34 *m, int order);
void QuatToEuler(Euler *d, const Quat *q, int order);
void QuatToEulerDup(Euler *d, const Quat *q, int order);
void RotationVectorToEuler(Euler *d, const Vec3 *r, int order);
void RotationVectorToEulerDup(Euler *d, const Vec3 *r, int order);
void QuatToMat33(Mat33 *d, const Quat *q);
void QuatToMat33Dup(Mat33 *d, const Quat *q);
void QuatToMat34(Mat34 *d, const Quat *q);
void QuatToMat34Dup(Mat34 *d, const Quat *q);
void Mat33ToQuatViaEuler(Quat *d, const Mat33 *m);
void Mat33ToQuatViaEulerDup(Quat *d, const Mat33 *m);
void Mat34ToQuatViaEuler(Quat *d, const Mat34 *m);
void Mat34ToQuatViaEulerDup(Quat *d, const Mat34 *m);
void RotationVectorToMat33(Mat33 *d, const Vec3 *r);
void RotationVectorToMat33Dup(Mat33 *d, const Vec3 *r);
void RotationVectorToMat34(Mat34 *d, const Vec3 *r);
void RotationVectorToMat34Dup(Mat34 *d, const Vec3 *r);
void Mat33ToRotationVector(Vec4 *d, const Mat33 *m);    /* the destination has four floats */
void Mat33ToRotationVectorDup(Vec4 *d, const Mat33 *m);
void Mat34ToRotationVector(Vec4 *d, const Mat34 *m);
void Mat34ToRotationVectorDup(Vec4 *d, const Mat34 *m);
void RotationVectorToQuat(Quat *d, const Vec3 *r);
void RotationVectorToQuatDup(Quat *d, const Vec3 *r);
void QuatToRotationVector(Vec4 *d, const Quat *q);
void QuatToRotationVectorDup(Vec4 *d, const Quat *q);
void AxisAngleToQuat(Quat *d, const Vec3 *axis, Angle a);
void AxisAngleToQuatDup(Quat *d, const Vec3 *axis, Angle a);

/* ---- Quaternion.cpp and RotationMath.cpp: quaternions ---- */
Quat *Quat_Normalize(Quat *q);
Quat *Quat_Invert(Quat *q);
Quat Quat_Inverse(const Quat *q);
float Quat_Norm(const Quat *q);
Quat *Quat_SetProduct(Quat *q, const Quat *a, const Quat *b);
Quat QuatRotateVector(const Quat *q, const Vec3 *v);    /* w = 1 */
Quat *QuatLerp(Quat *d, const Quat *a, const Quat *b, float t);
Quat *QuatLerpLongArc(Quat *d, const Quat *a, const Quat *b, float t);
Quat *QuatSlerpAngle(Quat *d, const Quat *a, const Quat *b, Angle t);
Quat *QuatSlerp(Quat *d, const Quat *a, const Quat *b, float t);
Quat *QuatSlerpLongArc(Quat *d, const Quat *a, const Quat *b, float t);
Mat33 *Mat33SlerpToQuat(Mat33 *d, const Mat33 *m, float t, const Quat *q);
Mat34 *Mat34SlerpToQuat(Mat34 *d, const Mat34 *m, float t, const Quat *q);

/* ---- MatrixStack.cpp: 0x028b30 to 0x028f80 ---- */
/* The current transform (the original keeps it in the vector unit's M700), and four stacks laid
   end to end in one buffer: 1 the projection, 2 the view, 3 the saved transforms, 4 free. */
extern Matrix g_transform;
extern Matrix *g_matrixBuffer, *g_stack1Top, *g_stack2Top, *g_transformStackTop, *g_stack4Top;
void InitMatrixStacks(Matrix *buf, int n0, int n1, int n2, int n3);
void PushTransform(void);
void PopTransform(void);
void PushStack1(void);
void PopStack1(void);
void PushStack2(void);
void PopStack2(void);
void PushStack4(void);
void PopStack4(void);
void StoreTransform(Matrix *m);
void LoadTransform(const Matrix *m);
void CopyStack1Top(Matrix *out);
void CopyStack2Top(Matrix *out);
void CopyStack4Top(Matrix *out);
Matrix *Stack1Top(void);
Matrix *Stack2Top(void);
Matrix *Stack4Top(void);
void SetStack1Top(const Matrix *m);
void SetStack2Top(const Matrix *m);
void SetStack4Top(const Matrix *m);

/* ---- Transform.cpp: 0x0281d8 to 0x028b30 ---- */
/* Angles in radians. "Applies" means before what the transform already does: new = op * current. */
Vec4 *InverseRotateVec(Vec4 *d, const Vec4 *a);
Matrix *RotationMatrixAxis(Matrix *m, const float *axis, float angle);
Matrix *RotationMatrixAxisInverse(Matrix *m, const float *axis, float angle);
void SetIdentityTransform(void);
void SetRotationX(float a);
void SetRotationY(float a);
void SetRotationZ(float a);
void RotateX(float a);
void RotateY(float a);
void RotateZ(float a);
Matrix *EulerMatrixZYX(Matrix *m, float x, float y, float z);
Matrix *EulerMatrixXYZ(Matrix *m, float x, float y, float z);
Matrix *EulerMatrixYXZ(Matrix *m, float x, float y, float z);
void RotateEulerZYX(float x, float y, float z);
void RotateAxis(const float *axis, float angle);
void MultiplyTransform(const Matrix *m);
void MultiplyTransformTransposed(const Matrix *m);
void TransposeRotation(void);
void InvertTransform(void);
void Translate(float x, float y, float z);
void TranslateVec(const Vec4 *v);
void SetTranslation(float x, float y, float z);
void SetTranslationVec(const Vec4 *v);                  /* all four components */
void Scale(float x, float y, float z);
void ScaleVec(const Vec4 *v);
void ShadowMatrix(Matrix *m, const Vec4 *plane, const float *light);
void ApplyShadowProjection(const Vec4 *plane, const float *light);
void SetShadowTransform(const Vec4 *plane, const float *light);

/* ---- ViewFrustum.cpp: 0x0ce068 to 0x0ce454 ---- */
/* These two files compute with the lens and extents they are given and never open them for the window's
   shape: CView_UpdateProj (system/CameraView.h) has done that, and it alone. So BuildFrustumPlanes gets
   the opened scale, aspect and clip size, and its planes are the opened ones. */
struct GfxList;
void SetViewMatrix(int type, const Matrix *m);          /* 0 projection, 1 view, 2 world */
void SetViewport(int x, int y, int width, int height);
void NopHook(void);
void ProjectionChangedHook(Matrix *m);
void BuildFrustumPlanes(Vec4 *a, Vec4 *b, float x, float y, float d, float w, float h);
void BuildWindowPlanes(Vec4 *out, Vec4 *p, float a, float b, float c, float w, float x, float h, float y);

/* ---- ViewProjection.cpp: 0x0cd4b4 to 0x0ce068 ---- */
void GetViewMatrix(Matrix *out);
void SetViewAndSend(const Matrix *m);
void SendViewMatrix(void);
void WriteViewMatrix(struct GfxList *l);
void PushViewMatrix(void);
void PopViewMatrix(void);
void ViewLookAlong(const Vec4 *eye, const Vec4 *dir, const Vec4 *up);
void ViewLookAtPoint(const Vec4 *eye, const Vec4 *at, const Vec4 *up);
void ViewFromEulerXYZ(const Vec4 *eye, float x, float y, float z);
void ViewFromEulerYXZ(const Vec4 *eye, float x, float y, float z);
void ViewFromAxisAngle(const Vec4 *a, const Vec4 *b, float angle);
Matrix *GetViewRotationTranspose(Matrix *out);
Matrix *WriteRotationTranspose(const Matrix *m, Matrix *out);
void GetProjectionMatrix(Matrix *out);
void SetProjectionAndSend(const Matrix *m);
void SendProjectionMatrix(void);
void SetOrthographic(float l, float r, float b, float t, float n, float f);
/* fov is half the vertical angle, as TanRational takes it; s is 1 / tan of it. */
void SetPerspectiveFov(float fov, float aspect, float n, float f);
void SetPerspectiveScale(float s, float aspect, float n, float f);
void SetPerspectiveOffCentre(float fov, float aspect, float sx, float ox, float sy, float oy, float n, float f);

/* ---- KeyBlend.c: 0x0e14d8 to 0x0e1eec, poses of a skeleton ---- */
typedef struct PoseKey {        /* one bone's key */
    Vec3 pos;
    Vec3 scale;
    uint16_t rot[3];            /* 65536 to the turn */
    uint16_t pad;
} PoseKey;
RR_SIZE32(PoseKey, 0x20);

typedef struct PoseSet {
    PoseKey *keys;
    float *weight;              /* one per key */
} PoseSet;

typedef struct PoseBlend {
    int32_t nkeys, nsets;
    PoseSet sets[];             /* nsets (at most 17) */
} PoseBlend;

typedef struct AngleLerp {      /* two angle triples in, the signed shorter way out */
    uint16_t from[3];
    uint16_t to[3];
    int16_t delta[3];
    float dist;                 /* the race's record tables use these two as well */
    int32_t copied;
} AngleLerp;
RR_SIZE32(AngleLerp, 28);
RR_OFF32(AngleLerp, dist, 20);

typedef struct KeySwapList {
    int32_t count;
    int32_t *idx;               /* the key to swap with, -1 none */
} KeySwapList;

typedef struct KeySequence {
    int32_t unk_0;
    uint16_t count;
    uint16_t unk_6;
    int32_t unk_8;
    uint32_t format;            /* packed angle format in the top four bits */
} KeySequence;

typedef struct KeyCursor {
    KeySequence *seq;
    int32_t unk_4[5];
    uint32_t idx;
    float pos;
} KeyCursor;
RR_SIZE32(KeyCursor, 0x20);

void BlendAllKeys(PoseBlend *b, PoseKey *out);
void BlendKey(PoseBlend *b, PoseKey *out, int i);
void BlendTwoSets(PoseBlend *b, PoseKey *out);
void KeyApplySwapList(PoseKey *keys, KeySwapList *list);
void KeyCursorNext(KeyCursor *c);
void KeyCursorAdvance(KeyCursor *c, float step);
void UnpackAngles(KeyCursor *c, const uint8_t *p, int16_t *x, int16_t *y, int16_t *z);

/* ---- the C library's functions, angles in radians (system/rr_libm.c) ----
   The same on every system, which the host's are not: use these in the game's code. Beyond their range:
   acos and asin 0, log of 0 or less and 0 to a negative power minus infinity. */
float rr_sinf(float x);
float rr_cosf(float x);
float rr_atanf(float x);
float rr_atan2f(float y, float x);
float rr_powf(float x, float y);
double rr_cos(double x);
double rr_tan(double x);
double rr_acos(double x);
double rr_asin(double x);
double rr_atan(double x);
double rr_atan2(double y, double x);
double rr_exp(double x);
double rr_log(double x);
double rr_pow(double x, double y);
double rr_fmod(double x, double y);

/* ---- random numbers: the console library's generators (system/rr_rand.c) ---- */
int rr_rand(void);                  /* 0..0x7fffffff */
void rr_srand(uint32_t seed);
double rr_drand48(void);            /* 0..1; its own sequence, the same from every start */

#endif
